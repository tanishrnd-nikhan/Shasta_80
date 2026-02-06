/*
 * WebSocket.c
 *
 *  Created on: Dec 2, 2024
 *      Author: Ankit
 */


#include"main.h"
#include"WebSocket.h"
#include"Gsm.h"
#include"OcppApi.h"
#include"ExtFlash.h"
#include"ChargState.h"
#include"SdCard.h"
#include"stdbool.h"


#define MAX_WS_FRAME_BUFFER  9672
#define MAX_WS_PAYLOAD_LEN   4096
#define MAX_WS_FRAME_SIZE    8192
#define DEBUG_FRAME_SIZE     1200

WebSock PrimWebSock = {0};
WebSock SecWebSock = {0};

/*---------------------------------------------------------------------------------------------------------*/
//uint8_t InternetGatewayCheckCmd = Ethernet;

uint8_t LastStateInternetgatewaytype = Ethernet;
uint8_t Internetgatewaytype = 0;
uint16_t WifiCheckTimeOut = 0;    // seconds



/*---------------------------------------------------------------------------------------------------------*/
/*<---------------------------------------------------------------------------------------------------------->*/
/*<---------------------------------------------------------------------------------------------------------->*/
/*---------------------------------------------------------------------------------------------------------*/
static const char base64EncTable[64] =
{
   'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P',
   'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z', 'a', 'b', 'c', 'd', 'e', 'f',
   'g', 'h', 'i', 'j', 'k', 'l', 'm', 'n', 'o', 'p', 'q', 'r', 's', 't', 'u', 'v',
   'w', 'x', 'y', 'z', '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', '+', '/'
};

/*---------------------------------------------------------------------------------------------------------*/
void GetBase64Key(char * ikey)
{
	uint8_t i = 0  , j = 0, a , b, c, d , x , y , z , randbyts[16];
	uint32_t *rn = (uint32_t *)randbyts ;
	HAL_RNG_GenerateRandomNumber(&hrng, rn); rn[0]&=0x1f;
	HAL_RNG_GenerateRandomNumber(&hrng, rn+1);
	HAL_RNG_GenerateRandomNumber(&hrng, rn+2);
	HAL_RNG_GenerateRandomNumber(&hrng, rn+3);
	for(i = 0; i < 18; i+=3)
	{
		x = i < 16 ? randbyts[i] : 0;
		y = (i+1) < 16 ? randbyts[i+1] : 0;
		z = (i+2) < 16 ? randbyts[i+2] : 0;
		/*---------------------------------------------------------------------------------------------------------*/
		a = (x >> 2) & 0x3F;
		b = ((x << 4) | (y >> 4)) & 0x3F;
		c = ((y << 2) | (z >> 6)) & 0x3F;
		d = z & 0x3F;
		/*---------------------------------------------------------------------------------------------------------*/
		ikey[j++] = base64EncTable[a];
		ikey[j++] = base64EncTable[b];
		ikey[j++] = base64EncTable[c];
		ikey[j++] = base64EncTable[d];
	}
	ikey[j-1] = '='; ikey[j-2] = '='; ikey[j] = 0;
}

/*<------------------------------------------------------------------------------------------------------------->*/
/*---------------------------------------------------------------------------------------------------------*/
void SendPong(WebSock * wsPack)
{
	uint32_t rmask = 0;
	HAL_RNG_GenerateRandomNumber(&hrng, &rmask);
	wsPack->wsopcode = PONG1;
	wsPack->maskKey = rmask;
	wsPack->pmask = MASK_SET;
	/*---------------------------------------------------------------------------------------------------------*/
	if(QsendToWebSocket(wsPack)){ printf("<---- Pong Sent --->\r\n");	}
}
/*<------------------------------------------------------------------------------------------------------------->*/
uint8_t QsendToWebSocket(WebSock * wsPack)
{
	uint8_t * wsbuff = (uint8_t *) malloc(MaxPayloadSize + 16);
	uint8_t *mask;	uint16_t wsbuflen = 0 , i; // (wsbuff) -> max buffer size to 3Kbyte
	/*---------------------------------------------------------------------------------------------------------*/
	mask = (uint8_t *)&(wsPack->maskKey);
	wsbuff[wsbuflen++] = WEB_FIN | wsPack->wsopcode;
	wsbuff[wsbuflen] = wsPack->pmask;
	if(wsPack->plength > 125)
	{
		wsbuff[wsbuflen++] |= 126;
		wsbuff[wsbuflen++] = (wsPack->plength >> 8);
		wsbuff[wsbuflen++] = wsPack->plength & 0xff;
	}
	else { wsbuff[wsbuflen++] |= wsPack->plength &0x7f; }
	memcpy(&wsbuff[wsbuflen], mask,4);
	for(i = 0; i < wsPack->plength; i++){ wsbuff[i + wsbuflen + 4] = wsPack->payload[i] ^ wsbuff[wsbuflen + (i%4)]; }
	wsbuflen = wsPack->plength + wsbuflen + 4;
	/*---------------------------------------------------------------------------------------------------------*/
	printf("<--- Server ID = %d --->\r\n",wsPack->Connid);
	if (Internetgatewaytype == Ethernet)
	{

	}
	else if (Internetgatewaytype == WiFi)
	{
		if(WiFiSendToServer(wsPack->Connid,wsbuff,wsbuflen)){ free(wsbuff); return 1; }
	}
	else if (Internetgatewaytype == GSM)
	{
		if(QiSendToServer(wsPack->Connid,wsbuff,wsbuflen)){ free(wsbuff); return 1; }
	}
	else { printf("<--- WebSocket Error --->\r\n"); }

	printf("<--- WebSocket Error --->\r\n");
	free(wsbuff); return 0;
}
uint8_t WiFisendToWebSocket(WebSock * wsPack)
{
	uint8_t * wsbuff = (uint8_t *) malloc(MaxPayloadSize + 16);
	uint8_t *mask;	uint16_t wsbuflen = 0 , i; // (wsbuff) -> max buffer size to 3Kbyte
	/*---------------------------------------------------------------------------------------------------------*/
	mask = (uint8_t *)&(wsPack->maskKey);
	wsbuff[wsbuflen++] = WEB_FIN | wsPack->wsopcode;
	wsbuff[wsbuflen] = wsPack->pmask;
	if(wsPack->plength > 125)
	{
		wsbuff[wsbuflen++] |= 126;
		wsbuff[wsbuflen++] = (wsPack->plength >> 8);
		wsbuff[wsbuflen++] = wsPack->plength & 0xff;
	}
	else { wsbuff[wsbuflen++] |= wsPack->plength &0x7f; }
	memcpy(&wsbuff[wsbuflen], mask,4);
	for(i = 0; i < wsPack->plength; i++){ wsbuff[i + wsbuflen + 4] = wsPack->payload[i] ^ wsbuff[wsbuflen + (i%4)]; }
	wsbuflen = wsPack->plength + wsbuflen + 4;
	/*---------------------------------------------------------------------------------------------------------*/
	printf("<--- Server ID = %d --->\r\n",wsPack->Connid);
	if(WiFiSendToServer(wsPack->Connid,wsbuff,wsbuflen)){ free(wsbuff); return 1; }
	printf("<--- WebSocket Error --->\r\n");
	free(wsbuff); return 0;
}

/*<---------------------------------------------------------------------------------------------------------->*/

void InitlizeWebSockets(void)
{
	if(strstr(ChrgConfig.PrimeWsUrl,"wss://")){
		GsmliveStatus.IsSSL |= Socket1;
	}
	else{
		GsmliveStatus.IsSSL &= ~Socket1;
	}
	if(strstr(ChrgConfig.SecWsUrl,"wss://")){
		GsmliveStatus.IsSSL |= Socket2;
	}
	else{
		GsmliveStatus.IsSSL &= ~Socket2;
	}
	/*-------------------------------------------------------------------------------*/
	PrimWebSock.Connid = 0;
	char * whost = strstr(ChrgConfig.PrimeWsUrl,"s://"); // Primary Web Socket
	if(whost)
	{
		sprintf(PrimWebSock.wshost,"%s",whost+4);
		char * wpath = strstr(PrimWebSock.wshost,"/");
		if(wpath){ wpath[0] = 0; sprintf(PrimWebSock.wpath,"/%s/%s",wpath+1,ChrgConfig.ChargePointID); }
		/*if(wpath){ wpath[0] = 0; sprintf(PrimWebSock.wpath,"/%s",wpath+1); }*/
		else{ sprintf(PrimWebSock.wpath,"/%s",ChrgConfig.ChargePointID); }
	}
	else{ PrimWebSock.wshost[0] = 0; printf("<---Primary URL Error--->\r\n"); }
	/*-------------------------------------------------------------------------------*/
	SecWebSock.Connid = 1;
	whost = strstr(ChrgConfig.SecWsUrl,"s://");
	if(whost)
	{
		sprintf(SecWebSock.wshost,"%s",whost+4);
		char * wpath = strstr(SecWebSock.wshost,"/");
		if(wpath){ wpath[0] = 0; sprintf(SecWebSock.wpath,"/%s/%s",wpath+1,ChrgConfig.ChargePointID); }
		/*if(wpath){ wpath[0] = 0; sprintf(SecWebSock.wpath,"/%s",wpath+1); }*/
		else{ sprintf(SecWebSock.wpath,"/%s",ChrgConfig.ChargePointID); }
	}
	else{ SecWebSock.wshost[0] = 0; printf("<---Secondary URL Error--->\r\n"); }
}

/*---------------------------------------------------------------------------------------------------------*/
void NormalizeOcppResponse(const char *in, char *out)
{
    const char *p = in;
    char msgid[64] = {0};
    int idx = 0;

    // Skip starting quote if present
    if (*p == '"' || *p == '\'') p++;

    // Find "[3"
    p = strstr(p, "[3");
    if (!p) {
    	strcpy(out, "INVALID");
    	return;
    }

    // Move to messageId start (after comma)
    p = strchr(p, ',');
    if (!p) {
    	strcpy(out, "INVALID");
    	return;
    }
    p++;

    // Skip spaces
    while (*p && isspace((unsigned char)*p)) p++;

    // Skip optional quotes
    if (*p == '"') p++;

    // Extract digits as messageId
    while (*p && isdigit((unsigned char)*p) && idx < sizeof(msgid)-1) {
        msgid[idx++] = *p++;
    }
    msgid[idx] = '\0';

    // Now get the JSON body (everything after next comma)
    const char *jsonStart = strchr(in, '{');
    if (!jsonStart) jsonStart = strchr(in, '['); // fallback

    // Build normalized output
    sprintf(out, "[3,\"%s\",%s", msgid, jsonStart);
}

//uint8_t WrecvBuff[9672]; // test only
void WebSocketResponce(uint8_t Connid)
{
	uint8_t * WrecvBuff = (uint8_t *) malloc(9672);
	WebSock * wsPack;
	if(Connid == 0){ wsPack = &PrimWebSock; }
	else if(Connid == 1){ wsPack = &SecWebSock; }

	uint16_t ilen = GetServerResponce(wsPack->Connid,WrecvBuff);
	uint16_t rtlen = 0;
	/*---------------------------------------------------------------------------------------------------------*/
	if(ilen > 0)
	{
		rtlen += ilen;
		while(ilen > 0)
		{
			ilen = GetServerResponce(wsPack->Connid,&WrecvBuff[rtlen]); rtlen += ilen;
			if(rtlen > 8192){ ilen = 0; }
		}
		/*---------------------------------------------------------------------------------------------------------*/
		uint16_t parsi = 0;
		while(parsi < rtlen)
		{
			if(WrecvBuff[parsi] >= 0x80)
			{
				uint16_t pindx = 0;
				WrecvBuff[parsi + pindx] &= ~WEB_FIN;
				wsPack->wsopcode = WrecvBuff[parsi + pindx]; pindx++;
				if(WrecvBuff[parsi + pindx] & MASK_SET){
					wsPack->pmask = MASK_SET; WrecvBuff[parsi + pindx] &= ~MASK_SET; }// data is masked
				else{ wsPack->pmask = 0; }
				if(WrecvBuff[parsi + pindx] > 125)
				{
					wsPack->plength = 0; pindx++;
					wsPack->plength = WrecvBuff[parsi + pindx]; pindx++; wsPack->plength <<=8;
					wsPack->plength |= WrecvBuff[parsi + pindx]; pindx++;
				}
				else{ wsPack->plength = WrecvBuff[parsi + pindx]; pindx++; }
				if(wsPack->pmask)
				{
					uint8_t maskey[4];
					memcpy(maskey,&WrecvBuff[parsi + pindx],4); pindx+=4;
					for(uint16_t k = 0; k < wsPack->plength; k++){
						WrecvBuff[k + parsi + pindx] ^= maskey[k%4];
					}
				}
				for(uint16_t i = 0; i < wsPack->plength; i++) {
					wsPack->payload[i] = WrecvBuff[i + parsi + pindx];
				}

				wsPack->payload[wsPack->plength] = 0;
				if (rtlen > 1200) {	printf("<--- plength=%u,%u --->\r\n",rtlen,wsPack->plength); }
				/*---------------------------------------------------------------------------------------------------------*/
				parsi += wsPack->plength + pindx;
				/*---------------------------------------------------------------------------------------------------------*/
				if(wsPack->wsopcode == TEXT1){ OcppServerResponse(wsPack); } // Received Ocpp json Data
				else if(wsPack->wsopcode == PING1){ printf("<---- Received Ping --->\r\n");  SendPong(wsPack);  } // Received Ping
				else if(wsPack->wsopcode == CLOSE1){
				printf("<---- Web Socket Closed ---> \r\n"); // Received Close
			/*	QiCloseTcpConn(Connid);   */
				}
				/*---------------------------------------------------------------------------------------------------------*/
			}
			else
			{
				printf("<---- Web Socket Frame Error ---> \r\n"); rtlen = parsi;
			}
		}
	}
	/*---------------------------------------------------------------------------------------------------------*/
	free(WrecvBuff);
}


/*---------------------------------------------------------------------------------------------------------*/
void WebSocketConnect(uint8_t Connid)
{
	WebSock * Wsock;
	if(Connid == 0){ Wsock = &PrimWebSock; }
	else if(Connid == 1){ Wsock = &SecWebSock; }
	GetHttpWebReq(Wsock);
//	WatchDogRefresh();
	printf("\n<--- Sending Web-Socket Connection Request--->\r\n");
	if (DEBUGMODE) { printf("Sending Web-Socket Connection Request.\r\n%s\r\n",(char *)Wsock->payload); }
	GetQistate(Connid);
	if(QiSendToServer(Wsock->Connid,Wsock->payload,strlen((char *)Wsock->payload)))
	{
		uint16_t rlen = 0;
		for(uint8_t i = 0; i < 80; i++)
		{
			HAL_Delay(50);
			/* WatchDogRefresh(); */
			rlen = GetServerResponce(Connid,Wsock->payload);
			if(rlen > 0)
			{
				if (DEBUGMODE) { printf("%s\r\n",(char *)Wsock->payload); }
				UpdateLogInSDCard((char *)Wsock->payload);
				if(strstr((char *)Wsock->payload,"ccept"))
				{
					if (Connid == 0)
					{
						printf("<--- Primary Server WebSocket Request Accepted--->\r\n");  // todo
						Wsock->payload[0] = 0;
						GsmliveStatus.WsState |= (1 << Connid);
						GsmliveStatus.WsPort |= Socket1;
						ChrgNState.LastStatus = 0;       // Send Connecter Zero status
						Chrg1State.LastStatus = 0;       // Send Connecter Zero status
						Chrg2State.LastStatus = 0;       // Send Connecter Zero status
						PrimServer.ResponseTout = 0;     // Clear Last message response timeout     //
					}
					else
					{
						printf("<--- Secondary Server WebSocket Request Accepted--->\r\n");  // todo
						Wsock->payload[0] = 0;
						GsmliveStatus.WsState |= Socket2;
						GsmliveStatus.WsPort |= Socket2;
						ChrgNStateSecSer.LastStatus = 0;   // Send Connecter Zero status
						SecServer.ResponseTout = 0; // Clear Last message response timeout     //
					}
					return;
				}
				else
				{
					if(strstr((char *)Wsock->payload,"404")) { }
					else if(strstr((char *)Wsock->payload,"530")) { }
					else if(strstr((char *)Wsock->payload,"401")) { }
					printf("<--- Web-Socket Handshake Error --->\r\n");
					return;
				}
			}
		}
	}
	else{ printf("<---Failed to send Web-Socket Connection Request--->\r\n"); }
}
/*---------------------------------------------------------------------------------------------------------*/
void GetHttpWebReq(WebSock * Wsock)
{
	char *httpstr = (char *)Wsock->payload;

	sprintf(httpstr,"GET %s HTTP/1.1\r\n",Wsock->wpath);
	sprintf(httpstr+strlen(httpstr),"Host: %s\r\n",Wsock->wshost);
	sprintf(httpstr+strlen(httpstr),"Pragma: no-cache\r\nCache-Control: no-cache\r\n");
	sprintf(httpstr+strlen(httpstr),"Connection: Upgrade\r\nUpgrade: websocket\r\n");
	/*---------------------------------------------------------------------------------------------------------*/
	switch (Wsock->OcppPrt)	{
	case Ocpp16: 	sprintf(httpstr+strlen(httpstr),"Sec-WebSocket-Protocol: ocpp1.6\r\nSec-WebSocket-Version: 13\r\n"); 	break;
	case Ocpp201: sprintf(httpstr+strlen(httpstr),"Sec-WebSocket-Protocol: ocpp2.0.1\r\nSec-WebSocket-Version: 13\r\n"); 	break;
	default: 		printf("GetHTTPWebReq: ERROR - Wrong OCPP Protocol Version\n");
	}
	/*---------------------------------------------------------------------------------------------------------*/
	/*sprintf(httpstr+strlen(httpstr),"Authorization: Basic XCEJigqIinVsySW3\r\n");*/
	GetBase64Key(Wsock->base64Key);
	sprintf(httpstr+strlen(httpstr),"Sec-WebSocket-Key:%s\r\n\r\n",Wsock->base64Key);

	UpdateLogInSDCard((char *)httpstr);
}
/*---------------------------------------------------------------------------------------------------------*/
void InternetConnectivity(void)
{

//    if (WsOverWiFi == SET) {WiFi_Task(0);}
    if (WsOverGSM == SET){ GSM_Task(); Internetgatewaytype = GSM; }
    WiFi_Task(0);

}
/*---------------------------------------------------------------------------------------------------------*/

void WiFiWebSocketResponce(Typedef_WiFi_packet WebData)
{
    uint8_t *WrecvBuff = (uint8_t *) malloc(MAX_WS_FRAME_BUFFER);
    if (!WrecvBuff) {
        printf("Memory allocation failed!\n");
        return;
    }

    memcpy(WrecvBuff, WebData.DataBuff, WebData.DataLen);

    WebSock *wsPack;
    if (WebData.ServerID == 0) {
        wsPack = &PrimWebSock;
    } else if (WebData.ServerID == 1) {
        wsPack = &SecWebSock;
    } else {
        printf("Invalid Server ID: %u\n", WebData.ServerID);
        free(WrecvBuff);
        return;
    }

    uint16_t rtlen = WebData.DataLen;
    uint16_t parsi = 0;

    while (parsi < rtlen)
    {
        if (WrecvBuff[parsi] >= 0x80)
        {
            uint16_t pindx = 0;
            uint8_t fin_and_opcode = WrecvBuff[parsi + pindx++];
            wsPack->wsopcode = fin_and_opcode & 0x0F; // Extract opcode
            bool fin = fin_and_opcode & 0x80;

            uint8_t lenByte = WrecvBuff[parsi + pindx++];
            bool masked = lenByte & MASK_SET;
            lenByte &= ~MASK_SET;

            uint16_t payload_len = 0;
            if (lenByte <= 125) {
                payload_len = lenByte;
            } else if (lenByte == 126) {
                payload_len = (WrecvBuff[parsi + pindx] << 8) | WrecvBuff[parsi + pindx + 1];
                pindx += 2;
            } else {
                printf("Unsupported 64-bit payload length.\n");
                break;
            }

            if (payload_len > MAX_WS_PAYLOAD_LEN) {
                printf("Payload too large: %u\n", payload_len);
                break;
            }

            wsPack->plength = payload_len;
            wsPack->pmask = masked ? MASK_SET : 0;

            if (masked)
            {
                uint8_t maskey[4];
                memcpy(maskey, &WrecvBuff[parsi + pindx], 4);
                pindx += 4;
                for (uint16_t k = 0; k < payload_len; k++) {
                    WrecvBuff[parsi + pindx + k] ^= maskey[k % 4];
                }
            }

            memcpy(wsPack->payload, &WrecvBuff[parsi + pindx], payload_len);
            wsPack->payload[payload_len] = '\0';

            if (rtlen > DEBUG_FRAME_SIZE) {
                printf("<--- plength=%u, rtlen=%u --->\r\n", payload_len, rtlen);
            }

            switch (wsPack->wsopcode) {
                case TEXT1:
                    OcppServerResponse(wsPack);
                    break;
                case PING1:
                    printf("<---- Received Ping --->\r\n");
                    SendPong(wsPack);
                    break;
                case CLOSE1:
                    printf("<---- Web Socket Closed ---> \r\n");
                    // Optionally handle cleanup
                    break;
                default:
                    printf("<---- Unknown WS Opcode: 0x%02X --->\r\n", wsPack->wsopcode);
                    break;
            }

            parsi += pindx + payload_len;
        }
        else
        {
            printf("<---- Web Socket Frame Error ---> \r\n");
            break;
        }
    }

    free(WrecvBuff);
}

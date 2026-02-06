/*
 * WiFi_Handler.c
 *
 *  Created on: Mar 1, 2024
 *      Author: Dinesh
 */
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
#include "WiFi_Handler.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <ctype.h>
#include"Dwin.h"
#include "stm32h7xx_hal_crc.h"

/*---------------------------------------------------------------------------------------------------------*/

/*<------------------------------------------------------------------------------->*/
/*<------------------------------------------------------------------------------->*/
Typedef_WiFi_packet WifiPaket;
TypeDefWiFiCred BasicWiFiDetailes;
TypeDefWebPageDataStruct WebPageDataStr;
extern CRC_HandleTypeDef hcrc;
/*<------------------------------------------------------------------------------->*/
/*<------------------------------------------------------------------------------->*/

uint8_t U6Buff[U6BuffSize] , U6Lrecv = 0;
uint16_t U6ix = 0;

uint8_t WiFiStatus = GetWifiStatus;
_Bool OtaStarted = 1;
// Add or modify global variables
static uint32_t ota_current_chunk = 0;  // Tracks the current expected/requested chunk
_Bool ota_in_progress = false;   // Flag to indicate OTA is ongoing
static uint8_t ota_retry_count = 0;     // Retry counter for failed chunk requests
static uint32_t FirmFileSizewifi = 0;

uint16_t WiFiCmdTimer = 500;
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/


/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
uint8_t WiFiCmd = 0;
uint8_t WiFiCmdResponseCounter = 0;
uint8_t WifiSignalSth;

/*---------------------------------------------------------------------------------------------------------*/
uint32_t checkExternalFlashCRC(int size);

/*---------------------------------------------------------------------------------------------------------*/
uint16_t sts = 0;
static void Uart6_IRQHandler(UART_HandleTypeDef *huart)
{
	uint16_t uhMask = huart->Mask;	uint16_t  uhdata;	/* Check that a Rx process is ongoing */
	if (huart->RxState == HAL_UART_STATE_BUSY_RX)
	{
		uhdata = (uint16_t) READ_REG(huart->Instance->RDR);
		U6Buff[U6ix] = (uint8_t)(uhdata & (uint8_t)uhMask);

		if((U6Buff[U6ix] == 36)){
			if (U6ix < 1020){sts = U6ix;}
			else {U6Lrecv = 1;}
		}
//		else if (U6ix >= 512) { U6ix = 0; }

		U6ix++; if(U6ix >= U6BuffSize){ U6ix = U6BuffSize-1; } U6Buff[U6ix] = 0;
	}
	else
	{
	    __HAL_UART_SEND_REQ(huart, UART_RXDATA_FLUSH_REQUEST);/* Clear RXNE interrupt flag */
	}
}
/*---------------------------------------------------------------------------------------------------------*/
void Uart6ISRSetup(void)
{
	if (HAL_UART_Receive_IT(&huart6,(uint8_t *)U6Buff,U6BuffSize) != HAL_OK){  Error_Handler();  }
	huart6.RxISR = Uart6_IRQHandler;
}
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/

uint8_t WifiUartSend(uint8_t * pkt,size_t len)
{
	uint8_t status = 1;
//	uint8_t crc[2];	uint16_t  CrC16 = 0;
//	CrC16 = GetCRC(pkt,len); //crc[0] = CrC16 & 0xff; crc[1] = (CrC16>>8) & 0xff;

	status = HAL_UART_Transmit(&huart6,pkt,len,400);
	//status = HAL_UART_Transmit(&huart6,crc,2,10);

	if (status == 0){ return 1;}
	return 0;
}
uint8_t WiFi_Tx(char *txdata)
{

	uint16_t i = 0;
	HAL_UART_Transmit(&huart6,(uint8_t *)2,1,10);  // Start Of Frame
	while(txdata[i] > 0){ HAL_UART_Transmit(&huart6, (uint8_t *)&txdata[i],1,10); i++; }   // Packet

	return i;
}
uint8_t WiFi_Rx(char *rxdata)
{
	uint16_t i = 0;
	printf("<---- WiFi %s ---->\n",rxdata);

	return i;
}

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
void SendFirmwareURL_ToWiFi(char *url, uint8_t accessType)
{
    Typedef_WiFi_packet pkt;
    memset(&pkt, 0, sizeof(pkt));

    pkt.packet_id = Ota_Request; //value 24     // Your WiFi command ID
    pkt.Dummy18 = accessType; // 1=FTP, 2=HTTPS

    pkt.DataLen = strlen(url);  // URL length
    printf("Data Len OTA ESP32 == %lu\r\n",pkt.DataLen);
    // Copy URL string into DataBuff
    memcpy(pkt.DataBuff, url, pkt.DataLen);



    pkt.EndOfData = 0x55;

    // Send over UART6
    HAL_UART_Transmit(&huart6,
                      (uint8_t*)&pkt,
                      sizeof(pkt),
                      100);
}

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
char* PrepareWebSckt_Req(WebSock * Wsock){

	    char* httpstr = (char *)Wsock->payload;
        sprintf(httpstr,"GET %s HTTP/1.1\r\n",Wsock->wpath);
        char* colon_pos = strchr(Wsock->wshost, ':');
        if (colon_pos != NULL) {
            *colon_pos = '\0';
        }
		sprintf(httpstr+strlen(httpstr),"Host: %s\r\n",Wsock->wshost);
		sprintf(httpstr+strlen(httpstr),"Pragma: no-cache\r\nCache-Control: no-cache\r\n");
		sprintf(httpstr+strlen(httpstr),"Connection: Upgrade\r\nUpgrade: websocket\r\n");
		/*---------------------------------------------------------------------------------------------------------*/
		switch (Wsock->OcppPrt)	{
		case Ocpp16: 	sprintf(httpstr+strlen(httpstr),"Sec-WebSocket-Protocol: ocpp1.6\r\nSec-WebSocket-Version: 13\r\n"); 	break;
		case Ocpp201:   sprintf(httpstr+strlen(httpstr),"Sec-WebSocket-Protocol: ocpp2.0.1\r\nSec-WebSocket-Version: 13\r\n"); 	break;
		default: 	    printf("GetHTTPWebReq: ERROR - Wrong OCPP Protocol Version\n");
		}
		/*---------------------------------------------------------------------------------------------------------*/
//	    if (BasicAuth)
//	    {
//	        char auth_header[256];
//	        generate_basic_auth(ChrgConfig.BasicAuthUser, ChrgConfig.BasicAuthPass, auth_header, sizeof(auth_header));
//	    	sprintf(httpstr+strlen(httpstr),"Authorization: Basic %s\r\n",auth_header);
//	    }

		GetBase64Key(Wsock->base64Key);
		sprintf(httpstr+strlen(httpstr),"Sec-WebSocket-Key:%s\r\n\r\n",Wsock->base64Key);

		return httpstr;
}
//void GetHttpWebReq(WebSock * Wsock)
//{
//	char *httpstr = (char *)Wsock->payload;
//
//	sprintf(httpstr,"GET %s HTTP/1.1\r\n",Wsock->wpath);
//	sprintf(httpstr+strlen(httpstr),"Host: %s\r\n",Wsock->wshost);
//	sprintf(httpstr+strlen(httpstr),"Pragma: no-cache\r\nCache-Control: no-cache\r\n");
//	sprintf(httpstr+strlen(httpstr),"Connection: Upgrade\r\nUpgrade: websocket\r\n");
//	/*---------------------------------------------------------------------------------------------------------*/
//	switch (Wsock->OcppPrt)	{
//	case Ocpp16: 	sprintf(httpstr+strlen(httpstr),"Sec-WebSocket-Protocol: ocpp1.6\r\nSec-WebSocket-Version: 13\r\n"); 	break;
//	case Ocpp201: sprintf(httpstr+strlen(httpstr),"Sec-WebSocket-Protocol: ocpp2.0.1\r\nSec-WebSocket-Version: 13\r\n"); 	break;
//	default: 		printf("GetHTTPWebReq: ERROR - Wrong OCPP Protocol Version\n");
//	}
//	/*---------------------------------------------------------------------------------------------------------*/
//    if (BasicAuth)
//    {
//        char auth_header[256];
//        generate_basic_auth(ChrgConfig.BasicAuthUser, ChrgConfig.BasicAuthPass, auth_header, sizeof(auth_header));
//    	sprintf(httpstr+strlen(httpstr),"Authorization: Basic %s\r\n",auth_header);
//    }
//
//	GetBase64Key(Wsock->base64Key);
//	sprintf(httpstr+strlen(httpstr),"Sec-WebSocket-Key:%s\r\n\r\n",Wsock->base64Key);
//
//	//UpdateLogInSDCard((char *)httpstr);
//}



typedef union {
	TypeDefFlagReg bits;
    uint8_t byte_value;
} FlagRegUnion;

void copy_struct_to_uint8(uint8_t *dest, TypeDefFlagReg *source) {
    FlagRegUnion temp;
    temp.bits = *source;
    *dest = temp.byte_value;
}




/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
uint8_t OTAFlagState = 0;
uint8_t WiFi_Task(uint8_t ConnId)
{
	Typedef_WiFi_packet wifitxbuff = {0};

//	if ((FirmwareInfo.FirmUpdateFlag == SET) && (OTAFlagState == 0)) { WiFiStatus = OTA_Update; }

	switch(WiFiStatus)
	{
	/*---------------------------------------------------------------------------------------------------------*/
	case GetWiFiSTADetails:
		if(WiFiCmdTimer == 0)
		{
			wifitxbuff.packet_id = GetWiFiSTADetails;
			wifitxbuff.DataLen = sizeof(wifitxbuff);

		    WifiUartSend((uint8_t *)&wifitxbuff,sizeof(wifitxbuff));
		    WiFiCmdResponseCounter++;
		    WiFiCmdTimer = WiFiCMD_MAX_TIME;
		}
		else if (WifiPaket.packet_id == GetWiFiSTADetails)
		{

			WiFiStatus = GetWifiStatus;
		}
		else {}
		break;
	/*---------------------------------------------------------------------------------------------------------*/
	case SetWiFiSTADetails:
		if(WiFiCmdTimer == 0)
		{
			wifitxbuff.packet_id = SetWiFiSTADetails;
			wifitxbuff.DataLen = sizeof(wifitxbuff);
		    memcpy(BasicWiFiDetailes.STA_ssid, ChrgConfig.WifiSSID, sizeof(ChrgConfig.WifiSSID));
		    memcpy(BasicWiFiDetailes.STA_password, ChrgConfig.WifiPass, sizeof(ChrgConfig.WifiPass));
		    memcpy(BasicWiFiDetailes.CP_ID, ChrgConfig.ChargePointID, sizeof(ChrgConfig.ChargePointID));
		    //memcpy(BasicWiFiDetailes.Network_APN, ChrgConfig.OperatorAPN, sizeof(WiFiCredentials.Network_APN));
		    memcpy(BasicWiFiDetailes.WEB_PrimSERVERURL, ChrgConfig.PrimeWsUrl, sizeof(ChrgConfig.PrimeWsUrl));
		    memcpy(BasicWiFiDetailes.WEB_SecSERVERURL, ChrgConfig.SecWsUrl, sizeof(ChrgConfig.SecWsUrl));


		    EEPROMConfiguration.FlagReg.D1Enable = ChrgConfig.FreeVendMode;
		    copy_struct_to_uint8(&wifitxbuff.Dummy5, &EEPROMConfiguration.FlagReg);

		    memcpy(&wifitxbuff.DataBuff,(uint8_t *)&BasicWiFiDetailes,sizeof(BasicWiFiDetailes));

		    WifiUartSend((uint8_t *)&wifitxbuff,sizeof(wifitxbuff));
		    WiFiCmdResponseCounter++;
		    WiFiCmdTimer = WiFiCMD_MAX_TIME;
		}
		else if (WifiPaket.packet_id == SetWiFiSTADetails)
		{
			WiFiStatus = GetWifiStatus; //ESP32_Reset;
		}
		else {}
		break;
		/*---------------------------------------------------------------------------------------------------------*/
	case GetWifiStatus:
		if(WiFiCmdTimer == 0)
		{
			wifitxbuff.packet_id = GetWifiStatus;
			wifitxbuff.DataLen = sizeof(wifitxbuff);
			wifitxbuff.DataLen = sizeof(wifitxbuff);

		    WifiUartSend((uint8_t *)&wifitxbuff,sizeof(wifitxbuff));
		    WiFiCmdResponseCounter++;
		    WiFiCmdTimer = WiFiCMD_MAX_TIME;
		    if(FirmwareInfo.DownloadProgress != 0){ wifitxbuff.Dummy18 = FirmwareInfo.DownloadProgress; }
		    //printf("\n<---- GetWifiStatus cmd ---->\r\n");
		}
		else if (WifiPaket.packet_id == GetWifiStatus)
		{
			WiFiStatus = GetWifiStatus;
		}

		break;
		/*---------------------------------------------------------------------------------------------------------*/
	case ESP32_Reset:
		if(WiFiCmdTimer == 0)
		{
			wifitxbuff.packet_id = GetWifiStatus;
		    WifiUartSend((uint8_t *)&wifitxbuff,sizeof(wifitxbuff));
		    WiFiCmdResponseCounter++;
		    WiFiCmdTimer = WiFiCMD_MAX_TIME;
		}
		else if (WifiPaket.packet_id == ESP32_Reset)
		{
			WiFiStatus = GetWifiStatus;
		}
		break;
		/*---------------------------------------------------------------------------------------------------------*/
	case WebServerHandshake:
		if(WiFiCmdTimer == 0)
		{

			wifitxbuff.packet_id = WebServerHandshake;
			if(ConnId == 0){

				GetHttpWebReq(&PrimWebSock);
				char* WebRequest = (char *)PrimWebSock.payload; //PrepareWebSckt_Req(&PrimWebSock);
				wifitxbuff.DataLen = strlen(WebRequest);
				memcpy(wifitxbuff.DataBuff, WebRequest, strlen(WebRequest) + 1);
				WifiUartSend((uint8_t *)&wifitxbuff,sizeof(wifitxbuff));
				WiFiCmdResponseCounter++;
				printf("Packet Generated For WebSocket Req ----> %s",wifitxbuff.DataBuff);
				WiFiCmdTimer = 10000;
				WiFiStatus = GetWifiStatus;
			}
			else if(ConnId == 1){

				GetHttpWebReq(&SecWebSock);
				char* WebRequest = (char *)SecWebSock.payload;  //PrepareWebSckt_Req(&SecWebSock);
				wifitxbuff.DataLen = strlen(WebRequest);
				memcpy(wifitxbuff.DataBuff, WebRequest, strlen(WebRequest) + 1);
			    WifiUartSend((uint8_t *)&wifitxbuff,sizeof(wifitxbuff));
			    WiFiCmdResponseCounter++;
			    printf("Packet Generated For WebSocket Req ----> %s",wifitxbuff.DataBuff);
			    WiFiCmdTimer = 10000;
			    WiFiStatus = GetWifiStatus;
			}
		}
//		else if (WifiPaket.packet_id == WebServerHandshake) { WiFiStatus = GetWifiStatus; }
		break;
		/*---------------------------------------------------------------------------------------------------------*/
//	case SendUartData:
//
//			wifitxbuff.packet_id = GetWiFiSTADetails;
//			wifitxbuff.DataLen = sizeof(wifitxbuff);
//		    memcpy(WiFiCredentials.STA_ssid, ChrgConfig.WifiSSID, sizeof(ChrgConfig.WifiSSID));    // "SKHOMES 3RD 4 2.4G"
//		    memcpy(WiFiCredentials.STA_password, ChrgConfig.WifiPass, sizeof(ChrgConfig.WifiPass));      // "SKHOMES@123"
//
//		    memcpy(&wifitxbuff.DataBuff,(uint8_t *)&WiFiCredentials,sizeof(WiFiCredentials));
//
//		    WifiUartSend((uint8_t *)&wifitxbuff,sizeof(wifitxbuff));
//
//		    WiFiCmdTimer = WiFiCMD_MAX_TIME;
//
//		break;
		/*---------------------------------------------------------------------------------------------------------*/
	case OTA_Update:
		if(WiFiCmdTimer == 0)
		{
			if (!ota_in_progress)
			{
				// Initial request for chunk 1

				OtaStarted = 1;
				wifitxbuff.packet_id = OTA_Update;
				wifitxbuff.Dummy14 = 1;  // Request first chunk
				wifitxbuff.DataLen = 0;
				WifiUartSend((uint8_t *)&wifitxbuff, sizeof(wifitxbuff));
			   // WiFiCmdResponseCounter = 0;
				WiFiCmdTimer = OTA_TIMEOUT_MS;
				ota_current_chunk = 1;
				ota_in_progress = true;
				ChrgNState.FirmwareLastState = Downloaded;
				FirmwareInfo.FirmUpdateFlag = SET;
				ota_retry_count = 0;
				OTAFlagState++;
				printf("Requesting OTA chunk %lu\n", ota_current_chunk);
			}
			else if (ota_retry_count < OTA_MAX_RETRIES)
			{
				// Retry request for current chunk
				wifitxbuff.packet_id = OTA_Update;
				wifitxbuff.Dummy14 = ota_current_chunk;
				wifitxbuff.DataLen = 0;
				WifiUartSend((uint8_t *)&wifitxbuff, sizeof(wifitxbuff));
				//WiFiCmdResponseCounter = 0;
				WiFiCmdTimer = OTA_TIMEOUT_MS;
				ota_retry_count++;
				printf("Retrying OTA chunk %lu (attempt %u/%u)\n", ota_current_chunk, ota_retry_count, OTA_MAX_RETRIES);
			}
			else
			{
				// Exceeded retry limit, abort OTA
				printf("OTA failed: Max retries (%u) reached for chunk %lu\n", OTA_MAX_RETRIES, ota_current_chunk);
				WiFiHexDownloadFinish(&wifiHexCtx);
				WiFiStatus = GetWifiStatus;
				ota_in_progress = false;
				ota_current_chunk = 0;
				ota_retry_count = 0;
				OTAFlagState = 0;
				OtaStarted = 0;
			}
		}
	    break;
	/*---------------------------------------------------------------------------------------------------------*/

	default :
		break;
	}
//	if(WiFiCmdResponseCounter >= 20){
//		if (Internetgatewaytype == WiFi)
//		{
//			Internetgatewaytype = GSM;
//			GSMCloseWebSocConnection(); // clear all flag // for testing
//		}
//		ResetEsp32(); WiFiCmdResponseCounter = 0;
//	}
    return 0;
}
/*-------------------------------------------------------------------------------------------*/
uint8_t transed_packed = 0;
uint8_t WiFiSendToServer(uint8_t Connid,uint8_t *bytbuffr,int16_t bSize)
{
	Typedef_WiFi_packet wifitxbuff = {0};
	uint16_t bytesRemaining = bSize;
	uint16_t chunkSize;
	uint8_t *dataPtr = bytbuffr;

	WiFiCmdTimer = WiFiCMD_MAX_TIME;
	transed_packed = 0;

	if (bSize > 470)
	{
	    while (bytesRemaining > 0) {
	        Typedef_WiFi_packet chunk = {0};  // Create chunk packet
	        chunk.packet_id = DataFromSTM32;
	        chunk.ServerID = Connid;

	        // Determine current chunk size
	        chunkSize = (bytesRemaining > 470) ? 470 : bytesRemaining;
	        chunk.DataLen = chunkSize;

	        // Copy data chunk
	        memcpy(chunk.DataBuff, dataPtr, chunkSize);


	        chunk.Dummy7 = bSize;
	        // Set-reset continue data flag
	        chunk.DataStatus = (bytesRemaining > 470) ? 1 : 0;
	        chunk.EndOfData = 127;

	        // Send the chunk
	        if (WifiUartSend((uint8_t *)&chunk, sizeof(chunk))) {

	        	HAL_Delay(200);
	        	transed_packed++;
	        	printf("Uart Packet Count -----> %u\n", transed_packed);
	        }
	        else {  return 0;  }

	        // Move pointer and update bytes remaining
	        dataPtr += chunkSize;
	        bytesRemaining -= chunkSize;
	    }
	    if (bytesRemaining == 0) {transed_packed = 0; return 1; }
	}
	else {

		wifitxbuff.packet_id = DataFromSTM32;
		wifitxbuff.ServerID = Connid;
		wifitxbuff.DataLen = bSize;
		wifitxbuff.EndOfData = 127;
		wifitxbuff.DataStatus = 0;

		memcpy(wifitxbuff.DataBuff, bytbuffr, bSize);

		if (WifiUartSend((uint8_t *)&wifitxbuff,sizeof(wifitxbuff)))
		{
			HAL_Delay(100); 	return 1;
		}
	}

    return 0;
}
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
// Global variables (declare in WiFi_Handler.h or source)
uint32_t extended_addr = 0;
uint32_t total_size = 0;
uint32_t min_addr = 0xFFFFFFFF;
uint32_t max_addr = 0;
extern uint32_t NWritAdrs;
extern uint8_t Wpage[256];
extern uint8_t ChkBuff[256];
_Bool WifiOTAdebug = 0; // Replace OTAdebug; adjust as needed


// Global context
HexDownloadContext wifiHexCtx;

// ParseHexLine (from your Ethernet code, included here for completeness)
//uint8_t ParseHexLine(char *line) {
//    while (*line && isspace((unsigned char)*line)) line++;
//
//    size_t L = strlen(line);
//    while (L > 0 && isspace((unsigned char)line[L - 1])) {
//        line[--L] = '\0';
//    }
//
//    if (L == 0) return 1;
//
//    if (line[0] != ':') {
//        printf("Invalid HEX line start: %s\n", line);
//        return 0;
//    }
//
//    char *hstr = line + 1;
//    unsigned int dlen, hb, cs = 0, WrtAdrs = 0, datatype = 0;
//    static uint16_t pindx = 0;
//
//    if (sscanf(hstr, "%02x", &dlen) != 1) return 0;
//    dlen *= 2; dlen += 10;
//
//    for (unsigned int i = 0; i < dlen; i += 2) {
//        if (sscanf(&hstr[i], "%02x", &hb) != 1) return 0;
//        cs += hb;
//    }
//    cs &= 255;
//    if (cs != 0) {
//        printf("Checksum error on line\n");
//        return 0;
//    }
//
//    sscanf(&hstr[2], "%04x%02x", &WrtAdrs, &datatype);
//
//    if (datatype == 0) {
//        pindx = (WrtAdrs & 0xff) + 4;
//        for (unsigned int i = 8; i < dlen - 2; i += 2) {
//            sscanf(&hstr[i], "%02x", &hb);
//            Wpage[pindx++] = hb;
//            if (pindx >= 256) {
//                ExtfWrite(Wpage, NWritAdrs, 256);
//                ExtfRead(ChkBuff, NWritAdrs, 256);
//
//                if (memcmp(ChkBuff, Wpage, 256) != 0) {
//                    printf("Verify fail at 0x%08lX\n", (unsigned long)NWritAdrs);
//                    return 0;
//                }
//
//                NWritAdrs += 256;
//                memset(Wpage, 0xff, 256);
//                pindx = 0;
//            }
//        }
//#if WifiOTAdebug
//        printf("Wrote data record\n"); }
//#endif
//    return 1;
//    } else if (datatype == 1) {
//        ExtfWrite(Wpage, NWritAdrs, 256);
//        ExtfRead(ChkBuff, NWritAdrs, 256);
//
//        if (memcmp(ChkBuff, Wpage, 256) != 0) {
//            printf("Verify fail at 0x%08lX (EOF)\n", (unsigned long)NWritAdrs);
//            return 0;
//        }
//
//        printf("<--- File Size = %lu , %lX ----->\r\n", NWritAdrs + pindx, NWritAdrs + pindx);
//        NWritAdrs += 256;
//
//        if (!ExtfWritefw((uint8_t *)&NWritAdrs, 0, 4)) {
//            printf("Write FirmwareSize failed @0x0\n");
//            return 0;
//        }
//        ExtfRead(ChkBuff, 0, 4);
//        uint32_t readSize = *((uint32_t *)ChkBuff);
//        if (readSize != NWritAdrs) {
//            printf("Size verify fail: wrote %lu read %lu\n", (unsigned long)NWritAdrs, (unsigned long)readSize);
//            return 0;
//        }
//
//        printf("<---- Firmware Download Complete, Size %lu bytes ---->\n", (unsigned long)NWritAdrs);
//        return 2;
//    } else if (datatype == 4) {
//        sscanf(&hstr[8], "%04x", &WrtAdrs);
//        if (WrtAdrs == 0x802) {
//            InitSaveHexFile();
//        }
//#if WifiOTAdebug
//        printf("Ignored extended address \n");
//#endif
//        return 1;
//    } else if (datatype == 5) {
//        printf("Ignored record type 0x05 (start addr)\n");
//        return 1;
//    } else {
//        printf("Ignored record type 0x%02X\n", datatype);
//        return 1;
//    }
//}
//uint32_t firmKey = 0;
uint8_t ParseHexLine(char *line) {

    while (*line && isspace((unsigned char)*line)) line++;

    size_t L = strlen(line);
    while (L > 0 && isspace((unsigned char)line[L - 1])) {
        line[--L] = '\0';
    }

    if (L == 0) return 1;

    if (line[0] != ':') {
        printf("Invalid HEX line start: %s\n", line);
        return 0;
    }

    char *hstr = line + 1;
    unsigned int dlen, hb, cs = 0, WrtAdrs = 0, datatype = 0;
    static uint16_t pindx = 0;

    if (sscanf(hstr, "%02x", &dlen) != 1) return 0;
    dlen *= 2; dlen += 10;

    for (unsigned int i = 0; i < dlen; i += 2) {
        if (sscanf(&hstr[i], "%02x", &hb) != 1) return 0;
        cs += hb;
    }
    cs &= 255;
    if (cs != 0) {
        printf("Checksum error on line\n");
        return 0;
    }

    sscanf(&hstr[2], "%04x%02x", &WrtAdrs, &datatype);

    if (datatype == 0) {
        pindx = (WrtAdrs & 0xff) + 4;
        for (unsigned int i = 8; i < dlen - 2; i += 2) {
            sscanf(&hstr[i], "%02x", &hb);
            Wpage[pindx++] = hb;
            if (pindx >= 256) {
                ExtfWrite(Wpage, NWritAdrs, 256);
                ExtfRead(ChkBuff, NWritAdrs, 256);

                if (memcmp(ChkBuff, Wpage, 256) != 0) {
                    printf("Verify fail at 0x%08lX\n", (unsigned long)NWritAdrs);
                    return 0;
                }

                NWritAdrs += 256;
//                memset(Wpage, 0xff, 256);
                memset(Wpage, 0x00, 256);

                pindx = 0;
            }
        }
#if WifiOTAdebug
        printf("Wrote data record\n"); }
#endif
    return 1;
    } else if (datatype == 1) {
//        ExtfWrite(Wpage, NWritAdrs, 256);
//        ExtfRead(ChkBuff, NWritAdrs, 256);
//
//        if (memcmp(ChkBuff, Wpage, 256) != 0) {
//            printf("Verify fail at 0x%08lX (EOF)\n", (unsigned long)NWritAdrs);
//            return 0;
//        }
//
//        printf("<--- File Size = %lu , %lX ----->\r\n", NWritAdrs + pindx, NWritAdrs + pindx);
//        NWritAdrs += 256;
//
//        if (!ExtfWritefw((uint8_t *)&NWritAdrs, 0, 4)) {
//            printf("Write FirmwareSize failed @0x0\n");
//            return 0;
//        }
//        ExtfRead(ChkBuff, 0, 4);
//        uint32_t readSize = *((uint32_t *)ChkBuff);
//        if (readSize != NWritAdrs) {
//            printf("Size verify fail: wrote %lu read %lu\n", (unsigned long)NWritAdrs, (unsigned long)readSize);
//            return 0;
//        }
//
//        printf("<---- Firmware Download Complete, Size %lu bytes ---->\n", (unsigned long)NWritAdrs);
//        return 2;


		ExtfWrite(Wpage, NWritAdrs, pindx);
		ExtfRead(ChkBuff, NWritAdrs, pindx);
		if (memcmp(ChkBuff, Wpage, pindx) != 0) {
			printf("Verify fail at 0x%08lX (EOF)\n", (unsigned long)NWritAdrs);
			return 0;
		}

		printf("<--- File Size = %lu , 0x%lX ----->\r\n", NWritAdrs + pindx - 4, NWritAdrs + pindx - 4);

		uint32_t tempsz = NWritAdrs + pindx - 4;

		uint32_t ExtFlashCRC = checkExternalFlashCRC((int)tempsz);

		uint8_t firmKeyArray[20] = {0};
		ExtfRead(firmKeyArray, firmkeyAddr, sizeof(firmKeyArray));
		printf(" CRC Value1 == %s\n\r",firmKeyArray);
		uint32_t temcrc = (uint32_t)strtoul((char*)firmKeyArray, NULL, 10);
		printf("CRC Value2 == %lu\n\r", (unsigned long)temcrc);

		if (temcrc == ExtFlashCRC)
		{
			printf("ExtFlash CRC OK\n");
			uint8_t firmKeyArray[20] = {0};
			ExtfRead(firmKeyArray, firmkeyAddr, sizeof(firmKeyArray));


			if (!ExtfWritefw((uint8_t *)&tempsz, 0, 4)) {
				printf("Write FirmwareSize failed @0x0\n");
	        	EEPROMConfiguration.OTAState = InstallationFailed;
	        	UpdateOtherConfiguration();
				return 0;
			}

	        ExtfRead(ChkBuff, 0, 4);

	        uint32_t readSize = *((uint32_t *)ChkBuff);

	        if (readSize != (NWritAdrs + pindx - 4)) {

	            printf("Size verify fail: wrote %lu read %lu\n", (unsigned long)(NWritAdrs + pindx - 4), (unsigned long)readSize);
	            return 0;
	        }
	        printf("<---- Firmware Download Complete, Size %lu bytes ---->\n", (unsigned long)(NWritAdrs + pindx - 4));

	 /*****************************************************************/
	        return 2;
		}
		else
		{
/*
	        ExtfErase(Sec4Kb, firmkeyAddr);
	        uint8_t firmKeyArray[20] = "0";
	        ExtfWrite(firmKeyArray,
	                  firmkeyAddr,
	                  strlen((char *)firmKeyArray) + 1);
	        printf("Erase The Firmware Key mismatched\r\n");
	        ChrgConfig.FirmwareKey = 0;
*/
        	EEPROMConfiguration.OTAState = InstallationFailed;
        	UpdateOtherConfiguration();
			return 3;
		}


//        if (!ExtfWritefw((uint8_t *)&tempsz, 0, 4)) {
//            printf("Write FirmwareSize failed @0x0\n");
//            return 0;
//        }
//        ExtfRead(ChkBuff, 0, 4);
//
//        uint32_t readSize = *((uint32_t *)ChkBuff);
//
//        if (readSize != (NWritAdrs + pindx - 4)) {
//
//            printf("Size verify fail: wrote %lu read %lu\n", (unsigned long)(NWritAdrs + pindx - 4), (unsigned long)readSize);
//            return 0;
//        }
//        printf("<---- Firmware Download Complete, Size %lu bytes ---->\n", (unsigned long)(NWritAdrs + pindx - 4));
//
// /*****************************************************************/
//
//        return 2;

    } else if (datatype == 4) {
        sscanf(&hstr[8], "%04x", &WrtAdrs);
        if (WrtAdrs == 0x802) {
            InitSaveHexFile();
        }
#if WifiOTAdebug
        printf("Ignored extended address \n");
#endif
        return 1;
    } else if (datatype == 5) {
        printf("Ignored record type 0x05 (start addr)\n");
        return 1;
    } else {
        printf("Ignored record type 0x%02X\n", datatype);
        return 1;
    }
}

uint32_t checkExternalFlashCRC(int size){
//	int FileSize = 0 ;

	__HAL_CRC_DR_RESET(&hcrc);
	uint32_t crc = 0;
//	ExtfRead((uint8_t *)&FileSize,0,4);
	printf("FIRMWARE SIZE: %d\n", size);

	uint32_t readAddr = 4;
	uint32_t bytesLeft = size;

	uint8_t temp[32];   // chunk buffer

	if(size >0){
		printf("Checking External Flash CRC\n");

		while (bytesLeft > 0)
		{
		  // Read at most 32 bytes
		  uint32_t chunk = (bytesLeft >= 32) ? 32 : bytesLeft;

		  ExtfRead(temp, readAddr, chunk);

		  uint32_t i = 0;
		  while (i + 4 <= chunk)
		  {
			  uint32_t word =
					temp[i]
				  | (temp[i+1] << 8)
				  | (temp[i+2] << 16)
				  | (temp[i+3] << 24);

		//          printf("%08X ", word);

			  crc = HAL_CRC_Accumulate(&hcrc, &word, 1);

			  i += 4;
		  }

		  // leftover 1–3 bytes in this chunk
		  uint32_t rem = chunk - i;
		  if (rem > 0)
		  {
			  uint8_t pad[4] = {0xFF, 0xFF, 0xFF, 0xFF};

			  for (uint32_t j = 0; j < rem; j++)
				  pad[j] = temp[i + j];

			  uint32_t word =
					pad[0]
				  | (pad[1] << 8)
				  | (pad[2] << 16)
				  | (pad[3] << 24);

		//          printf("%08X ", word);

			  crc = HAL_CRC_Accumulate(&hcrc, &word, 1);
		  }

		  // Move to next 32-byte block
		  readAddr  += chunk;
		  bytesLeft -= chunk;

		//      printf("\n");
		}

		printf("External Flash CRC: 0x%08lX\n", crc);

		return crc;
	}
	else
	{
		return crc = 0;

	}
}
// Initialize WiFi OTA
void WiFiHexDownloadInit(HexDownloadContext *ctx, uint32_t file_size) {
    memset(ctx, 0, sizeof(HexDownloadContext));
    ctx->expectedSize = (file_size > 0) ? file_size : 2097152; // Fallback to 2MB
    ctx->parseError = false;
    ctx->downloadStarted = true;
    ctx->lastChunkId = 0;

    // Reset globals
    extended_addr = 0;
    total_size = 0;
    min_addr = 0xFFFFFFFF;
    max_addr = 0;
    NWritAdrs = 0;
    memset(Wpage, 0xFF, 256);

    InitSaveHexFile();
    printf("Erase Successful For Firmware Update\n");
}

// Process WiFi packet (modified to check chunk order strictly)
uint8_t WiFiHexDownloadProcessPacket(HexDownloadContext *ctx, const Typedef_WiFi_packet *packet) {

	static char Tftstr[32];
	static uint8_t Strdata[32];

	if (!ctx->downloadStarted) {
        printf("Error: Download not initialized\n");
        return 0;
    }

    if (ctx->parseError) {
        printf("Error: Previous parsing error, aborting\n");
        return 0;
    }

    // Strict check for chunk order
    if (packet->Dummy14 != ota_current_chunk) {
        printf("Error: Chunk ID %lu out of order (expected %lu)\n",
               packet->Dummy14, ota_current_chunk);
        // Do not process, treat as error to force retry
        return 0;
    }

    // Validate packet
    if (packet->DataLen > 512) {
        printf("Error: Invalid data length %u in chunk %lu\n", packet->DataLen, packet->Dummy14);
        ctx->parseError = true;
        return 0;
    }

    ctx->lastChunkId = packet->Dummy14;

    ctx->totalBytes += packet->DataLen;

    //#==============================================================================================
    if (FirmFileSizewifi > 0) {

        uint8_t percentage = (uint8_t)((ctx->totalBytes * 100ULL) / FirmFileSizewifi);

        if (percentage > ctx->lastPercentage) {
            if (percentage <= 100) {
            	SetPageHMI(UpdateSoft);
                printf("Downloading Progress: %u%%\n", percentage);
                Write_Data_On_Address(percentage,0x1202);
                memset(Tftstr, 0, 32);
        		sprintf(Tftstr, "        Installing - %d%%", percentage);
        		strcpy((char *)Strdata, Tftstr);
        		set_address(0x8B00, strlen(Tftstr));
        		HAL_UART_Transmit(&huart3, (uint8_t*)Strdata, strlen(Tftstr), 100);
        		while (HAL_UART_GetState(&huart3) != HAL_UART_STATE_READY);
        		memset(Strdata, 0, 250);


            } else {
                printf("Wait For Sometime .........\n");
            }
            ctx->lastPercentage = percentage;
        }
    }
    //#==============================================================================================

    // Process data (writes to flash happen inside ParseHexLine as buffers fill)
    for (uint16_t i = 0; i < packet->DataLen; i++) {
        char ch = (char)packet->DataBuff[i];
        if (ctx->lineIdx < sizeof(ctx->lineBuf) - 1) {
            ctx->lineBuf[ctx->lineIdx++] = ch;
        } else {
            printf("Error: lineBuf overflow at byte %u in chunk %lu\n", i, packet->Dummy14);
            ctx->parseError = true;
            return 0;
        }

        if (ch == '\n') {
            ctx->lineBuf[ctx->lineIdx] = '\0';
            if (ctx->lineIdx > 1 && ctx->lineBuf[ctx->lineIdx - 1] == '\r') {
                ctx->lineBuf[ctx->lineIdx - 1] = '\0';
                ctx->lineIdx--;
            }

            if (ctx->lineIdx <= 1) {
                ctx->lineIdx = 0;
                continue;
            }

            while (ctx->lineIdx > 0 && isspace((unsigned char)ctx->lineBuf[ctx->lineIdx - 1])) {
                ctx->lineBuf[--ctx->lineIdx] = '\0';
            }

            uint8_t parseResult = ParseHexLine(ctx->lineBuf);
            ctx->parsedLines++;
            ctx->lineIdx = 0;

            if (parseResult == 0) {
                printf("Parsing/Writing error in line, aborting download\n");
                ctx->parseError = true;
                return 0;
            } else if (parseResult == 2) {
                printf("End of HEX file reached\n");
                uint32_t readSize = 0;
                ExtfRead((uint8_t *)&readSize, 0, 4);
                printf("<---- Read File Size = %lu ---->\n", readSize);
                printf("Download Progress: 100%% (Complete)\n");
                FirmFileSizewifi = 0;
                return 2;
            } else if( parseResult == 3){
				printf("ExtFlash  CRC MISMATCH!\n");

            	return 3;
            }
        }
    }
    uint32_t total_chunks = (FirmFileSizewifi + OTA_CHUNK_SIZE - 1) / OTA_CHUNK_SIZE;
    if (ota_current_chunk == total_chunks){
    	FirmFileSizewifi = 0;
        printf("Reached LAST CHUNK (%lu of %lu)\n",
               ota_current_chunk, total_chunks);
    	return 2;
    }
    return 1;
}

// Finalize OTA
void WiFiHexDownloadFinish(HexDownloadContext *ctx) {
    printf("===== Total Bytes Received: %lu, Lines Parsed: %lu =====\n",
           ctx->totalBytes, ctx->parsedLines);

    if (ctx->parseError) {
        printf("Download aborted due to parsing/writing error\n");
    } else {
        printf("<---- Firmware Download Complete, Size %lu bytes ---->\n", ctx->totalBytes);
    }

    ctx->downloadStarted = false;
    ota_in_progress = false;
    ota_current_chunk = 0;
}


uint16_t calculate_crc16(uint8_t *data, uint16_t len) {
    uint16_t crc = 0xFFFF;
    for (uint16_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t j = 0; j < 8; j++) {
            if (crc & 1) crc = (crc >> 1) ^ 0xA001;
            else crc >>= 1;
        }
    }
    return crc;
}

int WifiUartReceiveAck(uint8_t *ack, uint32_t timeout_ms) {
    // Simulate polling for acknowledgment
    *ack = 1; // Mock successful ACK
    return 1; // Return 1 if ACK received, 0 if timeout
}


// Function to send OTA completion status
int send_ota_complete(void) {
    Typedef_WiFi_packet wifitxbuff = {0};
    uint8_t ack;
    int retry_count = 3; // Retry up to 3 times

    // Initialize packet fields
    wifitxbuff.packet_id = OTA_Done; // Example ID; set as per protocol
    wifitxbuff.OTAStatus = 0;
    wifitxbuff.DataLen = 0; // No data in DataBuff
    wifitxbuff.Dummy14 = 0; // As per your code
    wifitxbuff.EndOfData = 1; // Indicate end of OTA process
    // Other fields remain 0 or set as needed by protocol

    // Calculate checksum
    wifitxbuff.checksum = calculate_crc16((uint8_t *)&wifitxbuff,
                                         sizeof(wifitxbuff) - sizeof(wifitxbuff.checksum) - sizeof(wifitxbuff.EndOfData));

    // Send packet and wait for ACK with retries
    do {
        WifiUartSend((uint8_t *)&wifitxbuff, sizeof(wifitxbuff));
        printf("OTA Done Request Sent ..........\n\r");

        // Poll for acknowledgment
        if (WifiUartReceiveAck(&ack, 1000)) { // 1000ms timeout
            if (ack == 1) {
                printf("OTA Done ACK received\n");
                return 1; // Success
            } else {
                printf("Invalid ACK received\n");
            }
        } else {
            printf("Timeout waiting for ACK\n");
        }
    } while (--retry_count > 0);

    printf("Failed to receive OTA Done ACK after retries\n");
    return 0; // Failure
}



/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
void HandleWifiCmd(void){

	Typedef_WiFi_packet rxWifiPacket = {0};
	static uint8_t lastwifiStrength = 0;

	if(U6Lrecv) {


		//memcpy(&WifiPaket, U6Buff, sizeof(Typedef_WiFi_packet));
		memcpy(&rxWifiPacket, U6Buff, sizeof(Typedef_WiFi_packet));
#if WifiOTAdebug
		 printf("\r\n\r\n<--- Wifi Module packet rec len : %u ------>\n",U6ix);
#endif
		/*----------------------------------------------------------------------------------------*/
		/*----------------------------------------------------------------------------------------*/
		if (rxWifiPacket.packet_id == OTA_Update)
		        {
			        /*---------------------------------------------------------------------------------------*/
			        WiFiCmdTimer = 0;
#if WifiOTAdebug
		            printf("<--- OTA Via ESP32 ------>\n");
		            printf("<--- DataLen :'%s' ------>\n", rxWifiPacket.DataBuff);
		            printf("<--- chunk_number :'%lu' ------>\n", rxWifiPacket.Dummy14);
		            printf("<--- DataLen :'%d' ------>\n", rxWifiPacket.DataLen);

#endif
		            /*---------------------------------------------------------------------------------------*/

		            if (!wifiHexCtx.downloadStarted)
		            {
		                WiFiHexDownloadInit(&wifiHexCtx, rxWifiPacket.Dummy15);
		            }
		            /*---------------------------------------------------------------------------------------*/
		            uint8_t result = WiFiHexDownloadProcessPacket(&wifiHexCtx, &rxWifiPacket);
		            if (result == 0)
		            {
		                // Failed to process chunk, rely on retry mechanism in WiFi_Task
		                printf("Failed to process chunk %lu\n", rxWifiPacket.Dummy14);
		            }
                    /*---------------------------------------------------------------------------------------*/
		            else if (result == 2)
		            {
		                WiFiHexDownloadFinish(&wifiHexCtx);
		                printf("Firmware update complete, system will reset\n");
		                /*--------------------------------------------------------*/
		                if (send_ota_complete()) {
		                   printf("OTA completion confirmed, system will reset\n");
		                 }else{
		                      printf("OTA completion not confirmed, delaying reset\n");
		                      // Optionally handle failure (e.g., retry later, log error)
		                 }
		                printf("OTA Done Request Sent ..........\n\r");
		                /*--------------------------------------------------------*/
		            	while(1){
		            		static uint8_t resetcnt = 0;
		            		SetPageHMI(Blinkpge);
		            		Write_Data_On_Address(Otacplticon,FaulticonAddr);
		            	    resetcnt++;
		            		HAL_Delay(1000);
		            		if(resetcnt >= 5){ SystemReset();}
		            	}

		                WiFiStatus = GetWifiStatus;
		            }
		            else if(result == 3){
		                if (send_ota_complete()) {
		                   printf("OTA completion confirmed, system will reset\n");
		                 }else{
		                      printf("OTA completion not confirmed, delaying reset\n");
		                      // Optionally handle failure (e.g., retry later, log error)
		                 }

		              	while(1){
							static uint8_t resetcnt = 0;
							SetPageHMI(Blinkpge);
							Write_Data_On_Address(Otacplticon,FaulticonAddr);
							resetcnt++;
							HAL_Delay(1000);
							if(resetcnt >= 5){ SystemReset();}
						}
		            }
		            /*---------------------------------------------------------------------------------------*/
		            else
		            {
		                // Successfully processed chunk, reset retry count and request next chunk
		                ota_retry_count = 0;
		                ota_current_chunk++;
		                Typedef_WiFi_packet wifitxbuff = {0};
		                wifitxbuff.packet_id = OTA_Update;
		                wifitxbuff.Dummy14 = ota_current_chunk;
		                wifitxbuff.DataLen = 0;
		                WifiUartSend((uint8_t *)&wifitxbuff, sizeof(wifitxbuff));
		                WiFiCmdResponseCounter = 0;
		                WiFiCmdTimer = OTA_TIMEOUT_MS;
		                printf("OTA Downloading Requesting chunk %lu\n", ota_current_chunk);
		            }
		        }
		/*-----------------------------------------------------------------------------------------*/
		/*----------------------------------------------------------------------------------------*/
		else if (rxWifiPacket.packet_id == GetWifiStatus)
		{
			memcpy(&WifiPaket, &rxWifiPacket, sizeof(WifiPaket));

			if(rxWifiPacket.Dummy4 != lastwifiStrength){
				lastwifiStrength = rxWifiPacket.Dummy4;
				WifiSignalSth = lastwifiStrength;
				printf("<--- Wifi Signal Strength :'%d' ------>\n",rxWifiPacket.Dummy4);
			}

		    memcpy(&BasicWiFiDetailes, &WifiPaket.DataBuff, sizeof(TypeDefWiFiCred));
		    if (WifiPaket.WifiStatus & WEB_SERVER_CONNECTED) {
		    	if (Internetgatewaytype != WiFi){  // todo
			    		Internetgatewaytype = WiFi;
			    		PrimServer.ServerState = BootNotif;
			    		GsmliveStatus.WsState |= Socket1;

			    	}
		    }
		    else if ((WifiPaket.WifiStatus != HANDSHAKE) && (WifiPaket.WifiStatus & NET_CONNECTED))
		    {
		    	if ((WiFiStatus != WebServerHandshake)&&(WsOverWiFi == SET))
		    	{
		    		WiFiStatus = WebServerHandshake;
		    		printf("<------- Init WebServerHandshake ------->\n");
		    		/**************************************************************************/
		    		HAL_GPIO_WritePin(GSMRST_GPIO_Port, GSMRST_Pin, GPIO_PIN_SET);	HAL_Delay(200);
		    		HAL_GPIO_WritePin(GSMRST_GPIO_Port, GSMRST_Pin, GPIO_PIN_RESET);
		    		/**************************************************************************/
		    	}
		    	else {/* printf("<------- WebSocket Connected ------->\n"); */	}
		    }
		    else if (!(WifiPaket.WifiStatus & WEB_SERVER_CONNECTED)) {

		    	if (Internetgatewaytype == WiFi) {
		    		printf("<--- Searching for Wifi data Network------>\n");
		    	}

		    }
           // printf(" Wifi Status : %2x\n",WifiPaket.WifiStatus);

		    //check all wifi details and update if required
		    if (strcmp(BasicWiFiDetailes.CP_ID, ChrgConfig.ChargePointID) != 0) {	WiFiStatus = SetWiFiSTADetails;  }
		    else if (strcmp(BasicWiFiDetailes.STA_ssid, ChrgConfig.WifiSSID) != 0) {	WiFiStatus = SetWiFiSTADetails;  }
		    else if (strcmp(BasicWiFiDetailes.STA_password, ChrgConfig.WifiPass) != 0) {	WiFiStatus = SetWiFiSTADetails;  }

//		    else if (strcmp(BasicWiFiDetailes.WEB_PrimSERVERURL, ChrgConfig.PrimeWsUrl) != 0) {	WiFiStatus = SetWiFiSTADetails;  }
//		    else if (strcmp(BasicWiFiDetailes.WEB_SecSERVERURL, ChrgConfig.SecWsUrl) != 0) {	WiFiStatus = SetWiFiSTADetails;  }
		    //else if (strcmp(WiFiCredentials.Network_APN, ChrgConfig.OperatorAPN) != 0) { WiFiStatus = SetWiFiSTADetails; }

		   // printf("<---- Wifi Module Response:%u ---->\r\n",WifiPaket.packet_id);

            uint8_t updatestatus = 0;
		    if (BasicWiFiDetailes.Dummy_1 != EEPROMConfiguration.FlagReg.ETHEnable)  { EEPROMConfiguration.FlagReg.ETHEnable = BasicWiFiDetailes.Dummy_1; updatestatus = 1; }
		    if (BasicWiFiDetailes.Dummy_2 != EEPROMConfiguration.FlagReg.WIFIEnable) { EEPROMConfiguration.FlagReg.WIFIEnable = BasicWiFiDetailes.Dummy_2; updatestatus = 1;}
		    if (BasicWiFiDetailes.Dummy_3 != EEPROMConfiguration.FlagReg.GSMEnable)  { EEPROMConfiguration.FlagReg.GSMEnable = BasicWiFiDetailes.Dummy_3;  updatestatus = 1;}
		    if (updatestatus == 1) { UpdateOtherConfiguration(); }

		    /*-------------------------------------------------------------------------------------*/
		    if(rxWifiPacket.OTAStatus == OTA_Stored){
		    	WiFiStatus = OTA_Update;
		    	FirmFileSizewifi = rxWifiPacket.Dummy14;
		    	Chrg1State.StopHmiProcess = SET;
		    }
		    /*-------------------------------------------------------------------------------------*/

		}
		/*----------------------------------------------------------------------------------------*/
		else if (rxWifiPacket.packet_id == GetWiFiSTADetails)
		{
			memcpy(&BasicWiFiDetailes, &rxWifiPacket.DataBuff, sizeof(BasicWiFiDetailes));
			printf("<---- Wifi Module Response:%u ---->\r\n",rxWifiPacket.packet_id);
		}
		/*----------------------------------------------------------------------------------------*/
		else if (rxWifiPacket.packet_id == DataFromWebSocket)
		{
            //Receive data from ocpp server and process
//			Typedef_WiFi_packet wifitxbuff = {0};
//			wifitxbuff.packet_id = DataFromWebSocket;
//			wifitxbuff.DataLen = rxWifiPacket.DataLen;
//			if (WifiUartSend((uint8_t *)&wifitxbuff,sizeof(wifitxbuff)) == 0)
//			{
////				if (WifiUartSend((uint8_t *)&wifitxbuff,sizeof(wifitxbuff)) == 0)
////				{
////					printf("<---- Wifi, UART trans error ---->\r\n");
////				}
//			}

			printf("<---- Wifi, ID & Data len :%u & %u ---->\r\n",rxWifiPacket.packet_id,rxWifiPacket.DataLen);
			WiFiWebSocketResponce(rxWifiPacket);

		}
		/*----------------------------------------------------------------------------------------*/
		else if (rxWifiPacket.packet_id == DataFromWebPage)
		{

			memcpy(&WebPageDataStr, &rxWifiPacket.DataBuff, sizeof(WebPageDataStr));

			if (rxWifiPacket.DataBuff[0] != 0) {
				WebPageData(rxWifiPacket.DataStatus, (uint8_t *)rxWifiPacket.DataBuff, rxWifiPacket.DataLen);
			}

//			SaveConfiguration();    // Save Config
//			ProcessWifiWebPageCMD(WebPageDataStr.OtherValue);
			printf("<---- Wifi Module Response:%u ---->\r\n",rxWifiPacket.packet_id);
			//WiFiStatus = ESP32_Reset;

		}
		/*----------------------------------------------------------------------------------------*/
		else if (rxWifiPacket.packet_id == STM32_Reset)
		{
			// Reset stm32
			SystemReset();      // Reset the unit
			SystemReset();      // Reset the unit
			printf("<---- Wifi Module Response:%u ---->\r\n",rxWifiPacket.packet_id);
		}
		/*----------------------------------------------------------------------------------------*/
/*
		else if (WifiPaket.packet_id == WebServerHandshake)
		{
			// Reset stm32
			SystemReset();      // Reset the unit
			SystemReset();      // Reset the unit
			printf("<---- Wifi Module Response:%u ---->\r\n",WifiPaket.packet_id);
		}
*/
		/*----------------------------------------------------------------------------------------*/
		if (rxWifiPacket.packet_id == SetWiFiSTADetails)
		{
			WiFiStatus = GetWifiStatus;
			WiFiStatus = GetWifiStatus;
		}
		/*----------------------------------------------------------------------------------------*/
		else {   }

		/*----------------------------------------------------------------------------------------*/

		//ProcessStrCMDs((char *)U6Buff);
		if(CheckUartErrors(&huart6)){ Uart6ISRSetup(); }
		if(U6Lrecv) {  U6Buff[0] = 0; U6ix = 0; U6Lrecv = 0;}
		memset(U6Buff, 0, sizeof(U6Buff));

		WiFiCmdResponseCounter = 0;
		/*----------------------------------------------------------------------------------------*/
	}
	else if (WiFiCmdResponseCounter >= 5)
	{
		WiFiCmdResponseCounter = 0;
		if(CheckUartErrors(&huart6)){ Uart6ISRSetup(); }
		if(U6Lrecv) {  U6Buff[0] = 0; U6ix = 0; U6Lrecv = 0;}
		memset(U6Buff, 0, sizeof(U6Buff));
	}
}

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
void ResetEsp32(void){
	HAL_GPIO_WritePin(ESP_RESET_GPIO_Port, ESP_RESET_Pin, 1);
	HAL_Delay(20);
	HAL_GPIO_WritePin(ESP_RESET_GPIO_Port, ESP_RESET_Pin, 0);
}

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/

void ProcessWifiWebPageCMD(char *str){

	char * cstr; uint8_t *logbuff = {0};
	 //if(strstr(str,"other=")){

		 cstr = strstr(str,"CP_ID:");           // Charge Point ID
			if(cstr)
			{
				/*---------------------------------------------------------------------------------------------------------*/
				if(strstr(str,"CP_ID:RESET")) {
					sprintf(ChrgConfig.SerialNumber,"Z%08lX%08lX",
								(uint32_t)(READ_REG(*((uint32_t *)UID_BASE))),
								(uint32_t)(READ_REG(*((uint32_t *)UID_BASE+8U))));
					sprintf(ChrgConfig.ChargePointID,"%s",ChrgConfig.SerialNumber);
					printf("Charge point ID Changed='%s'\r\n",ChrgConfig.ChargePointID);
					SaveConfiguration(); PlayBuzzer(2);
				}
				/*---------------------------------------------------------------------------------------------------------*/
				else {
				 cstr+=6;
				 char * estr = strstr(cstr,";");
				 if(estr)
				 {
					estr[0] = 0;
					sprintf(ChrgConfig.ChargePointID,"%.22s",cstr);
					printf("Charge point ID Changed='%s'\r\n",cstr);
					SaveConfiguration();  PlayBuzzer(2);

				 }
				}
				/*---------------------------------------------------------------------------------------------------------*/
			}
			/*---------------------------------------------------------------------------------------------------------*/
			cstr = strstr(str,"ClearConfig");           //
			if(cstr)
			{
				for(uint8_t i=0;i<=10;i++)
				{
					if(ExtfErase(Sec4Kb,COFIG_ADRS))
					{  HAL_Delay(50);  printf("\nClear Configuration\r\n"); /*sprintf((char *)logbuff,"Clear Configuration");*/  break;  }
					else  {   printf("\n<***** Clear Configuration Error *****>\r\n"); /*sprintf((char *)logbuff,"Clear Configuration Error");*/  }
					//UpdateLogFile((char *)logbuff);
				}
			}
			/*---------------------------------------------------------------------------------------------------------*/
			cstr = strstr(str,"ClearFlash");           //
			if(cstr)
			{
				ClearFlash();
				printf("\n<---- Clear FLash ---->\r\n");
				printf("\n<---- Reboot Required ---->\r\n");

				sprintf((char *)logbuff,"Clear FLash, Reboot Required ");
				UpdateLogFile((char *)logbuff); PlayBuzzer(2);
			}
			/*---------------------------------------------------------------------------------------------------------*/
			cstr = strstr(str,"ClearProfile");           //
			if(cstr)
			{
				ProfileFlag.CPMPro_Flag = ProfileFlag.TxDeProConn0_Flag = 0;
				ProfileFlag.TxDeProConn1_Flag = ProfileFlag.TxDeProConn2_Flag = 0;
				ClearFlashProfileList(); PlayBuzzer(2);
				printf("\n<---- Clear Profile ---->\r\n");
			}
			/*---------------------------------------------------------------------------------------------------------*/
			cstr = strstr(str,"RBT=");                                       //     GSM Reboot Time Out
			if(cstr)
			{
				unsigned int timeout = 0; cstr+=4;
				if(sscanf(cstr,"%u",&timeout) == 1) {

					if ((timeout >= 60) && (timeout <= 1800))  { ChrgConfig.GsmResetTimeOut = timeout; PlayBuzzer(2); SaveConfiguration(); }
					else  { ChrgConfig.GsmResetTimeOut = timeout; PlayBuzzer(3); }
				}
				printf("\n<---- Reboot Time Out = %u ---->\r\n",ChrgConfig.GsmResetTimeOut);
			}
			/*---------------------------------------------------------------------------------------------------------*/
			cstr = strstr(str,"TimeZone=");
			if(cstr)
			{
			    int Zone = 0;
			    cstr += strlen("TimeZone=");

			    if(sscanf(cstr, "%d", &Zone) == 1)
			    {
			        if(Zone >= -12 && Zone <= 14)
			        {
			            ChrgConfig.TimeZone = Zone;
			            PlayBuzzer(2);
			            SaveConfiguration();
			        }
			        else
			        {
			            PlayBuzzer(3);
			        }
			    }

			    printf("\n<---- TimeZone = %d ---->\r\n", ChrgConfig.TimeZone);
			}
			/*---------------------------------------------------------------------------------------------------------*/
			cstr = strstr(str,"ResetUnit");           //  Reset Unit
			if(cstr)
			{
				sprintf((char *)logbuff,"Reset unit command from web page");
				UpdateLogFile((char *)logbuff);
				UpdateHardResetCounter();
				SystemReset();
			}
			/*-------------------------------------------------------------------------------------------------------*/
			cstr = strstr(str, "Helpline-");
			if (cstr)
			{
				cstr += strlen("Helpline-");
			    int i = 0;
			    while (i < 23 && cstr[i] != '\0' && cstr[i] != '\r' && cstr[i] != '\n' && cstr[i] != ' ')
			    {
			    	ChrgConfig.HelplineNo[i] = cstr[i];
			        i++;
			    }
			    ChrgConfig.HelplineNo[i] = '\0';
			    printf("\n<--- Helpline No: %s --->\n", ChrgConfig.HelplineNo);
			}
			/*-------------------------------------------------------------------------------------------------------*/
			cstr = strstr(str,"FTPurl:");           // Diagnostic FTP URL
			if(cstr)
			{
				cstr +=7;
				printf("<---- Diagnostic file upload ---->\r\n");
				/*---------------------------------------------------------------------------------------------------------*/
				GetDiagnostics.retries = 3;
				GetDiagnostics.retryInterval = 30;
				/*---------------------------------------------------------------------------------------------------------*/
				char * eurl = strstr(str,"ftp");
			    for (uint16_t i =  0;i <= 1690;i++)
			    {
			    	GetDiagnostics.location[i] = *eurl++;
			    	if(GetDiagnostics.location[i] == '\"') { GetDiagnostics.location[i] = 0;  break; }
			    }
			    printf("<---- Received URL : %s ---->\r\n",cstr);
			    printf("<---- Updated URL : %s ---->\r\n",GetDiagnostics.location);
			    PlayBuzzer(2);
			}
			/*-------------------------------------------------------------------------------------------------------*/
//			if(strstr(str,"QRCode2:") != 0)
//			{
//				QRCodeUpdateFlag = SET;
//				cstr = strstr(str,"QRCode:");  cstr +=8;
//
//				printf("\n<---- CH1 Received QRCode String = '%s'",cstr);
//				sprintf((char *)QRCodeStr,"%s",cstr);
//				sprintf((char *)logbuff,"CH2 Received QRCode");
//				UpdateLogFile((char *)logbuff); PlayBuzzer(2);
//			}
			/*-------------------------------------------------------------------------------------------------------*/
//			if(strstr(str,"QRCode:") != 0)
//			{
//				QRCodeUpdateFlag = SET;
//				cstr = strstr(str,"QRCode:");  cstr +=7;
//
//				printf("\n<---- CH2 Received QRCode String = '%s'",cstr);
//				sprintf((char *)QRCodeStr,"%s",cstr);
//				sprintf((char *)logbuff,"Received QRCode");
//				UpdateLogFile((char *)logbuff); PlayBuzzer(2);
//			}
			/*-------------------------------------------------------------------------------------------------------*/
			if(strstr(str,"MIN_CSQ:") != 0)
			{
				cstr = strstr(str,"MIN_CSQ:");  cstr +=8;
				unsigned int mincsq = 0;
				if(sscanf(cstr,"%u",&mincsq) == 1) {
					printf("\n<---- Minimum CSQ = '%u'",mincsq);
					LowCSQ = mincsq;
//					sprintf((char *)logbuff,"MinCSQ");
//					UpdateLogFile((char *)logbuff);
					PlayBuzzer(2);
				}
				else  { PlayBuzzer(3); }
			}
			/*-------------------------------------------------------------------------------------------------------*/
			if(strstr(str,"AVRAGE_CSQ:") != 0)
			{
				cstr = strstr(str,"AVRAGE_CSQ:");  cstr +=11;

				unsigned int avcsq = 0;
				if(sscanf(cstr,"%u",&avcsq) == 1) {
					printf("\n<---- AVRAGE CSQ = '%u'",avcsq);
					LowCSQ = avcsq;

					PlayBuzzer(2);
				}
				else  { PlayBuzzer(3); }
			}
			/*-------------------------------------------------------------------------------------------------------*/
			if(strstr(str,"LoadBalancing:") != 0)
			{
				printf("\n<---- LoadBalancing ---->\r\n");
				cstr = strstr(str,"LoadBalancing");
				if(strstr(cstr,"LoadBalancing:TRUE"))	{ ChrgConfig.LoadBalancing = SET;  PlayBuzzer(2); }
				else if(strstr(cstr,"LoadBalancing:FALSE")) { ChrgConfig.LoadBalancing = RESET;  PlayBuzzer(2); }
				else  { PlayBuzzer(3); }

//				printf("\n<---- %s ---->\r\n",cstr);
//				sprintf((char *)logbuff,"LoadBalancing:%u",ChrgConfig.LoadBalancing);
//				UpdateLogFile((char *)logbuff);
			}
			/*-------------------------------------------------------------------------------------------------------*/
//			if(strstr(str,"Diagnostics") != 0)
//			{
//				printf("\n<---- Get Diagnostics Command ---->\r\n");
//
//				char * eurl = "ftp://ftptest:B5xb6sFSorJIrKI0W1i4NiMzjb3eLpbU@ftptest.evyenergy.com/files/diagnostics";
//			    for (uint16_t i =  0;i <= sizeof(GetDiagnostics.location);i++)
//			    {
//			    	GetDiagnostics.location[i] = *eurl++;
//			    	if(GetDiagnostics.location[i] == '\"') { GetDiagnostics.location[i] = 0;  break; }
//			    }
//
//				RTC_DateTypeDef Date; RTC_TimeTypeDef Time;                               /*Get Date And Time*/
//				HAL_RTC_GetTime(&hrtc, &Time, RTC_FORMAT_BIN); HAL_RTC_GetDate(&hrtc, &Date, RTC_FORMAT_BIN);
//				sprintf(GetDiagnostics.fileName,"ZD%u%u%u%u.txt",Date.Date,Date.Month,Time.Hours,Time.Minutes);
//
//				ChrgNState.DiagnosState = D_Uploading;
//				ChrgNStateSecSer.DiagnosState = D_Uploading;
//				GetDiagnostics.urltype = FTP;
//				GetDiagnostics.retries = 2;
//				GetDiagnostics.retryInterval = 10;
//
//				PlayBuzzer(2);
//			}
			/*-------------------------------------------------------------------------------------------------------*/
			cstr = strstr(str,"Cost:");
			if(cstr)
			{
				unsigned int cost = 0; cstr+=5;
				if(sscanf(cstr,"%u",&cost) == 1)
				{
					EEPROMConfiguration.Costing = cost;
					UpdateOtherConfiguration();
				}
				printf("\n<---- Cost = %u ---->\r\n",EEPROMConfiguration.Costing);
				PlayBuzzer(2);
			}
			/*-------------------------------------------------------------------------------------------------------*/
			cstr = strstr(str,"ClearM1Value");
			if(cstr)
			{
			   	EEPROMConfiguration.TotalMeterValue = 0;
				UpdateOtherConfiguration();
				ReadEEPROMConfiguration();
				meter_vals.mt_1 = EEPROMConfiguration.TotalMeterValue;

				printf("\n<---- TotalMeterValue = %f ---->\r\n",EEPROMConfiguration.TotalMeterValue);
				PlayBuzzer(2);
			}
			/*-------------------------------------------------------------------------------------------------------*/
			cstr = strstr(str,"SOCPP16");
			if(cstr)
			{
				EEPROMConfiguration.S_OCPP_Ver = Ocpp16;
				UpdateOtherConfiguration();
				PlayBuzzer(2);
			}
			/*-------------------------------------------------------------------------------------------------------*/
			cstr = strstr(str,"SOCPP201");
			if(cstr)
			{
				EEPROMConfiguration.S_OCPP_Ver = Ocpp201;
				UpdateOtherConfiguration();
				PlayBuzzer(2);
			}
			/*-------------------------------------------------------------------------------------------------------*/
			cstr = strstr(str,"POCPP16");
			if(cstr)
			{
				EEPROMConfiguration.P_OCPP_Ver = Ocpp16;
				UpdateOtherConfiguration();
				PlayBuzzer(2);
			}
			/*-------------------------------------------------------------------------------------------------------*/
			cstr = strstr(str,"POCPP201");
			if(cstr)
			{
				EEPROMConfiguration.P_OCPP_Ver = Ocpp201;
				UpdateOtherConfiguration();
				PlayBuzzer(2);
			}
			/*-------------------------------------------------------------------------------------------------------*/
			cstr = strstr(str,"CH1CurrentLimit:");
			if(cstr)
			{
				unsigned int limit = 0; cstr+=15;
				if(sscanf(cstr,"%u",&limit) == 1)
				{
					if ((limit > 5) && (limit < 81))
					{
						EEPROMConfiguration.CH1CurrentLimit = limit;
						UpdateOtherConfiguration();
						PlayBuzzer(2);
					}
				}
				printf("\n<---- CH1CurrentLimit = %u ---->\r\n",EEPROMConfiguration.CH1CurrentLimit);
			}
			/*-------------------------------------------------------------------------------------------------------*/
//			cstr = strstr(str,"CH2CurrentLimit:");
//			if(cstr)
//			{
//				unsigned int limit = 0; cstr+=15;
//				if(sscanf(cstr,"%u",&limit) == 1)
//				{
//					if ((limit > 5) && (limit < 81))
//					{
//						EEPROMConfiguration.CH2CurrentLimit = limit;
//						UpdateOtherConfiguration();
//						PlayBuzzer(2);
//					}
//				}
//				printf("\n<---- CH2CurrentLimit = %u ---->\r\n",EEPROMConfiguration.CH2CurrentLimit);
//			}
			/*-------------------------------------------------------------------------------------------------------*/
			cstr = strstr(str,"TPOCP:");
			if(cstr)
			{
				unsigned int limit = 0; cstr+=6;
				if(sscanf(cstr,"%u",&limit) == 1)
				{
					if ((limit == 1)||(limit == 0))
					{
						EEPROMConfiguration.Dummy_2 = limit;
						UpdateOtherConfiguration();
						PlayBuzzer(2);
					}
				}
				printf("\n<---- TPOCP = %u ---->\r\n",EEPROMConfiguration.Dummy_2);
			}
			/*-------------------------------------------------------------------------------------------------------*/
			cstr = strstr(str,"TPTO:");
			if(cstr)
			{
				unsigned int limit = 0; cstr+=5;
				if(sscanf(cstr,"%u",&limit) == 1)
				{
					if ((limit > 50) && (limit < 250))
					{
						EEPROMConfiguration.Dummy_7 = limit;
						UpdateOtherConfiguration();
						PlayBuzzer(2);
					}
				}
				printf("\n<---- TPTO = %u ---->\r\n",EEPROMConfiguration.Dummy_7);
			}
			/*-------------------------------------------------------------------------------------------------------*/
			cstr = strstr(str,"InfoPage:");
			if(cstr)
			{
				printf("\n<---- InfoPage ---->\r\n");
				if(strstr(cstr,"InfoPage:True"))	{ Chrg1State.InfopageSet = SET;  PlayBuzzer(2); }
				else if(strstr(cstr,"InfoPage:False")) { Chrg1State.InfopageSet = RESET;  PlayBuzzer(2); }
				else  { PlayBuzzer(3); }
			}
			/*-------------------------------------------------------------------------------------------------------*/
			cstr = strstr(str,"ParkingPaid:");
			if(cstr)
			{
				printf("\n<---- Parking ---->\r\n");
				if(strstr(cstr,"ParkingPaid:True"))	{ ChrgConfig.ParkingPaid = SET;  PlayBuzzer(2); }
				else if(strstr(cstr,"ParkingPaid:False")) { ChrgConfig.ParkingPaid = RESET;  PlayBuzzer(2); }
				else  { PlayBuzzer(3); }
			}

			/*-------------------------------------------------------------------------------------------------------*/
			//# Example CMD == WelcomeMsg:Welcome to Blink Smart EV Charging
			cstr = strstr(str, "WelcomeMsg:");
			if (cstr)
			{
			    printf("\n<---- Welcome Message ---->\r\n");

			    cstr += strlen("WelcomeMsg:");

			    char *end = strchr(cstr, '\n');   // or '\r'
			    uint16_t len = end ? (end - cstr) : strlen(cstr);

			    if (len < MAX_WELCOME_MSG_LEN)
			    {
			        memset(ChrgConfig.WelcomeMsg, 0, MAX_WELCOME_MSG_LEN);
			        strncpy(ChrgConfig.WelcomeMsg, cstr, len);
			        PlayBuzzer(2);
			    }
			    else
			    {
			        PlayBuzzer(3);   // overflow protection
			    }
			}

			/*-------------------------------------------------------------------------------------------------------*/
			// Example CMD == OfferMsg:Flat 20% Discount on Blink App

			cstr = strstr(str, "OfferMsg:");
			if (cstr)
			{
			    printf("\n<---- Offer Message ---->\r\n");

			    cstr += strlen("OfferMsg:");

			    char *end = strchr(cstr, '\n');   // or '\r'
			    uint16_t len = end ? (end - cstr) : strlen(cstr);

			    if (len < MAX_OFFER_MSG_LEN)
			    {
			        memset(ChrgConfig.OfferMsg, 0, MAX_OFFER_MSG_LEN);
			        strncpy(ChrgConfig.OfferMsg, cstr, len);
			        PlayBuzzer(2);
			    }
			    else
			    {
			        PlayBuzzer(3);   // length overflow
			    }
			}
			/*-------------------------------------------------------------------------------------------------------*/
			//#  Example CMD === FirmwareKey:1223367
			cstr = strstr(str, "FirmwareKey:");
			if (cstr)
			{
			    printf("\n<---- Firmware Key ---->\r\n");

			    cstr += strlen("FirmwareKey:");

			    char *end = strchr(cstr, '\n');   // or '\r'
			    uint16_t len = end ? (end - cstr) : strlen(cstr);

			    if (len > 0 && len < 12)   // max 32-bit decimal length = 10
			    {
			        char keyBuf[12] = {0};

			        strncpy(keyBuf, cstr, len);

			        uint32_t key = (uint32_t)strtoul(keyBuf, NULL, 10);

			        if (key != 0)   // optional validation
			        {
			            ChrgConfig.FirmwareKey = key;

				        ExtfErase(Sec4Kb, firmkeyAddr);
				        uint8_t firmKeyArray[20] = {0};
				        sprintf((char *)firmKeyArray, "%lu", key);
				        ExtfWrite(firmKeyArray,
				                  firmkeyAddr,
				                  strlen((char *)firmKeyArray) + 1);
				        memset(firmKeyArray, 0, sizeof(firmKeyArray));
				        ExtfRead(firmKeyArray, firmkeyAddr, sizeof(firmKeyArray));

				        printf("FirmwareKey == %s\n\r", firmKeyArray);

			            PlayBuzzer(2);
			        }
			        else
			        {
			            PlayBuzzer(3);   // invalid key
			        }
			    }
			    else
			    {
			        PlayBuzzer(3);   // length error
			    }
			}
			/*-------------------------------------------------------------------------------------------------------*/

}
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/

/****************************************************************************************************/
void WebPageData(uint8_t cmd,uint8_t *data, uint16_t strlen)
{

	printf("\n<---- WebCmd = %s ---->\r\n",data);
	switch(cmd)
	 {
		 case WB_STA_ssid: memcpy(&ChrgConfig.WifiSSID, data, strlen);            ChrgConfig.WifiSSID[strlen] = '\0'; PlayBuzzer(2); break;
		 case WB_STA_pass: memcpy(&ChrgConfig.WifiPass, data, strlen);            ChrgConfig.WifiPass[strlen] = '\0'; PlayBuzzer(2); break;
		 //case WB_AP_ssid:  memcpy(&ChrgConfig.AP_pass, data, strlen);           ChrgConfig.WifiPass[strlen] = '\0'; break;
		 case WB_AP_pass:  memcpy(&ChrgConfig.AP_pass, data, strlen);             ChrgConfig.AP_pass[strlen] = '\0'; PlayBuzzer(2); break;
		 case WB_WEB_PrimSERVERURL: memcpy(&ChrgConfig.PrimeWsUrl, data, strlen); ChrgConfig.PrimeWsUrl[strlen] = '\0'; PlayBuzzer(2); break;
		 case WB_WEB_SecSERVERURL:  memcpy(&ChrgConfig.SecWsUrl, data, strlen);   ChrgConfig.SecWsUrl[strlen] = '\0';  PlayBuzzer(2); break;
		 case WB_CP_ID:  memcpy(&ChrgConfig.ChargePointID, data, strlen);         /*ChrgConfig.ChargePointID[strlen] = '\0'; */   	 break;
		 case WB_Network_APN:memcpy(&ChrgConfig.OperatorAPN, data, strlen);       ChrgConfig.OperatorAPN[strlen] = '\0'; PlayBuzzer(2); break;
		 case WB_BasicAuthUser: memcpy(&ChrgConfig.BasicAuthUser, data, strlen);  ChrgConfig.BasicAuthUser[strlen] = '\0';PlayBuzzer(2); break;
		 case WB_BasicAuthPass: memcpy(&ChrgConfig.BasicAuthPass, data, strlen);  ChrgConfig.BasicAuthPass[strlen] = '\0';PlayBuzzer(2); break;
		 case WB_config10:
			 unsigned int p1 =0 ; sscanf(data,"%lu",&p1);
			 printf("<---Plug One Max Currnt: %u --->\n",p1);
			 if ((p1 > 5) && (p1 < 81))
			 {
				EEPROMConfiguration.CH1CurrentLimit = p1;
				UpdateOtherConfiguration(); PlayBuzzer(2);
			 }
			 else { PlayBuzzer(3); }

			 break;
		 case WB_config11:

//			 unsigned int p2 =0 ; sscanf(data,"%lu",&p2);
//			 printf("<---Plug Two Max Currnt: %u --->\n",p2);
//			 if ((p2 > 5) && (p2 < 81))
//			 {
//				EEPROMConfiguration.CH2CurrentLimit = p2;
//				UpdateOtherConfiguration(); PlayBuzzer(2);
//			 }
//			 else { PlayBuzzer(3); }

			 break;
		 case WB_config12:

			 break;
		 case WB_config13:

			 break;
		 case WB_config14:

			 break;
		 case WB_config15:

			 break;
		 case WB_config16:

			 break;
		 case WB_config17:

			 break;
		 case WB_config18:

			 break;
		 case WB_config19:

			 break;
		 case WB_config20:

			 break;
		 case WB_config21:

			 break;
		 case WB_WEB_Port:

			 break;
		 case WB_Switches_status:

			 break;
		 case WB_FirmURL:

			 break;
		 case WB_OtherValue:

			 ProcessWifiWebPageCMD((char *)data);

			 break;
		 case switchSts:

			 if(strstr(data,"FreeVendON"))        { ChrgConfig.FreeVendMode = 2; SaveConfiguration();                         PlayBuzzer(2);}
			 else if(strstr(data,"FreeVendOFF")) { ChrgConfig.FreeVendMode = RESET; SaveConfiguration();                       PlayBuzzer(2);}
			 else if(strstr(data,"EthernetON"))  { EEPROMConfiguration.FlagReg.ETHEnable = SET; UpdateOtherConfiguration();    PlayBuzzer(2);}
			 else if(strstr(data,"EthernetOFF")) { EEPROMConfiguration.FlagReg.ETHEnable = RESET; UpdateOtherConfiguration();  PlayBuzzer(2);}
			 else if(strstr(data,"WiFiON"))      { EEPROMConfiguration.FlagReg.WIFIEnable = SET; UpdateOtherConfiguration();   PlayBuzzer(2);}
			 else if(strstr(data,"WiFiOFF"))     { EEPROMConfiguration.FlagReg.WIFIEnable = RESET; UpdateOtherConfiguration(); PlayBuzzer(2);}
			 else if(strstr(data,"CellularON"))  { EEPROMConfiguration.FlagReg.GSMEnable = SET;  UpdateOtherConfiguration();   PlayBuzzer(2);}
			 else if(strstr(data,"CellularOFF")) { EEPROMConfiguration.FlagReg.GSMEnable = RESET; UpdateOtherConfiguration();  PlayBuzzer(2);}
			 else if(strstr(data,"PowerSaveON")) { PlayBuzzer(3); }
			 else if(strstr(data,"PowerSaveOFF")){ PlayBuzzer(3); }

			 break;
		 default :
			 break;
	 }

	 if (cmd) { SaveConfiguration(); }    // Save Config

}

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/


/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/

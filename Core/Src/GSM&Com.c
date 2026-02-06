/*
 * GSM&Com.c
 *
 *  Created on: Nov 25, 2024
 *      Author: ANKIT
 */


#include"main.h"
#include"Gsm.h"
#include"ExtFlash.h"
#include"SdCard.h"
#include"WebSocket.h"
#include"Dwin.h"


GSMinfostr GsmliveStatus = {0} ;
uint8_t LowCSQCount = 0;
uint32_t LowCSQUpdateTimer = 0;


/*******************************************/

uint8_t RebootTimerFlag = 0;
uint16_t GSMRebootTimer = 0;
uint8_t PdpSts = 0;
uint16_t GSMPacketDelayCounter = 0;


/*================ GSM DEBUG CONTROL ================*/
#define GSM_DEBUG_EN   1     // 1 = Enable logs, 0 = Disable logs

#if GSM_DEBUG_EN
    #define GSM_LOG(fmt, ...)   printf(fmt, ##__VA_ARGS__)
#else
    #define GSM_LOG(fmt, ...)   ((void)0)
#endif
/*==================================================*/



/*----------------------------------------------------------------------------------------------------------*/
uint8_t GSM_STATUS = READ_FIRM_VER , UartEnable = DISABLE , GsmDispMsg = 0;

/*---------------------------------------------------------------------------------------------------------*/
char  Gbuf[GbufSize]; uint16_t Gbufi = 0;
uint8_t GSMModulePacketCounter = 0;
uint8_t SelfConnectionClosedCount = 0;


uint8_t	GSMInternetTimerFlag = SET; uint8_t GSMInternetTimer = 0;
uint32_t POnTime = 0 , GTaskWait = 1000 , GTaskt = 0 , GsmReboot = 0 ,RebootTime = 120000;
uint8_t LowCSQ = MINI_CSQ, AverageCSQ = AVERAGE_CSQ;   // CSQ variable

/******************************************/



/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
//uint8_t pwrkeyStatus = 0,ResetKeyStatus = 0,GSMPinStatus = 0;
void GPWRKEY(GPIO_PinState inp)
{
	HAL_GPIO_WritePin(GPKEY_GPIO_Port, GPKEY_Pin, inp);
}
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
GPIO_PinState GSMSTS()
{
	uint8_t d = HAL_GPIO_ReadPin(GSM_STS_GPIO_Port, GSM_STS_Pin);
	return d;
}
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
void GSMHardReset(void)
{
	printf("<---- GSM Hard Reset ---->\n");

	HAL_GPIO_WritePin(GSMRST_GPIO_Port, GSMRST_Pin, GPIO_PIN_SET);
	HAL_Delay(500);
	HAL_GPIO_WritePin(GSMRST_GPIO_Port, GSMRST_Pin, GPIO_PIN_RESET);
	//UpdateLogInSDCard((char *)"<---- GSM Hard Reset ---->");
}
void GSMJumpStart(void)
{
	HAL_GPIO_WritePin(GSMRST_GPIO_Port, GSMRST_Pin, GPIO_PIN_SET);
	HAL_Delay(500);
	HAL_GPIO_WritePin(GSMRST_GPIO_Port, GSMRST_Pin, GPIO_PIN_RESET);
}
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
void ResetGSMModule(void)
{
	if(GsmSoftReboot())  { GSM_STATUS = GET_IMEI; }
	LowCSQCount = 0;
	GSMInternetTimerFlag = SET;
	GsmliveStatus.WsPort = RESET;
	GsmliveStatus.WsState &= ~Socket1;
	GsmliveStatus.TcpState = RESET;
	QiCloseTcpConn(0);   // Close connection index number 0
	QiCloseTcpConn(1);   // Close connection index number 0
}
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
uint8_t GsmSoftReboot(void)
{
	int d = 0; ClrBuffer();

	printf("<---- GSM Soft Reset ---->\n");
	//GsmliveStatus.CSQlvl = 0;
	GsmliveStatus.NetRegState = RESET;
	GsmliveStatus.PdpState = RESET;
	GsmliveStatus.SimState = RESET;
	GsmliveStatus.TcpState = RESET;
	GsmliveStatus.WsPort = RESET;
	GsmliveStatus.WsState = RESET;

	d = Send_CMD_Wait("AT+CFUN=1,1\r","OK",350);   //READY
	if(d >= RSPOK)
	{
		printf("<---- GSM Soft Reset %s ----->\r\n",Gbuf);

		UpdateLogInSDCard("GSM Soft Reset");

		return TRUE;
	}
	return FALSE;
}
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
uint8_t GSMCloseWebSocConnection(void)
{
//	if (!(GsmliveStatus.WsState & Socket1))
//	{
		//GsmliveStatus.CSQlvl = 0;
		GsmliveStatus.NetRegState = 0;
		GsmliveStatus.PdpState = RESET;
		GsmliveStatus.SimState = RESET;
		GsmliveStatus.TcpState = RESET;
		GsmliveStatus.WsPort = RESET;
		GsmliveStatus.WsState = RESET;
//
		QiCloseTcpConn(0);   // Close connection index number 0
		QiCloseTcpConn(1);   // Close connection index number 1
//
//		printf("\n<---- Reset Web-Socket Configuration ---->\r\n");
//	}
	return 1;
}

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
static void GSM_IRQHandler(UART_HandleTypeDef *huart)
{
	uint16_t uhMask = huart->Mask;
	uint16_t  uhdata;	/* Check that a Rx process is ongoing */
	if (huart->RxState == HAL_UART_STATE_BUSY_RX)
	{
		uhdata = (uint16_t) READ_REG(huart->Instance->RDR);
		Gbuf[Gbufi] = (uint8_t)(uhdata & (uint8_t)uhMask);
		Gbufi++; if(Gbufi >= GbufSize){ Gbufi = GbufSize-1; } Gbuf[Gbufi] = 0;
	}
	else
	{
	    __HAL_UART_SEND_REQ(huart, UART_RXDATA_FLUSH_REQUEST);/* Clear RXNE interrupt flag */
	}
}
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
void GSMRxISRSetup(void)
{
	if(!UartEnable)
	{
		if (HAL_UART_Receive_IT(&huart2,(uint8_t *)Gbuf,GbufSize) != HAL_OK){  Error_Handler();  }
		huart2.RxISR = GSM_IRQHandler; UartEnable = ENABLE;
	}
}

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
void DisableUART(void)
{
	if(UartEnable)
	{
	    CLEAR_BIT(huart2.Instance->CR1, (USART_CR1_RXNEIE | USART_CR1_PEIE));
	    CLEAR_BIT(huart2.Instance->CR3, USART_CR3_EIE);
	    huart2.RxState = HAL_UART_STATE_READY;    huart2.RxISR = NULL;
	    if (huart2.ReceptionType == HAL_UART_RECEPTION_TOIDLE){ CLEAR_BIT(huart2.Instance->CR1, USART_CR1_IDLEIE); }
	    huart2.ReceptionType = HAL_UART_RECEPTION_STANDARD;  UartEnable = DISABLE;
	}
}

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
int findstr(char *datastr , char *Chkstr)
{
	int i = 0 , j = 0 , k = 0; j = strlen(Chkstr); k = strlen(datastr);
	if(j >= 1){ for(i = 0; i < k; i++){ if(memcmp(&datastr[i],Chkstr,j) == 0){ return i; }}} return -1;
}

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
void ClrBuffer(void)
{
	Gbufi = 0;
	for(int i=0;i<GbufSize;i++)
	{
		Gbuf[i] = 0;
	}
}

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/

int Send_CMD_Wait(char *dCMD, char *rspchk ,uint32_t tout)
{

	uint32_t i = 0; int d = 0;	i = HAL_GetTick();
	GSMModulePacketCounter++;

	HAL_UART_Transmit(&huart2, (uint8_t *)dCMD,strlen(dCMD),150);
	while((HAL_GetTick() - i) < tout)
	{
		HAL_Delay(1); d = findstr(Gbuf,rspchk);     WatchDogRefresh();
		if(d >= 0) { HAL_Delay(10); GSMModulePacketCounter = 0;   return d; }
	}
	if(Gbufi == 0){ DisableUART(); GSMRxISRSetup(); ClrBuffer(); }
	return RSPERR;
}

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/

uint8_t Read_IMEI(void)
{
	int d = 0;
	GSMRxISRSetup();
//	ClrBuffer(); Send_CMD_Wait("ATI\r","OK",350);             /*Identification Information*/
//    printf("Module Id ------> %s\n\r",Gbuf);
//    ClrBuffer();if(Send_CMD_Wait("ATE1\r","OK",200) < RSPOK){ return FALSE; }

	ClrBuffer();d = Send_CMD_Wait("AT+CGSN\r","CGSN\r",350);
	if(d >= RSPOK)
	{
		sprintf(GsmliveStatus.IMEI,"%.15s",Gbuf+d+7); printf("<---IMEI: '%s'--->\r\n",GsmliveStatus.IMEI);
		//UpdateLogInSDCard((char *)GsmliveStatus.IMEI);

		Send_CMD_Wait("ATE0\r","OK",200);
		Send_CMD_Wait("AT+QHTTPCFG=\"contextid\",1\r","OK",150);
		Send_CMD_Wait("AT+QHTTPCFG=\"responseheader\",0\r","OK",150);

		return TRUE;
	}
	GsmliveStatus.TcpState = 0; return FALSE;
}

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
uint8_t GetSiminfo(void)
{
	ClrBuffer(); int d = Send_CMD_Wait("at+qccid\r","CCID:",350);
	if(d >= RSPOK)
	{
		sprintf(GsmliveStatus.SimCCID,"%.19s",Gbuf+d+6);
		ClrBuffer(); int d = Send_CMD_Wait("at+cimi\r","\n",350);
		if(d >= RSPOK)
		{
			sprintf(GsmliveStatus.IMSI,"%.15s",Gbuf+d+1);
            if(strstr(Gbuf,"ERROR"))    {
            	return 0;
            }
            else if(strlen(GsmliveStatus.IMSI) > 5) {
				printf("<----IMSI = '%s'--->\r\n",GsmliveStatus.IMSI);

				//UpdateLogInSDCard((char *)GsmliveStatus.IMSI);

				return 1;
			}
			return 0;
		}
	}
//	ClrBuffer(); int d = Send_CMD_Wait("at+cimi\r","CCID:",350);
	return 0;
}
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
uint8_t Check_SimStatus(void)
{
	ClrBuffer(); int d = Send_CMD_Wait("at+cpin?\r","READY",300);
	if(d >= RSPOK)
	{
		if(!GsmliveStatus.SimState) {
			if(!GetSiminfo()){ return FALSE; }
			printf("<----SIM OK---->\r\n");

			//UpdateLogInSDCard("SIM OK");
		}
		GsmliveStatus.SimState = TRUE; return TRUE;
	}
	else if(findstr(Gbuf,"ERROR") != -1)
	{
		printf("<---SIM ERROR--->\r\n");

		//UpdateLogInSDCard("SIM ERROR");

		GsmliveStatus.TcpState = 0; GsmliveStatus.SimState = FALSE;
		GsmliveStatus.WsState &= ~Socket1;
		GsmliveStatus.WsPort = 0;
		return FALSE;
	}
	return FALSE;
}
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/

void GetCSQ(void)
{
	char logdata[30] = "\0";
	ClrBuffer(); int d = Send_CMD_Wait("at+csq\r","CSQ:",400);     //CSQ: 31,0
	if(d >= RSPOK)
	{
		int qsig; sscanf(Gbuf+d+5,"%d",&qsig);
		if((qsig > 32) || (qsig < 0)){ qsig = 0;  }
		if(GsmliveStatus.CSQlvl != qsig) {
			GsmliveStatus.CSQlvl = qsig;
			printf("<---- CSQ = '%d'--->\r\n",GsmliveStatus.CSQlvl);
			sprintf(logdata,"CSQ = %d",GsmliveStatus.CSQlvl);

			UpdateLogInSDCard((char *)logdata);
		}
		if (GsmliveStatus.CSQlvl >=12) { /* Count = 0; */}
		else { GSMInternetTimerFlag = SET; }
	}
}
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/

uint8_t GET_COPS(void)
{
	int d = 0;
	ClrBuffer(); d = Send_CMD_Wait("at+cops?\r","+COPS:",300);
	if(d >= RSPOK)
	{
		if(strstr(Gbuf,"Jio")!= 0) {
			}
		else if(strstr(Gbuf,"airtel")!= 0) 	{
		}
	}
	return FALSE;
}

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
uint16_t GetServerResponce(uint8_t Connid , uint8_t * RecvData)
{
	uint8_t sslcon = 0;
	if(Connid == 0){
		if(GsmliveStatus.IsSSL & Socket1){
			sslcon = 1;
		}
	}
	else if(Connid == 1){
		if(GsmliveStatus.IsSSL & Socket2){
			sslcon = 1;
		}
	}
	char atqird[40] , rchk[15] ;
	if(sslcon){
		sprintf(atqird,"at+qsslrecv=%u,1480\r",Connid);
		sprintf(rchk,"QSSLRECV:");
	}
	else{
		sprintf(atqird,"at+qird=%u,1480\r",Connid);
		sprintf(rchk,"QIRD:");
	}

	ClrBuffer(); Send_CMD_Wait(atqird,rchk,350);
	char *rspqird = strstr(Gbuf,rchk);

	if(rspqird)
	{
		rspqird+=6; if(sslcon){ rspqird+=4; }
		int rlen = 0; sscanf(rspqird,"%d",&rlen);
		if(rlen > 0)
		{
			if (rlen > 1200) { HAL_Delay(200); }
			else {	HAL_Delay(100);  }
			rspqird = strstr(rspqird,"\n");
			if(rspqird)
			{
				rspqird++;
				memcpy(RecvData,rspqird,rlen);
				RecvData[rlen] = 0;
				return rlen;
			}
		}
	}
	return 0;
}

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/

//void CheckNetworkReg(void)
//{
//	int d = 0; static uint8_t Regfailedcnt = 0;
//
//	ClrBuffer(); d = Send_CMD_Wait("at+creg?\r","CREG",500);
//	if(d >= RSPOK)
//	{
//		if(strstr(Gbuf,"CREG: 0,1") || strstr(Gbuf,"CREG: 0,5")){ GsmliveStatus.NetRegState |= 1; }
//		else{ GsmliveStatus.NetRegState &= ~1;
//		printf("<--- Waiting for Network Registration --->\r\n");
//
//		UpdateLogInSDCard("Waiting for Network Registration");
//		Regfailedcnt++;
//
//		}
//	}
//	else{ GsmliveStatus.NetRegState &= ~1; Regfailedcnt = 0;}
//	ClrBuffer(); d = Send_CMD_Wait("at+cgreg?\r","CGREG",300);
//	if(d >= RSPOK)
//	{
//		if(strstr(Gbuf,"CGREG: 0,1") || strstr(Gbuf,"CGREG: 0,5")){ GsmliveStatus.NetRegState |= 2; }
//	}
//	else{ GsmliveStatus.NetRegState &= ~2; }
//
//	//# if failed counter exiled the limit then reset the Gsm
//	if(Regfailedcnt > 20){
//		Regfailedcnt = 0;
//		GSMJumpStart();
//	    printf("Network Registration failed GSM Reset\r\n");
//	}
//}



uint8_t Configure_APN(void)
{
    int d = 0;
    char ApnConfig[128];

    // Deactivate PDP just in case
    ClrBuffer();
    Send_CMD_Wait("AT+QIDEACT=1\r", "OK", 800);

    // SSL basic config (as you already do)
    Send_CMD_Wait("AT+QSSLCFG=\"sslversion\",1,4\r", "OK", 200); HAL_Delay(50);
    Send_CMD_Wait("AT+QSSLCFG=\"ciphersuite\",1,0xFFFF\r", "OK", 200); HAL_Delay(50);
    Send_CMD_Wait("AT+QSSLCFG=\"seclevel\",1,1\r", "OK", 200); HAL_Delay(50);
    Send_CMD_Wait("AT+QSSLCFG=\"ignorelocaltime\",1,1\r", "OK", 200); HAL_Delay(50);
    Send_CMD_Wait("AT+QSSLCFG=\"negotiatetime\",1,60\r", "OK", 200); HAL_Delay(50);

    // APN setup
    sprintf(ApnConfig,
            "AT+QICSGP=1,1,\"%s\",\"\",\"\",0\r",
            ChrgConfig.OperatorAPN);

    printf("<--- Configuring APN ---> %s\r\n", ApnConfig);

    ClrBuffer();
    d = Send_CMD_Wait(ApnConfig, "OK", 500);

    if (d >= RSPOK)
    {
        printf("<--- APN Configured Successfully --->\r\n");
        return 1;
    }

    printf("<--- APN Configuration Failed --->\r\n");
    return 0;
}


void CheckNetworkReg(void)
{
    int d = 0;
    static uint8_t Regfailedcnt = 0;
    static uint8_t ApnDone = 0;

    /* ---------------- APN CONFIG FIRST ---------------- */
    if (!ApnDone)
    {
        if (Configure_APN())
        {
            ApnDone = 1;
        }
        else
        {
            return; // Don't check registration if APN failed
        }
    }

    /* ---------------- CREG ---------------- */
    ClrBuffer();
    d = Send_CMD_Wait("AT+CREG?\r", "CREG", 500);

    if (d >= RSPOK)
    {
        if (strstr(Gbuf, "CREG: 0,1") || strstr(Gbuf, "CREG: 0,5"))
        {
            GsmliveStatus.NetRegState |= 1;
        }
        else
        {
            GsmliveStatus.NetRegState &= ~1;
            printf("<--- Waiting for Network Registration (CREG) --->\r\n");
            UpdateLogInSDCard("Waiting for Network Registration");
            Regfailedcnt++;
        }
    }
    else
    {
        GsmliveStatus.NetRegState &= ~1;
    }

    /* ---------------- CGREG ---------------- */
    ClrBuffer();
    d = Send_CMD_Wait("AT+CGREG?\r", "CGREG", 300);

    if (d >= RSPOK)
    {
        if (strstr(Gbuf, "CGREG: 0,1") || strstr(Gbuf, "CGREG: 0,5"))
        {
            GsmliveStatus.NetRegState |= 2;
        }
        else
        {
            GsmliveStatus.NetRegState &= ~2;
        }
    }

    /* ---------------- RESET GSM IF FAIL ---------------- */
    if (Regfailedcnt > 20)
    {
        Regfailedcnt = 0;
        ApnDone = 0;       // force APN re-config
        GSMJumpStart();
        printf("Network Registration failed → GSM Reset\r\n");
    }
}



/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
uint8_t Activate_pdp(void)
{
	char * ApnCofig = (char *) malloc(128);	int d = 0;
	if(PdpSts == 0) // APN configuring
	{
		ClrBuffer(); d = Send_CMD_Wait("at+qideact=1\r","\r\n",800);
		if(d >= RSPOK)
		{
			if(GsmliveStatus.PdpState){ printf("<---- PDP deactivated ---->\r\n"); }
//			GsmliveStatus.PdpState = FALSE;
//			GsmliveStatus.TcpState = 0;

			Send_CMD_Wait("AT+QSSLCFG=\"sslversion\",1,4\r","OK",200);        HAL_Delay(50);
			Send_CMD_Wait("AT+QSSLCFG=\"ciphersuite\",1,0xFFFF\r","OK",200);  HAL_Delay(50);
			Send_CMD_Wait("AT+QSSLCFG=\"seclevel\",1,1\r","OK",200);          HAL_Delay(50);
			Send_CMD_Wait("AT+QSSLCFG=\"ignorelocaltime\",1,1\r","OK",200);   HAL_Delay(50);
			Send_CMD_Wait("AT+QSSLCFG=\"negotiatetime\",1,60\r","OK",200);    HAL_Delay(50);

			sprintf(ApnCofig,"at+qicsgp=1,1,\"%s\",\"\",\"\",0\r",ChrgConfig.OperatorAPN);
			printf("Apn is --------->> %s\n\r",ApnCofig);
			ClrBuffer(); d = Send_CMD_Wait(ApnCofig,"OK",200);
			if(d >= RSPOK){ PdpSts++; }
		}
	}
	else
	{
		ClrBuffer(); d = Send_CMD_Wait("at+qiact?\r","QIACT: 1,1,1",300);  //QIACT: 1,1,1,"56.96.217.236"
//		char * pstr = strstr((char *)Gbuf,"QIACT:");
//		printf("<***%s***>\n",pstr);
		if(d == RSPERR)
		{
			GsmliveStatus.PdpState = FALSE; GsmliveStatus.TcpState = 0;
			ClrBuffer(); d = Send_CMD_Wait("at+qiact=1\r","OK",800); PdpSts++;
			if(PdpSts >= 15){ PdpSts = 0; }
		}
		else
		{
			if(!GsmliveStatus.PdpState)
			{ printf("<---- PDP Activated ---->\r\n");
			UpdateLogInSDCard("PDP Activated");
			}
			GsmliveStatus.PdpState = TRUE;  PdpSts = 100;
		}
	}
	free(ApnCofig);
	return GsmliveStatus.PdpState;
}

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
void QiOpenTcpConn(uint8_t Connid)
{
//	GetNewFirmwareFTP("ftp://dlpuser:rNrKYTX9g7z3RgJRmxWuGHbeu@ftp.dlptest.com/SHA80FV01_D.hex");
//	GetNewFirmwareFTP("ftp://firmware:4y14ESKsK@ftp-uat.blinkng.com:2021/SHA80FV01_A.hex");

	char *Wsurl; uint8_t sslcon = 0, d = 0;
	/*---------------------------------------------------------------------------------------------------------*/
	if(Connid == 0){
		Wsurl = ChrgConfig.PrimeWsUrl;
		if(GsmliveStatus.IsSSL & Socket1){
			sslcon = 1;
		}
	}
	else if(Connid == 1){
		Wsurl = ChrgConfig.SecWsUrl;
		if(GsmliveStatus.IsSSL & Socket2){
			sslcon = 1;
		}
	}
	Wsurl = strstr(Wsurl,"s://");
	if(Wsurl)
	{
		char Server[64] , TcpCmd[110]; unsigned int tport = 80;
		sprintf(Server,"%s",Wsurl+4);
		Wsurl = strstr(Server,":");
		if(Wsurl){
			Wsurl[0] = 0; if(!sscanf(Wsurl+1,"%u",&tport)){
				tport = 80; if(sslcon){ tport = 443; }
			}
		}
		else{
			Wsurl = strstr(Server,"/"); if(Wsurl){ Wsurl[0] = 0;}
			if(sslcon){ tport = 443; }
		}
		if(sslcon){
			sprintf(TcpCmd,"AT+QSSLOPEN=1,0,%u,\"%s\",%d,0\r",Connid,Server,tport);
		}
		else{
			sprintf(TcpCmd,"at+qiopen=1,%u,\"tcp\",\"%s\",%u\r",Connid,Server,tport);
		}
		ClrBuffer(); d = Send_CMD_Wait(TcpCmd,"OK",500);
		printf("\n<---- %s ---->",TcpCmd);
		if(d >= RSPOK){ printf("\n<---- GSM: TCP Connection Command Sent ---->\n"); }
		else { printf("\n<---- GSM: TCP Connection Command Sent Error ---->\n"); }

		UpdateLogInSDCard((char *)TcpCmd);
	}
}

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
void updateTcpState(uint8_t Connid)
{
	if(GsmliveStatus.TcpState & (1 << Connid)){
		printf("<---- %s Server Connection Closed ---->\r\n", (Connid == 0)?"Primary":"Secondary");
		SelfConnectionClosedCount++;
	}
	GsmliveStatus.TcpState &= ~(1 << Connid);
	GsmliveStatus.WsState &= ~(1 << Connid);
	GsmliveStatus.WsPort = 0;
}

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
void QiCloseTcpConn(uint8_t Connid)
{
	uint8_t sslcon = 0;
	if(Connid == 0){
		if(GsmliveStatus.IsSSL & Socket1){
			sslcon = 1;
		}
	}
	else if(Connid == 1){
		if(GsmliveStatus.IsSSL & Socket2){
			sslcon = 1;
		}
	}
	char atqiclose[20];
	if(sslcon){
		sprintf(atqiclose,"at+qsslclose=%u\r",Connid);
	}
	else{
		sprintf(atqiclose,"at+qiclose=%u\r",Connid);
	}
	ClrBuffer();
	if (Send_CMD_Wait(atqiclose,"OK",300)) { HAL_Delay(50); } //3000
	//else {printf("<--- TCP Connection Not Closed --->\r\n"); HAL_Delay(50); }
	updateTcpState(Connid);
}

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
void GetQistate(uint8_t Connid)                       // Need to update firmware if both url are wss // Secondary url is working while both url are ws
{
	char stscmd[64];
	if (GsmliveStatus.IsSSL & Socket1)
	{
		sprintf(stscmd,"at+qsslstate=%u\r",Connid);
		ClrBuffer(); int d = Send_CMD_Wait(stscmd,"\nOK",450);
		if(d >= RSPOK)    //+QSSLSTATE: 0,"SSLClient","18.209.253.10",443,27545,2,1,0,0,"uart1",0
		{
			if(strstr(Gbuf,"QSSLSTATE: 0,\"SSLClient"))   /*SSL Connection State Check for Primary server*/
			{
				if(strstr(Gbuf,",2,1")){
					GsmliveStatus.TcpState |= Socket1;
					if (GSMInternetTimerFlag) { GSMInternetTimerFlag = RESET; GSMInternetTimer = 0; }

				}
				else if(strstr(Gbuf,",4,1")){
					QiCloseTcpConn(0);

					GSMInternetTimerFlag = SET;
					GSMInternetTimer = 0;

					printf("<---- GSM: TCP Connection Disconnected ---->\n");
				}
			}
			else if(strstr(Gbuf,"QSSLSTATE: 1,\"SSLClient"))   /*SSL Connection State Check for Secondary server*/
			{
				if(strstr(Gbuf,",2,1")){ GsmliveStatus.TcpState |= Socket2; }
				else if(strstr(Gbuf,",4,1")){ QiCloseTcpConn(1); }
			}
			else {
				QiOpenTcpConn(Connid);
			}
		}
	}
	else
	{
		sprintf(stscmd,"at+qistate=1,%u\r",Connid);
		ClrBuffer(); int d = Send_CMD_Wait(stscmd,"\nOK",450);

		if(d >= RSPOK)
		{
			if(strstr(Gbuf,"QISTATE: 0,\"TCP"))
			{
				if(strstr(Gbuf,",2,1")){ GsmliveStatus.TcpState |= Socket1; }
				else if(strstr(Gbuf,",4,1")){ QiCloseTcpConn(0); }
			}
			else if(strstr(Gbuf,"QISTATE: 1,\"TCP"))
			{
				if(strstr(Gbuf,",2,1")){ GsmliveStatus.TcpState |= Socket2; }
				else if(strstr(Gbuf,",4,1")){ QiCloseTcpConn(1); }
			}
			else{
				QiOpenTcpConn(Connid);
			}
		}
	}
}

/*---------------------------------------------------------------------------------------------------------------------------------------*/
void GSM_ReadFirmwareVersion(void)
{
    int d = 0;

    GSM_LOG("\r\n================ FW VERSION READ =================\r\n");

    /*------------------ ATI ------------------*/
    ClrBuffer();
    GSM_LOG(">> CMD : ATI\r\n");

    d = Send_CMD_Wait("ATI\r", "OK", 300);

    GSM_LOG("<< RSP (d=%d):\r\n%s\r\n", d, Gbuf);

    if (d < RSPOK)
    {
        GSM_LOG("!! ATI CMD FAILED !!\r\n");
    }

    /*---------------- AT+QGMR ----------------*/
    ClrBuffer();
    GSM_LOG(">> CMD : AT+QGMR\r\n");

    d = Send_CMD_Wait("AT+QGMR\r", "OK", 300);

    GSM_LOG("<< RSP (d=%d):\r\n%s\r\n", d, Gbuf);

    if (d < RSPOK)
    {
        GSM_LOG("!! QGMR CMD FAILED !!\r\n");
    }

    GSM_LOG("==================================================\r\n");
}



uint8_t GSM_Ping_Google(void)
{
    int d = 0;
    uint32_t timeout = 0;

    printf("\r\n<===== GSM GOOGLE PING START =====>\r\n");

    /* ---------------- MODEM BASIC CHECK ---------------- */
    ClrBuffer();
    d = Send_CMD_Wait("AT\r", "OK", 500);
    if (d < RSPOK) return 0;

    Send_CMD_Wait("ATE0\r", "OK", 300);

    /* ---------------- SIM CHECK ---------------- */
    ClrBuffer();
    d = Send_CMD_Wait("AT+CPIN?\r", "READY", 1000);
    if (d < RSPOK)
    {
        printf("SIM NOT READY\r\n");
        return 0;
    }

    /* ---------------- NETWORK REGISTRATION ---------------- */
    printf("Waiting for Network Registration...\r\n");

    while (timeout < 30)   // ~30 sec
    {
        ClrBuffer();
        Send_CMD_Wait("AT+CREG?\r", "CREG", 500);
        if (strstr(Gbuf, "0,1") || strstr(Gbuf, "0,5"))
        {
            ClrBuffer();
            Send_CMD_Wait("AT+CGREG?\r", "CGREG", 500);
            if (strstr(Gbuf, "0,1") || strstr(Gbuf, "0,5"))
            {
                printf("Network Registered\r\n");
                break;
            }
        }

        HAL_Delay(1000);
        timeout++;
    }

    if (timeout >= 30)
    {
        printf("Network Registration Failed\r\n");
        return 0;
    }

    /* ---------------- GPRS ATTACH ---------------- */
    ClrBuffer();
    Send_CMD_Wait("AT+CGATT?\r", "CGATT", 500);
    if (!strstr(Gbuf, "1"))
    {
        ClrBuffer();
        d = Send_CMD_Wait("AT+CGATT=1\r", "OK", 2000);
        if (d < RSPOK)
        {
            printf("GPRS Attach Failed\r\n");
            return 0;
        }
    }

    /* ---------------- APN CONFIG ---------------- */
    ClrBuffer();
    d = Send_CMD_Wait(
        "AT+QICSGP=1,1,\"ATTSCAPN1\",\"\",\"\",0\r",
        "OK",
        1000
    );

    if (d < RSPOK)
    {
        printf("APN Config Failed\r\n");
        return 0;
    }

    /* ---------------- PDP ACTIVATE ---------------- */
    ClrBuffer();
    d = Send_CMD_Wait("AT+QIACT=1\r", "OK", 5000);
    if (d < RSPOK)
    {
        printf("PDP Activation Failed\r\n");
        return 0;
    }

    ClrBuffer();
    Send_CMD_Wait("AT+QIACT?\r", "QIACT", 1000);

    if (!strstr(Gbuf, ",1,1"))
    {
        printf("PDP Not Active\r\n");
        return 0;
    }

    /* ---------------- GOOGLE PING ---------------- */
    printf("Pinging Google...\r\n");

    ClrBuffer();
    d = Send_CMD_Wait(
        "AT+QPING=1,\"8.8.8.8\",3,32,1000\r",
        "QPING",
        8000
    );

    if (d >= RSPOK && strstr(Gbuf, "+QPING: 1"))
    {
        printf("<===== GOOGLE PING SUCCESS =====>\r\n");
        return 1;
    }

    printf("<===== GOOGLE PING FAILED =====>\r\n");
    return 0;
}


/*****************************************************************************************************************************************/
/*****************************************************************************************************************************************/
/*                                               GSM & Application                                                                       */
/*****************************************************************************************************************************************/
/*****************************************************************************************************************************************/
void GSM_Task(void)
{
	if(GSMSTS())
	{
		GPWRKEY(ENABLE);
		if((HAL_GetTick() - GTaskt) >= GTaskWait)
		{
			/*---------------------------------------------------------------------------------------------------------*/
/*
			GSM_Ping_Google();*/

			if(GSM_STATUS == READ_FIRM_VER){
				GSM_ReadFirmwareVersion();
				GSM_STATUS = GET_IMEI;
			}
			if(GSM_STATUS == GET_IMEI) // Getting IMEI Number
			{
				if(Read_IMEI()){ GSM_STATUS = CHECK_SIM; GTaskWait = 100; }
				else{ GTaskWait = 1000; RebootTime = 60000; GSM_STATUS = GET_IMEI; }
			}
			else if(GSM_STATUS == CHECK_SIM)
			{
				if(Check_SimStatus()){ GSM_STATUS = GET_CSQ; GTaskWait = 10; RebootTime = 1800000; }
				else{ GTaskWait = 1000; RebootTime = 30000; GSM_STATUS = CHECK_SIM; }
			}
			else if(GSM_STATUS == GET_CSQ)
			{
			    GetCSQ();  GTaskWait = 10; //RebootTime = 1800000;
				if(GsmliveStatus.CSQlvl >= 5) { GSM_STATUS = CHECK_NETWORK; }
				else{ GSM_STATUS = CHECK_SIM; }
			}
			else if(GSM_STATUS == CHECK_NETWORK)
		    {
				CheckNetworkReg(); GTaskWait = 100;
			    if(GsmliveStatus.NetRegState == 3){ GSM_STATUS = CHECK_SMS; RebootTimerFlag = RESET; }
			    else{ GSM_STATUS = CHECK_SIM;  if (RebootTimerFlag == 0) { RebootTimerFlag = SET; } }
				if (GSMRebootTimer >= ChrgConfig.GsmResetTimeOut) { RebootTime = 5; GSMRebootTimer = 0;RebootTimerFlag = RESET; } // Do not update
			}
			else if(GSM_STATUS == CHECK_SMS)
			{  //				CheckSmsInbox();

				GTaskWait = 2; GSM_STATUS = PdpActivation;
			}
			else if(GSM_STATUS == PdpActivation)
			{
				if(Activate_pdp()){ GTaskWait = 10; GSM_STATUS = PrimServerConn; }

				else{ GTaskWait = 50; GSM_STATUS = CHECK_SIM; }
			}
			else if(GSM_STATUS == PrimServerConn)
			{
				GetQistate(0);
				if(GsmliveStatus.TcpState & Socket1)
				{
					GTaskWait = 10; GsmReboot = HAL_GetTick();
					if(GsmliveStatus.WsState & Socket1){ WebSocketResponce(0);	}
					else{ WebSocketConnect(0); } // WebSocket Connection Request
				}
				else{ GTaskWait = 500; }
				GSM_STATUS = SecServerConn;
			}
			else if(GSM_STATUS == SecServerConn)
			{
				GTaskWait = 5; GSM_STATUS = CHECK_SIM;
				if(SecWebSock.wshost[0])
		{
		   GetQistate(1);
		if(GsmliveStatus.TcpState & Socket2)
			{
				GTaskWait = 10; GsmReboot = HAL_GetTick();
			if(GsmliveStatus.WsState & Socket2){ WebSocketResponce(1);	}
				else {   WebSocketConnect(1); } // WebSocket Connection Request
						 }
					else {  GTaskWait = 500; }
				}
			}
		/********************************************************************************************************/
			GTaskt = HAL_GetTick();
		}
		if((HAL_GetTick() - GsmReboot) >= RebootTime)
				{
					GsmReboot = HAL_GetTick(); RebootTime = 60000;
					if (GsmliveStatus.NetRegState != 3)
					{
						printf("<---- GSM Reboot ---->\n");
						if(GsmSoftReboot())   //
						{
							RebootTime = 120000;
							GTaskt = HAL_GetTick();
							GSM_STATUS = GET_IMEI;
                 		}
					}
					else if (GSMCloseWebSocConnection())   //  if(GsmSoftReboot())   //
					{
						RebootTime = 120000;
						GTaskt = HAL_GetTick();
						GSM_STATUS = GET_IMEI;
						printf("<--- Close WebSocket Connection command inside GsmReboot ---->\n");

			}
		}
		/*<------------------------------------------------------------------------------------------------------>*/
	}
	else
		{
			if(POnTime == 0){ POnTime = HAL_GetTick(); }
			else if((HAL_GetTick() - POnTime) <= 500){ GPWRKEY(DISABLE); }//DisableUART();
			else if((HAL_GetTick() - POnTime) <= 60000){ GPWRKEY(ENABLE); }
			else { POnTime = HAL_GetTick(); }
			GTaskt = HAL_GetTick();
		}
	/*<------------------------------------------------------------------------------------------------------------->*/
	if(GSMInternetTimer >= GSM_NetWaitTimeOut)
	{
		/*---------------------------------------------------------------------------------------------------------*/
		GSMInternetTimer = 0;
		RebootTime = 5;
		/*---------------------------------------------------------------------------------------------------------*/
	}
	/*<------------------------------------------------------------------------------------------------------------>*/
	NetStatus();        /*Net Status Check and update flags*/
	WatchDogRefresh();
	/*<------------------------------------------------------------------------------------------------------------->*/
}


/*<---------------------------------------------------------------------------------------------------------->*/
/*<---------------------------------------------------------------------------------------------------------->*/
void NetStatus(void)
{
	if (GsmliveStatus.CSQlvl <= MINI_CSQ)
	{
		if ((HAL_GetTick() - LowCSQUpdateTimer) >= 1000)
		{
			LowCSQCount++;
			LowCSQUpdateTimer = HAL_GetTick();
		}
		else if (LowCSQCount >= 30)
		{
			LowCSQCount = 0;
			GSMInternetTimerFlag = SET;
			GsmliveStatus.WsPort = RESET;
			GsmliveStatus.WsState &= ~Socket1;
			GsmliveStatus.TcpState = RESET;
			QiCloseTcpConn(0);   // Close connection index number 0
			QiCloseTcpConn(1);   // Close connection index number 0
		}
	}
	else if (GsmliveStatus.CSQlvl > AVERAGE_CSQ)
	{
		LowCSQCount = 0;
		if (GsmliveStatus.WsState & Socket1) {
			if (GSMInternetTimerFlag == SET) { GSMInternetTimer = 0; GSMInternetTimerFlag = RESET; }
		}
	}
	else if (GsmliveStatus.CSQlvl > MINI_CSQ) { LowCSQCount = 0; }
	if (SelfConnectionClosedCount >= 20)   /*GSM hard reset if not getting acknowledge after 3 times retry*/   // 5->20
	{
		SelfConnectionClosedCount = 0;
		GSMCloseWebSocConnection(); //GSMHardReset();

		printf("<---- SelfConnectionClosedCount = %u ---->\n",SelfConnectionClosedCount);
		printf("<---- Close Web-Socket Connection it Self ---->\n");
	}
	if ((RebootTimerFlag == RESET) && (GSMRebootTimer != 0)) { GSMRebootTimer = 0; }
}

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
uint8_t QiSendToServer(uint8_t Connid,uint8_t *bytbuffr,int16_t bSize)
{
	int16_t StackSize = 0 , sindx = 0;	uint8_t sslcon = 0;
	if(Connid == 0){
		if(GsmliveStatus.IsSSL & Socket1){
			sslcon = 1;
		}
	}
	else if(Connid == 1){
		if(GsmliveStatus.IsSSL & Socket2){
			sslcon = 1;
		}
	}
	while(bSize > 0)
	{
		if(bSize > 1400){ StackSize = 1400; bSize -= 1400; }else{ StackSize = bSize; bSize = 0; }
		char qsend[25];
		if(sslcon){
			sprintf(qsend,"at+qsslsend=%u,%d\r",Connid,StackSize);
		}
		else{
			sprintf(qsend,"at+qisend=%u,%d\r",Connid,StackSize);
		}
		ClrBuffer();  WatchDogRefresh();
		if(Send_CMD_Wait(qsend,"\n>",1000))  /*Sending Data to Server*/
		{
			ClrBuffer(); //printf("sindx = %d,%d\r\n",sindx,StackSize);
//			uint16_t lent = sizeof(bytbuffr);
//			printf("The Size of packet which is generated -------->> %d\n\n", lent);
//			lent = 0;
			HAL_UART_Transmit(&huart2,&bytbuffr[sindx],StackSize,350);
			sindx += StackSize;
			uint8_t uc = 0;
			GSMPacketDelayCounter = 1;            /*For getting acknowledge delay in ms*/

			for(uc = 0; uc < 200; uc++)     //50->102
			{
				HAL_Delay(20);
				if(strstr(Gbuf,"SEND OK")){
					if(sslcon) {  HAL_Delay(50); uc = 250; }
					else { for(uc = 0; uc < 60; uc++){ HAL_Delay(50); if(QiSendAck(Connid)){ uc = 250; } } }
				}
			}
			if(uc < 200) { /*Not Getting TCP Acknowledge*/
				printf("<*** TCP Acknowledge Error. Closing Connection = '%u'Ms ***>\n",GSMPacketDelayCounter);

				UpdateLogInSDCard("TCP Acknowledge Error, Closing Connection");

				if(Connid == 0){ GsmliveStatus.WsState |= ~Socket1; GsmliveStatus.TcpState |= ~Socket1;  }
				else if(Connid == 1){ GsmliveStatus.WsState |= ~Socket2; GsmliveStatus.TcpState |= ~Socket2; }
				ResetGSMModule();   // Reset GSM module and clear flag
				QiCloseTcpConn(Connid);
				GSMHardReset();   // For testing
				return FALSE;
			}
			//else {printf("<*** TCP Acknowledge Time in Ms = '%u' ***>\n",GSMPacketDelayCounter);}
		}
		else {
			/*Failed to Send*/
			HAL_UART_Transmit(&huart2,&bytbuffr[sindx],StackSize,250);
			printf("TCP Send Error. Closing Connection\r\n");
			QiCloseTcpConn(Connid); return FALSE;
		}
	}
	return TRUE;
}


/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
uint8_t QiSendAck(uint8_t Connid)
{
	char qsend[25]; sprintf(qsend,"at+qisend=%u,0\r",Connid);
	ClrBuffer(); int d = Send_CMD_Wait(qsend,"QISEND:",250);
	if(d >= RSPOK)
	{
		unsigned int sent, acked,nAcked;   /*+QISACK: 1908, 1908, 0*/
		d+=8; if(sscanf(&Gbuf[d],"%u,%u,%u",&sent,&acked,&nAcked) == 3){
			if((sent == acked)&&(nAcked == 0)){
				//printf("acked = %u,%u\r\n",acked,sent);
				return TRUE;
			}
		}
	}
	return FALSE;
}

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
uint8_t SaveZemFile(uint16_t memTyp)
{
	char fcmd[256] = {0}; //uint16_t fileindex = 0;
	printf("<-- Saving Firmware in Flash -->\r\n");
	sprintf(fcmd,"at+qfopen=\"");
	if(memTyp == 3000){ // RAM
		sprintf(fcmd+strlen(fcmd),"RAM");
	}
	else{ // UFS
		sprintf(fcmd+strlen(fcmd),"UFS");
	}
	sprintf(fcmd+strlen(fcmd),":fotabin.o\"\r");
	ClrBuffer();
	int d = Send_CMD_Wait(fcmd,"OPEN:",500);// HAL_Delay(300);
	if(d >= RSPOK) // -- Parsing Hex File
	{
		uint8_t filepars = 1;
		while(filepars)
		{
			ClrBuffer();   WatchDogRefresh();
			sprintf(fcmd,"at+qfread=%u,526\r",memTyp);
			d = Send_CMD_Wait(fcmd,"OK",800);
			char * filp = strstr(Gbuf,"CONNECT");
			if(filp)
			{
				unsigned int rsize = 0;
				filp+=8; sscanf(filp,"%u",&rsize); filp = strstr(filp,"\r\n");
				if(filp)
				{
					filp+=2; memset(&filp[rsize],0,6);// printf(">file>{%s}\r\n",filp);
					uint8_t pv = ParseZemFile(filp);
					if(pv == 0){
						filepars = 0;
					}
					else if(pv == 2){
						printf("\r\n<-- Firmware Saved OK -->\r\n");
						return 1;
					}
				}
				else{ filepars = 0;	}
			}
			else{ filepars = 0;	}
		}
	}
	printf("<-- Invalid Firmware File -->\r\n");
	return 0;
}

#include"stdbool.h"

typedef struct {
    uint32_t expectedSize;
    uint32_t totalBytes;
    uint32_t lastChunkId;
    uint8_t lastPercentage;
    char lineBuf[512]; // Increased to handle longer lines if needed
    uint16_t lineIdx;
    uint32_t parsedLines;
    _Bool downloadStarted;
    _Bool parseError;


    uint32_t total_size;
    uint32_t bytes_received;

} GsmHexDownloadContext;

extern uint32_t NWritAdrs;
extern uint8_t Wpage[256];
extern uint8_t ChkBuff[256];
// Global variables
static GsmHexDownloadContext gsmHexCtx;
static bool GsmOTAdebug = true; // Debug flag, similar to WifiOTAdebug
static uint32_t extended_addr = 0;
static uint32_t total_size = 0;
static uint32_t min_addr = 0xFFFFFFFF;
static uint32_t max_addr = 0;


uint8_t GsmHexDownloadProcessChunk(GsmHexDownloadContext *ctx, const char *data, uint32_t len, uint32_t chunk_id);
static void GsmHexDownloadInit(GsmHexDownloadContext *ctx, uint32_t file_size);
uint8_t ParseHexLine(char *line);
void GsmHexDownloadFinish(GsmHexDownloadContext *ctx);


#define RSPOK    1
#define RSPERR   -1
#define RSPTIMEOUT -2




// Improved Send_CMD_Wait function
int Send_Cmd_Wait(char *dCMD, char *rspchk, uint32_t tout)
{
    uint32_t start_tick = 0;
    int search_result = 0;
    uint32_t cmd_len = 0;
    HAL_StatusTypeDef uart_status = HAL_OK;

    // Input validation
    if(!dCMD || !rspchk) {
        printf("Send_CMD_Wait: Invalid parameters\r\n");
        return RSPERR;
    }

    cmd_len = strlen(dCMD);
    if(cmd_len == 0) {
        printf("Send_CMD_Wait: Empty command\r\n");
        return RSPERR;
    }

    start_tick = HAL_GetTick();
    GSMModulePacketCounter++;

    // Clear buffer before sending command
    ClrBuffer();

    // Send command with error checking
    uart_status = HAL_UART_Transmit(&huart2, (uint8_t *)dCMD, cmd_len, 1000);
    if(uart_status != HAL_OK) {
        printf("Send_CMD_Wait: UART transmit failed (status: %d)\r\n", uart_status);
        GSMModulePacketCounter = 0;
        return RSPERR;
    }

//    printf("TX: %s", dCMD);  // Debug: show transmitted command

    // Wait for response with improved timeout handling
    while((HAL_GetTick() - start_tick) < tout)
    {
        // Check for tick counter overflow (happens every ~49 days)
        if(HAL_GetTick() < start_tick) {
            start_tick = HAL_GetTick();  // Reset timing on overflow
        }

        WatchDogRefresh();  // Keep watchdog happy

        // Search for expected response
        search_result = findstr(Gbuf, rspchk);
        if(search_result >= 0) {
            HAL_Delay(10);  // Small delay to ensure complete response
            GSMModulePacketCounter = 0;
//            printf("RX: %s\r\n", Gbuf);  // Debug: show received response
            return search_result;
        }

        // Check for common error responses first
        if(findstr(Gbuf, "+CME ERROR:") >= 0) {
            printf("Send_CMD_Wait: CME Error detected\r\n");
            printf("RX: %s\r\n", Gbuf);
            GSMModulePacketCounter = 0;
            return RSPERR;
        }

        if(findstr(Gbuf, "+CMS ERROR:") >= 0) {
            printf("Send_CMD_Wait: CMS Error detected\r\n");
            printf("RX: %s\r\n", Gbuf);
            GSMModulePacketCounter = 0;
            return RSPERR;
        }

        if(findstr(Gbuf, "ERROR") >= 0) {
            printf("Send_CMD_Wait: Command returned ERROR\r\n");
            printf("RX: %s\r\n", Gbuf);
            GSMModulePacketCounter = 0;
            return RSPERR;
        }

        HAL_Delay(1);  // Small delay to prevent busy waiting
    }

    // Timeout occurred
    //printf("Send_CMD_Wait: Timeout waiting for '%s' (waited %lu ms)\r\n", rspchk, tout);
    //printf("RX Buffer: %s\r\n", Gbuf);

    // Reset UART if no data received (buffer empty)
    if(Gbufi == 0) {
        DisableUART();
        GSMRxISRSetup();
        ClrBuffer();
        printf("Send_CMD_Wait: UART reset due to no response\r\n");
    }

    GSMModulePacketCounter = 0;
    return RSPTIMEOUT;
}

// Enhanced version with retry capability
int Send_CMD_Wait_Retry(char *dCMD, char *rspchk, uint32_t tout, uint8_t max_retries)
{
    int result = RSPERR;
    uint8_t retry_count = 0;

    while(retry_count <= max_retries) {
        if(retry_count > 0) {
            printf("Send_CMD_Wait_Retry: Attempt %d/%d\r\n", retry_count + 1, max_retries + 1);
            HAL_Delay(500);  // Wait before retry
        }

        result = Send_CMD_Wait(dCMD, rspchk, tout);

        if(result >= RSPOK) {
            if(retry_count > 0) {
                printf("Send_CMD_Wait_Retry: Success on retry %d\r\n", retry_count);
            }
            return result;
        }

        retry_count++;

        // For certain errors, don't retry
        if(result == RSPERR && findstr(Gbuf, "+CME ERROR: 3") >= 0) {  // Operation not allowed
            printf("Send_CMD_Wait_Retry: Non-retryable error, aborting\r\n");
            break;
        }
    }

    printf("Send_CMD_Wait_Retry: Failed after %d attempts\r\n", retry_count);
    return result;
}

// Specialized function for HTTP data reading with longer timeout
int Send_CMD_Wait_HTTP_Data(char *dCMD, char *rspchk, uint32_t tout)
{
    uint32_t start_tick = 0;
    int search_result = 0;
    uint32_t last_data_tick = 0;
    uint32_t data_timeout = 5000;  // 5 second timeout if no new data
    uint32_t prev_buffer_len = 0;

    start_tick = HAL_GetTick();
    last_data_tick = start_tick;
    GSMModulePacketCounter++;

    // Clear buffer and send command
    ClrBuffer();
    HAL_UART_Transmit(&huart2, (uint8_t *)dCMD, strlen(dCMD), 1000);
    printf("TX: %s", dCMD);

    prev_buffer_len = strlen(Gbuf);

    while((HAL_GetTick() - start_tick) < tout)
    {
        WatchDogRefresh();

        // Check if new data arrived
        uint32_t current_buffer_len = strlen(Gbuf);
        if(current_buffer_len > prev_buffer_len) {
            last_data_tick = HAL_GetTick();
            prev_buffer_len = current_buffer_len;
        }

        // Check for response
        search_result = findstr(Gbuf, rspchk);
        if(search_result >= 0) {
            HAL_Delay(10);
            GSMModulePacketCounter = 0;
            return search_result;
        }

        // Check for data timeout (no new data for specified time)
        if((HAL_GetTick() - last_data_tick) > data_timeout && prev_buffer_len > 0) {
            printf("Send_CMD_Wait_HTTP_Data: Data reception timeout\r\n");
            break;
        }

        // Check for errors
        if(findstr(Gbuf, "ERROR") >= 0 || findstr(Gbuf, "+CME ERROR:") >= 0) {
            printf("Send_CMD_Wait_HTTP_Data: Error detected\r\n");
            printf("RX: %s\r\n", Gbuf);
            GSMModulePacketCounter = 0;
            return RSPERR;
        }

        HAL_Delay(10);  // Slightly longer delay for HTTP data
    }

    printf("Send_CMD_Wait_HTTP_Data: Timeout\r\n");
    printf("RX Buffer: %s\r\n", Gbuf);

    if(Gbufi == 0) {
        DisableUART();
        GSMRxISRSetup();
        ClrBuffer();
    }

    GSMModulePacketCounter = 0;
    return RSPTIMEOUT;
}
// Helper function to check network status before download
uint8_t CheckNetworkStatus(void) {
    int d = 0;

    printf("Checking network status...\r\n");

    // Check network registration
    ClrBuffer();
    d = Send_Cmd_Wait("AT+CREG?\r", "OK", 3000);
    printf("Network registration: %s\r\n", Gbuf);
    if(strstr(Gbuf, "+CREG: 0,1") == NULL && strstr(Gbuf, "+CREG: 0,5") == NULL) {
        printf("Not registered to network\r\n");
        return 0;
    }

    // Check PDP context status
    ClrBuffer();
    d = Send_Cmd_Wait("AT+QIACT?\r", "OK", 3000);
    printf("PDP context status: %s\r\n", Gbuf);
    if(strstr(Gbuf, "+QIACT: 1,1,") == NULL) {
        printf("PDP context not active\r\n");
        return 0;
    }

    // Check signal strength
    ClrBuffer();
    d = Send_Cmd_Wait("AT+CSQ\r", "OK", 3000);
    printf("Signal strength: %s\r\n", Gbuf);

    printf("Network status OK\r\n");
    return 1;
}

uint16_t FirmwareDownloadTimer = 0;
uint8_t GetNewFirmware(char *downloadurl)  // HTTPS
{
    int d = 0;
    char urlcmd[100], curl[256];
    uint32_t totalsize = 0;
    uint32_t bytesread = 0;
    uint32_t chunksize = 1024 * 9; // 9KB chunks
    uint8_t retries = 0;
    const uint8_t max_retries = 3;
    GsmHexDownloadContext gsmHexCtx; // Local context for GSM HEX download

    // Validate URL length
    if (strlen(downloadurl) > 250) {
        printf("Error: URL too long (%d chars)\r\n", (int)strlen(downloadurl));
        return 0;
    }

    sprintf(curl, "%.250s", downloadurl);
    printf("Downloading from: %s\r\n", curl);

    /**********************************************************************************************************/
    /* Network Setup - Ensure PDP context is active */
    CheckNetworkStatus();

    // Check if PDP context is already activated
    ClrBuffer();
    d = Send_Cmd_Wait("AT+QIACT?\r", "OK", 5000);
    printf("PDP context status: %s\r\n", Gbuf);
    FirmwareDownloadTimer = 1;
    // If no active context found, activate context 1
    if (strstr(Gbuf, "+QIACT: 1,1,") == NULL) {
        printf("Activating PDP context 1...\r\n");
        ClrBuffer();
        d = Send_Cmd_Wait("AT+QIACT=1\r", "OK", 30000);
        if (d < RSPOK) {
            printf("PDP activation failed: %s\r\n", Gbuf);
            return 0;
        }
    }

    /**********************************************************************************************************/
    /* SSL Configuration for HTTPS (based on Quectel documentation) */
    ClrBuffer();
    d = Send_Cmd_Wait("AT+QSSLCFG=\"sslversion\",1,4\r", "OK", 1000); // TLS 1.2
    printf("SSL version config: %s\r\n", Gbuf);

    ClrBuffer();
    d = Send_Cmd_Wait("AT+QSSLCFG=\"ciphersuite\",1,0xFFFF\r", "OK", 1000);
    printf("SSL cipher config: %s\r\n", Gbuf);

    ClrBuffer();
    d = Send_Cmd_Wait("AT+QSSLCFG=\"seclevel\",1,0\r", "OK", 1000); // No certificate verification
    printf("SSL security level: %s\r\n", Gbuf);

    /**********************************************************************************************************/
    /* HTTP Configuration */
    ClrBuffer();
    d = Send_Cmd_Wait("AT+QHTTPCFG=\"contextid\",1\r", "OK", 1000);
    printf("AT+QHTTPCFG contextid: %s\r\n", Gbuf);
    if (d < RSPOK) return 0;

    ClrBuffer();
    d = Send_Cmd_Wait("AT+QHTTPCFG=\"requestheader\",0\r", "OK", 1000);
    printf("AT+QHTTPCFG requestheader: %s\r\n", Gbuf);
    if (d < RSPOK) return 0;

    ClrBuffer();
    d = Send_Cmd_Wait("AT+QHTTPCFG=\"responseheader\",0\r", "OK", 1000);
    printf("AT+QHTTPCFG responseheader: %s\r\n", Gbuf);
    if (d < RSPOK) return 0;

    // Configure SSL context ID for HTTPS
    ClrBuffer();
    d = Send_Cmd_Wait("AT+QHTTPCFG=\"sslctxid\",1\r", "OK", 1000);
    printf("AT+QHTTPCFG sslctxid: %s\r\n", Gbuf);

    // Set longer timeout for large files
    ClrBuffer();
    d = Send_Cmd_Wait("AT+QHTTPCFG=\"rspout\",90\r", "OK", 1000);
    printf("HTTP response timeout: %s\r\n", Gbuf);

    /**********************************************************************************************************/
    /* Set URL */
    sprintf(urlcmd, "AT+QHTTPURL=%u,60\r", (unsigned int)strlen(curl));
    printf("Setting URL command: %s", urlcmd);

    ClrBuffer();
    d = Send_Cmd_Wait(urlcmd, "CONNECT", 10000);
    printf("URL setup response: %s\r\n", Gbuf);
    if (d < RSPOK) {
        printf("Failed to setup URL\r\n");
        return 0;
    }

    HAL_Delay(500); // Give time for CONNECT

    ClrBuffer();
    d = Send_Cmd_Wait(curl, "OK", 10000);
    if (d < RSPOK) {
        printf("URL set failed: %s\r\n", Gbuf);
        return 0;
    }
    printf("URL set successfully\r\n");

    /**********************************************************************************************************/
    /* Start HTTP GET */
    ClrBuffer();
    d = Send_Cmd_Wait("AT+QHTTPGET=80\r", "+QHTTPGET:", 30000);
    printf("QHTTPGET response: %s\r\n", Gbuf);
    if (d < RSPOK) {
        printf("HTTP GET failed: %s\r\n", Gbuf);
        return 0;
    }

    // Parse response - handle both success and error formats
    char *response_ptr = strstr(Gbuf, "+QHTTPGET:");
    if (response_ptr) {
        int err_code, http_code;
        int params_parsed = sscanf(response_ptr, "+QHTTPGET: %d,%d,%lu", &err_code, &http_code, &totalsize);

        if (params_parsed == 3) {
            // 3-parameter format: error_code, http_code, size
            if (err_code == 0 && http_code == 200) {
                printf("Total file size: %lu bytes\r\n", totalsize);
            } else {
                printf("HTTP error: %d, HTTP code: %d\r\n", err_code, http_code);
                return 0;
            }
        } else if (params_parsed == 1) {
            // 1-parameter format: error_code only
            printf("QHTTPGET error code: %d\r\n", err_code);
            switch (err_code) {
                case 701: printf("Error 701: HTTP(S) unknown error\r\n"); break;
                case 702: printf("Error 702: HTTP(S) timeout\r\n"); break;
                case 703: printf("Error 703: HTTP(S) busy\r\n"); break;
                case 714: printf("Error 714: HTTP(S) DNS error\r\n"); break;
                case 715: printf("Error 715: HTTP(S) socket create error\r\n"); break;
                case 716: printf("Error 716: HTTP(S) socket connect error\r\n"); break;
                case 726: printf("Error 726: Input timeout\r\n"); break;
                default: printf("Error %d: See Quectel documentation\r\n", err_code); break;
            }
            return 0;
        } else {
            printf("Failed to parse QHTTPGET response: '%s'\r\n", response_ptr);
            return 0;
        }
    } else {
        printf("No QHTTPGET response found in buffer\r\n");
        return 0;
    }

    /**********************************************************************************************************/
    /* Download firmware in chunks using AT+QHTTPGETEX */
    printf("<-- Downloading Firmware (Total: %lu bytes) -->\r\n", totalsize);

    // Initialize GSM HEX download context
    GsmHexDownloadInit(&gsmHexCtx, totalsize);

    while (bytesread < totalsize && retries < max_retries) {
        // Calculate remaining bytes for last chunk
        uint32_t remaining = totalsize - bytesread;
        uint32_t current_chunk = (remaining < chunksize) ? remaining : chunksize;

        // Prepare AT+QHTTPGETEX command with correct offset
        sprintf(urlcmd, "AT+QHTTPGETEX=60,%lu,%lu\r", bytesread, current_chunk);
        ClrBuffer();
        d = Send_Cmd_Wait(urlcmd, "+QHTTPGET:",10000);
        HAL_Delay(10);

        if (d >= RSPOK) {
            // Parse the GETEX response
            uint32_t bytes_available = 0;
            char *getex_resp = strstr(Gbuf, "+QHTTPGET:");
            if (getex_resp) {
                int err_code, http_code;
                if (sscanf(getex_resp, "+QHTTPGET: %d,%d,%lu", &err_code, &http_code, &bytes_available) == 3) {
                    if (err_code == 0 && (http_code == 206 || http_code == 200)) {
                        // Read the data
                        ClrBuffer();
                        d = Send_Cmd_Wait("AT+QHTTPREAD=80\r", "OK", 60000);
                        HAL_Delay(10);

                        if (d >= RSPOK) {
                            // Extract data between CONNECT and OK
                            char *data_start = strstr(Gbuf, "CONNECT\r\n");
                            if (data_start) {
                                data_start += 9; // Skip "CONNECT\r\n"
                                char *data_end = strstr(data_start, "\r\nOK");
                                uint32_t data_len = data_end ? (data_end - data_start) : strlen(data_start);

                                // Process the chunk with correct chunk ID
                                uint8_t result = GsmHexDownloadProcessChunk(&gsmHexCtx, data_start, data_len, bytesread / chunksize);
                                if (result == 0) {
                                    printf("Chunk processing failed\r\n");
                                    retries++;
                                    HAL_Delay(1000);
                                    continue;
                                } else {
                                    // Update bytesread only after successful processing
                                    bytesread += current_chunk;
                                    if (result == 2) {
                                        // End of file reached
                                        break;
                                    }
                                }
                            } else {
                                printf("Invalid QHTTPREAD data format\r\n");
                                retries++;
                                HAL_Delay(1000);
                            }
                        } else {
                            printf("\r\nQHTTPREAD failed: %s\r\n", Gbuf);
                            retries++;
                            HAL_Delay(1000);
                        }
                    } else {
                        printf("\r\nHTTP error in GETEX: %d, HTTP code: %d\r\n", err_code, http_code);
                        retries++;
                        HAL_Delay(1000);
                    }
                } else {
                    printf("\r\nFailed to parse QHTTPGETEX response\r\n");
                    retries++;
                    HAL_Delay(1000);
                }
            } else {
                printf("\r\nInvalid QHTTPGETEX response format\r\n");
                retries++;
                HAL_Delay(1000);
            }
        } else {
            printf("\r\nQHTTPGETEX failed: %s\r\n", Gbuf);
            retries++;
            HAL_Delay(1000);
        }
    }

    /**********************************************************************************************************/
    /* Finalize download */
    GsmHexDownloadFinish(&gsmHexCtx);

    /**********************************************************************************************************/
    /* Cleanup */
    ClrBuffer();
    d = Send_Cmd_Wait("AT+QHTTPSTOP\r", "OK", 5000);
    printf("HTTP session stopped\r\n");

    if (gsmHexCtx.parseError) {
        printf("\r\nFirmware download failed due to parsing/writing error\r\n");
        return 0;
    } else if (bytesread >= totalsize && !gsmHexCtx.parseError) {
        printf("\r\n<-- Firmware Download Complete: %lu/%lu bytes -->\r\n", gsmHexCtx.totalBytes, totalsize);
        return 1;
    } else {
        printf("\r\nFirmware download Error: %lu/%lu bytes (retries: %d)\r\n", gsmHexCtx.totalBytes, totalsize, retries);
        return 0;
    }
}


/*-----------------------------------------------------------------------------------------------------------------------------------*/
/*-----------------------------------------------------------------------------------------------------------------------------------*/

// Initialize GSM OTA
static void GsmHexDownloadInit(GsmHexDownloadContext *ctx, uint32_t file_size) {
    memset(ctx, 0, sizeof(GsmHexDownloadContext));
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

/*------------------------------------------------------------------------------------------------*/
/*------------------------------------------------------------------------------------------------*/

// Process GSM chunk data
// Process GSM chunk data (updated with inline progress option)
uint8_t GsmHexDownloadProcessChunk(GsmHexDownloadContext *ctx, const char *data, uint32_t len, uint32_t chunk_id) {
   static char Tftstr[250];
   static uint8_t Strdata[250];

	if (!ctx->downloadStarted) {
        printf("Error: Download not initialized\n");
        return 0;
    }

    if (ctx->parseError) {
        printf("Error: Previous parsing error, aborting\n");
        return 0;
    }

    // Strict check for chunk order
    if (chunk_id != ctx->lastChunkId) {
        printf("Error: Chunk ID %lu out of order (expected %lu)\n", chunk_id, ctx->lastChunkId);
        return 0;
    }

    // Validate data length
    if (len > 9216) {
        printf("Error: Invalid data length %lu in chunk %lu\n", len, chunk_id);
        ctx->parseError = true;
        return 0;
    }

    ctx->lastChunkId++;
    ctx->totalBytes += len;

    // Update progress (with inline option)
    uint8_t percentage = (uint8_t)((ctx->totalBytes * 100ULL) / ctx->expectedSize);
    if (percentage > ctx->lastPercentage) {
        if (percentage <= 100) {
            static uint8_t last_progress = 0; // For inline deduplication
            if (percentage != last_progress) {
                last_progress = percentage;
                if (GsmOTAdebug) {

                	SetPageHMI(UpdateSoft);
                    // Option 1: Block-style (new line)
                    printf("Downloading Progress: %u%%\n", percentage);
                    FirmwareInfo.DownloadProgress = percentage;
                    Write_Data_On_Address(percentage,0x1202);
                    memset(Tftstr, 0, 32);
            		sprintf(Tftstr, "        Downloading-%d%%", FirmwareInfo.DownloadProgress);
            		strcpy((char *)Strdata, Tftstr);
            		set_address(0x8B00, strlen(Tftstr));
            		HAL_UART_Transmit(&huart3, (uint8_t*)Strdata, strlen(Tftstr), 100);
            		while (HAL_UART_GetState(&huart3) != HAL_UART_STATE_READY);
            		memset(Strdata, 0, 250);



                    // Option 2: Inline-style (overwrite line, like original code)
                    // Uncomment the line below and comment the one above if preferred
                    // printf("\rDownloading... [%u%%]   ", percentage); // \r overwrites previous line
                }
            }
        } else {
            if (GsmOTAdebug) { printf("Wait For Sometime ...........\n\r"); }
        }
        ctx->lastPercentage = percentage;
    }

    // Process data (unchanged)
    for (uint32_t i = 0; i < len; i++) {
        char ch = data[i];
        if (ctx->lineIdx < sizeof(ctx->lineBuf) - 1) {
            ctx->lineBuf[ctx->lineIdx++] = ch;
        } else {
            printf("Error: lineBuf overflow at byte %lu in chunk %lu\n", i, chunk_id);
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
                return 2;
            }
        }
    }

    return 1;
}
// Finalize GSM OTA
void GsmHexDownloadFinish(GsmHexDownloadContext *ctx) {
    printf("===== Total Bytes Received: %lu, Lines Parsed: %lu =====\n",
           ctx->totalBytes, ctx->parsedLines);

    if (ctx->parseError) {
        printf("Download aborted due to parsing/writing error\n");
    } else {
        /*SystemReset();*/
        if(FirmwareInfo.DownloadProgress >= 100){
            printf("<---- Firmware Download Complete, Size %lu bytes ---->\n", ctx->totalBytes);
        	while(1){
        		static uint8_t resetcnt = 0;
        		SetPageHMI(Blinkpge);
        		Write_Data_On_Address(Otacplticon,FaulticonAddr);
        	    resetcnt++;
        		HAL_Delay(1000);
        		if(resetcnt >= 5){ SystemReset();}
        	}
        }
        else{
            printf("<---- Firmware Download Failed, Size %lu bytes ---->\n", ctx->totalBytes);
        	SystemReset();
        }
    }

    ctx->downloadStarted = false;
}


uint8_t DownloadFTPFile(char *filepath, uint32_t chunkSize, uint32_t fileSize)
{
	uint32_t offset = 0;
	    uint32_t reqLen = 0;
	    char cmd[128];

	    printf("\n=== FTP READ CHUNKS ===\n");
	    printf("File: %s, Size: %lu bytes, Chunk: %lu bytes\n",
	           filepath, fileSize, chunkSize);

	    //----------------------------------------------------
	    // 1) PUT MODULE INTO DATA MODE (FIRST COMMAND)
	    //----------------------------------------------------
	    ClrBuffer();
	    sprintf(cmd, "AT+QFTPGET=\"%s\",\"COM:\"\r", filepath);

	    printf("CMD => %s\n", cmd);

	    int r = Send_Cmd_Wait(cmd, "CONNECT", 15000);
	    if (r < RSPOK)
	    {
	        printf("ERROR: Failed to enter DATA MODE\n");
	        return 0;
	    }

	    //----------------------------------------------------
	    // Now module is in DATA MODE and starts sending file
	    // Next commands are chunk-based reads using startpos
	    //----------------------------------------------------

	    while (offset < fileSize)
	    {
	        reqLen = fileSize - offset;
	        if (reqLen > chunkSize) reqLen = chunkSize;

	        ClrBuffer();

	        //------------------------------------------------
	        // QUECTEL CHUNK READ:
	        // AT+QFTPGET="<file>","COM:",<startpos>,<downloadlen>
	        //------------------------------------------------
	        sprintf(cmd,
	                "AT+QFTPGET=\"%s\",\"COM:\",%lu,%lu\r",
	                filepath,
	                offset,
	                reqLen);

	        printf("CMD => %s\n", cmd);

	        //------------------------------------------------
	        // This command again returns:
	        // CONNECT
	        // <binary data>
	        // OK
	        // +QFTPGET: 0,<len>
	        //------------------------------------------------

	        r = Send_Cmd_Wait(cmd, "CONNECT", 15000);
	        if (r < RSPOK)
	        {
	            printf("ERROR: Chunk read failed at offset %lu\n", offset);
	            return 0;
	        }

	        //------------------------------------------------
	        // At this point: UART has received reqLen bytes of data.
	        // You MUST read the raw bytes from UART RX interrupt buffer.
	        //
	        // Gbuf contains the response AFTER data mode ends.
	        //------------------------------------------------
	        // Example:
	        // CONNECT
	        // <binary-bytes>
	        // OK
	        // +QFTPGET: 0,10240
	        //------------------------------------------------

	        // TODO: copy reqLen bytes from your UART data buffer to flash or RAM

	        offset += reqLen;
	        HAL_Delay(50);  // small delay between chunk requests
	    }

	    printf("\n=== COMPLETE: File read successfully ===\n");
	    return 1;

}



/*-----------------------------------------------------------------------------------------------------------------------------------*/
/*-----------------------------------------------------------------------------------------------------------------------------------*/

uint8_t GetNewFirmwareFTP(char *downloadurl)  // FTP, URL only
{
	int d = 0;
	char urlcmd[100], curl[256];
	char server[100], username[50], password[50], filepath[100];
	uint16_t ftp_port = 21;
	uint32_t totalsize = 0;
	uint32_t bytesread = 0;
	uint32_t chunksize = 512; // 512 bytes chunks for FTP
	uint8_t retries = 0;
	const uint8_t max_retries = 10;
	GsmHexDownloadContext gsmHexCtx; // Local context for GSM HEX download



    /* ---------------- URL VALIDATION ---------------- */
    if (!downloadurl || strlen(downloadurl) > 250) {
        printf("Invalid URL\r\n");
        return 0;
    }

    if (strncmp(downloadurl, "ftp://", 6) != 0) {
        printf("Not an FTP URL\r\n");
        return 0;
    }


    /* ---------------- URL PARSING ---------------- */

    char *ptr = downloadurl + 6;   // skip "ftp://"

    /* username */
    char *p = strchr(ptr, ':');
    if (!p) return 0;
    strncpy(username, ptr, p - ptr);
    username[p - ptr] = 0;

    /* password */
    ptr = p + 1;
    p = strchr(ptr, '@');
    if (!p) return 0;
    strncpy(password, ptr, p - ptr);
    password[p - ptr] = 0;

    /* server */
    ptr = p + 1;
    p = strchr(ptr, ':');
    if (!p) return 0;
    strncpy(server, ptr, p - ptr);
    server[p - ptr] = 0;

    /* port */
    ptr = p + 1;
    p = strchr(ptr, '/');
    if (!p) return 0;
    ftp_port = atoi(ptr);

    /* file path */
    strncpy(filepath, p + 1, sizeof(filepath) - 1);

    /* ---------------- DEBUG PRINT ---------------- */
    printf("FTP Parsed OK\r\n");
    printf("Server   : %s\r\n", server);
    printf("Port     : %u\r\n", ftp_port);
    printf("Username : %s\r\n", username);
    printf("Password : %s\r\n", password);
    printf("File     : %s\r\n", filepath);

	/**********************************************************************************************************/
	/* FTP Configuration */
	ClrBuffer();
	sprintf(urlcmd, "AT+QFTPCFG=\"account\",\"%s\",\"%s\"\r", username, password);
	d = Send_Cmd_Wait(urlcmd, "OK", 5000);
	if (d < RSPOK) {
	    printf("Failed: account configuration\r\n");
	    return 0;
	}

	/**********************************************************************************************************/
	/* Open FTP Connection */
	sprintf(urlcmd, "AT+QFTPOPEN=\"%s\",%u\r", server, ftp_port);
	printf("Opening FTP: %s\r\n", urlcmd);

	ClrBuffer();
	d = Send_Cmd_Wait(urlcmd, "+QFTPOPEN:", 30000);
	if (d < RSPOK) {
	    printf("FTP open failed\r\n");
	    return 0;
	}

	// Check open result
	char *open_ptr = strstr(Gbuf, "+QFTPOPEN:");
	if (open_ptr) {
	    int err_code;
	    if (sscanf(open_ptr, "+QFTPOPEN: %d", &err_code) == 1) {
	        if (err_code != 0) {
	            printf("FTP open error: %d\r\n", err_code);
	            return 0;
	        }
	    }
	}
	HAL_Delay(500);

	/**********************************************************************************************************/
	/* Get File Size */
	sprintf(urlcmd, "AT+QFTPSIZE=\"%s\"\r", filepath);
	ClrBuffer();
	d = Send_Cmd_Wait(urlcmd, "+QFTPSIZE:", 15000);
	printf("QFTPSIZE response: %s\r\n", Gbuf);

	if (d < RSPOK) {
	    printf("Failed to get file size\r\n");
	    Send_Cmd_Wait("AT+QFTPCLOSE\r", "OK", 5000);
	    return 0;
	}

	// Parse file size
	char *size_ptr = strstr(Gbuf, "+QFTPSIZE:");
	if (size_ptr) {
	    int err_code;
	    if (sscanf(size_ptr, "+QFTPSIZE: %d,%lu", &err_code, &totalsize) == 2) {
	        if (err_code == 0) {
	            printf("File size: %lu bytes\r\n", totalsize);
	        } else {
	            printf("QFTPSIZE error: %d ", err_code);
	            switch(err_code) {
	                case 627: printf("(File not found: '%s')\r\n", filepath); break;
	                case 628: printf("(Permission denied)\r\n"); break;
	                case 630: printf("(Not logged in)\r\n"); break;
	                default: printf("(Error code %d)\r\n", err_code); break;
	            }
	            Send_Cmd_Wait("AT+QFTPCLOSE\r", "OK", 3000);
	            return 0;
	        }
	    }
	}

	if (totalsize == 0) {
	    printf("Invalid file size\r\n");
	    Send_Cmd_Wait("AT+QFTPCLOSE\r", "OK", 3000);
	    return 0;
	}

	/**********************************************************************************************************/
	/* Initialize GSM HEX Download Context - Same as HTTPS */
	GsmHexDownloadInit(&gsmHexCtx, totalsize);

	/**********************************************************************************************************/
	/* Download File in Chunks with HEX Processing */
	uint32_t fileptr = 0;
	uint16_t totalchunks = (totalsize + chunksize - 1) / chunksize;  // Ceiling division
	uint16_t chunk_idx = 0;

	printf("<-- Downloading Firmware (Total: %lu bytes) -->\r\n", totalsize);
	printf("Starting download: %lu bytes in %u chunks\r\n", totalsize, totalchunks);

	while (fileptr < totalsize && retries < max_retries) {
	    uint32_t bytes_to_read = (totalsize - fileptr > chunksize) ? chunksize : (totalsize - fileptr);

	    // Request chunk with COM: mode and position
	    sprintf(urlcmd, "AT+QFTPGET=\"%s\",\"COM:\",%lu,%lu\r", filepath, fileptr, bytes_to_read);

	    ClrBuffer();
	    d = Send_Cmd_Wait(urlcmd, "CONNECT", 15000);

	    if (d >= RSPOK) {  // CONNECT is success
	        // Wait for data
	        HAL_Delay(100);

	        // Find data start after CONNECT
	        char *data_ptr = strstr(Gbuf, "CONNECT");
	        if (data_ptr) {
	            // Find actual data start (after CONNECT\r\n)
	            char *data_start = strstr(data_ptr, "\r\n");
	            if (data_start) {
	                data_start += 2;  // Skip \r\n after CONNECT

	                // Calculate data length (remaining buffer after CONNECT\r\n)
	                uint32_t data_len = strlen(data_start);

	                // If there's "OK" at the end, exclude it
	                char *ok_ptr = strstr(data_start, "\r\nOK");
	                if (ok_ptr) {
	                    data_len = ok_ptr - data_start;
	                }

	                if (GsmOTAdebug) {
	                    printf("Received %lu bytes of data\r\n", data_len);
	                }

	                /**********************************************************************************************************/
	                /* Process the chunk with GSM HEX Processing */
	                /**********************************************************************************************************/
	                uint8_t result = GsmHexDownloadProcessChunk(&gsmHexCtx, data_start, data_len, chunk_idx);

	                if (result == 0) {
	                    printf("Chunk processing failed\r\n");
	                    retries++;
	                    HAL_Delay(1000);
	                    continue;
	                } else {
	                    // Update counters only after successful processing
	                    bytesread += data_len;
	                    fileptr += data_len;
	                    chunk_idx++;

	                    if (GsmOTAdebug) {
	                        printf("(Chunk %u/%u, Total: %lu/%lu bytes)\r\n",
	                               chunk_idx, totalchunks, bytesread, totalsize);
	                    }

	                    if (result == 2) {
	                        // End of file reached
	                        printf("End of HEX file reached\r\n");
	                        break;
	                    }
	                }

	            } else {
	                printf("Data start not found after CONNECT\r\n");
	                retries++;
	                HAL_Delay(1000);
	                continue;
	            }
	        } else {
	            printf("CONNECT not found in response\r\n");
	            retries++;
	            HAL_Delay(1000);
	            continue;
	        }

	        // Wait for OK after data
	        HAL_Delay(100);

	    } else {
	        printf("CONNECT timeout for chunk at offset %lu\r\n", fileptr);
	        retries++;

	        if (retries >= max_retries) {
	            printf("Max retries reached, aborting\r\n");
	            break;
	        }

	        HAL_Delay(1000);
	        continue;
	    }

	    retries = 0;  // Reset retry counter on success
	    HAL_Delay(50);  // Small delay between chunks
	}

	/**********************************************************************************************************/
	/* Finalize download  */
	GsmHexDownloadFinish(&gsmHexCtx);

	/**********************************************************************************************************/
	/* Close FTP Connection */
	ClrBuffer();
	Send_Cmd_Wait("AT+QFTPCLOSE\r", "OK", 5000);

	/**********************************************************************************************************/
	/* Return result based on parsing status */
	if (gsmHexCtx.parseError) {
	    printf("\r\nFirmware download failed due to parsing/writing error\r\n");
	    return 0;
	} else if (bytesread >= totalsize && !gsmHexCtx.parseError) {
	    printf("\r\n<-- Firmware Download Complete: %lu/%lu bytes -->\r\n", gsmHexCtx.totalBytes, totalsize);
	    return 1;
	} else {
	    printf("\r\nFirmware download Error: %lu/%lu bytes (retries: %d)\r\n", gsmHexCtx.totalBytes, totalsize, retries);
	    return 0;
	}
}


/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
// Helper function to process Intel HEX data (optional)
uint8_t ProcessHexLine(char* hexline) {
    // Add your Intel HEX processing logic here
    // The format is: :LLAAAATT[DD...]CC
    // LL = byte count, AAAA = address, TT = type, DD = data, CC = checksum

    if(hexline[0] != ':') return 0; // Invalid hex line

    // Parse and validate checksum
    // Write to flash memory
    // Handle different record types (00=data, 01=EOF, 04=extended linear address, etc.)

    return 1;
}
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
uint8_t OpenFTPConnection(char *url,uint8_t FTPType) // ftp://user:pass@url/path
{
	char ftpUrl[200]; //, ftip[48]; uint16_t fport = 0;
	sprintf(ftpUrl,"%.198s",url);

	switch(FTPType)
	{
	case 1:
	    /*---------------------------------------------------------------------------------------------------------*/
//		if(SetUpFirmwareFtpDownload(ftpUrl)) { return 1; }       // Download firmware via FTP
//		else	{
//			char fcmd[256];
//			sprintf(fcmd,"AT+QFTPCLOSE\r");
//			ClrBuffer(); Send_CMD_Wait(fcmd,"OK",500);
//			return 0;
//		}
		/*---------------------------------------------------------------------------------------------------------*/
		break;
	case 2:
		/*---------------------------------------------------------------------------------------------------------*/
		//if(SetUpDiagnosticsFtp(ftpUrl)) { return 1; }    // Set FTP connection
		/*---------------------------------------------------------------------------------------------------------*/
		break;
	default :   break;
	}
	/*---------------------------------------------------------------------------------------------------------*/
	return 0;
}

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
volatile uint32_t StartLocation = 0, EndLocation = 99;
uint8_t ReadDiagnosticsFileAndUploadViaFTP(void)
{
	uint16_t filesize = 0, filelen = 0, TotalLen = 0;   // uint16_t startbytes = 0 ;
	uint8_t  d = 0;  //uint8_t datastatus = 0;  char *data = 0;

	uint16_t ReadLen = 0;
	UINT *length = 0;   char fcmd[256];

	Read_File((char *)LogsFile,&filesize); TotalLen = filelen = filesize;    // DiagFileName

	printf("<---- Total file length = %u ---->\n",TotalLen);
	while(TotalLen)
	{
		if (TotalLen > 99)
		{
			/*Continues uploading file on server*/
			char *Rdata = 0;
			/*---------------------------------------------------------------------------------------------------------*/
			/*Read data from SD card*/
			Rdata = Read_File_From_Ptr ((char *)LogsFile, length, StartLocation, 100);  Rdata[100] = 0;

			/*---------------------------------------------------------------------------------------------------------*/
			/*Send data to the GSM module*/
			sprintf(fcmd,"AT+QFTPPUT=\"%s\",\"COM:\",%lu,%u,%u\r\n",GetDiagnostics.fileName, StartLocation, 99, 0);
			ClrBuffer(); d = Send_CMD_Wait(fcmd,"CONNECT",3000);
			printf("<--------- FTP Cmd : %s",fcmd);  printf("%s",Gbuf);
			if (strstr(Gbuf,"ERROR:")) {
				ClrBuffer(); d = Send_CMD_Wait("+++","OK",500);   // 2000
				if(d < RSPOK)	{ PrintError((char *)Gbuf);  printf("<--- FTP Upload ERROR : %s\n",Gbuf); }
				PrintError((char *)Gbuf);  printf("<---------FTP QFTPPUT Response Error : %s\n",Gbuf);
				sprintf(fcmd,"AT+QFTPCLOSE\r"); ClrBuffer(); d = Send_CMD_Wait(fcmd,"OK",2000);
				return 0;
			}
			/*---------------------------------------------------------------------------------------------------------*/
			if(d < RSPOK)
			{
				/*----------------------------------------------------------------*/
				ClrBuffer(); d = Send_CMD_Wait("+++","OK",500);   // 2000
				if(d < RSPOK)	{ PrintError((char *)Gbuf);  printf("<--- FTP Upload ERROR : %s\n",Gbuf); }
				PrintError((char *)Gbuf);  printf("<---------FTP QFTPPUT Response Error : %s\n",Gbuf);
				sprintf(fcmd,"AT+QFTPCLOSE\r"); ClrBuffer(); d = Send_CMD_Wait(fcmd,"OK",2000);
				return 0;
				/*----------------------------------------------------------------*/
			}
			/*---------------------------------------------------------------------------------------------------------*/
			else
			{
				/*----------------------------------------------------------------*/
				ClrBuffer(); d = Send_CMD_Wait((char *)Rdata,"+QFTPPUT",2000);      // Send FTP data
				printf("%s",Gbuf);
				char * eurl = strstr(Gbuf,"+QFTPPUT");
				unsigned int du = 0; sscanf(eurl+12,"%u",&du);
				/*----------------------------------------------------------------*/
			}
			StartLocation += 100;
			TotalLen = TotalLen - 100;
			EndLocation += 100;
		}
		else
		{
			// Last bytes uploading on server OR Ending file uploading
			char *RLdata = 0;
			ReadLen = TotalLen;
			/*---------------------------------------------------------------------------------------------------------*/
			/*Read data from SD card*/
			RLdata = Read_File_From_Ptr ((char *)LogsFile, length, StartLocation, ReadLen);  RLdata[ReadLen] = 0;
			printf("\n<---- Data Length = %u ---->\n",strlen(RLdata));  //printf("%s",RLdata);
			/*---------------------------------------------------------------------------------------------------------*/
			/*Send data to the GSM module*/
			sprintf(fcmd,"AT+QFTPPUT=\"%s\",\"COM:\",%lu,%u,%u\r\n",GetDiagnostics.fileName, StartLocation, ReadLen, 1);
			ClrBuffer(); d = Send_CMD_Wait(fcmd,"CONNECT",3000);
			printf("<--------- FTP Cmd : %s",fcmd);  printf("%s",Gbuf);
			/*---------------------------------------------------------------------------------------------------------*/
			if(d < RSPOK)
			{
				ClrBuffer(); d = Send_CMD_Wait("+++","OK",500);   // 2000
				if(d < RSPOK)	{ PrintError((char *)Gbuf);  printf("<--- FTP Upload ERROR : %s\n",Gbuf); }
				PrintError((char *)Gbuf);  printf("<---------FTP QFTPPUT Response Error : %s\n",Gbuf);
				sprintf(fcmd,"AT+QFTPCLOSE\r"); ClrBuffer(); d = Send_CMD_Wait(fcmd,"OK",2000);
				return 0;
			}
			/*---------------------------------------------------------------------------------------------------------*/
			else
			{
				ClrBuffer(); d = Send_CMD_Wait((char *)RLdata,"+QFTPPUT",2000);      // Send FTP data
				/*----------------------------------------------------------------*/
				printf("%s",Gbuf);
				char * eurl = strstr(Gbuf,"+QFTPPUT");
				unsigned int du = 0; sscanf(eurl+12,"%u",&du);
				/*----------------------------------------------------------------*/
			}
			TotalLen = 0;
			ClrBuffer(); d = Send_CMD_Wait("+++","OK",500);   // 2000
			if(d < RSPOK)	{ PrintError((char *)Gbuf);  printf("<--- FTP Upload ERROR : %s\n",Gbuf); }
			else {  }
			sprintf(fcmd,"AT+QFTPCLOSE\r"); ClrBuffer(); d = Send_CMD_Wait(fcmd,"OK",2000);
			if(d < RSPOK)	{ PrintError((char *)Gbuf);  printf("<--- FTP Upload ERROR : %s\n",Gbuf); }
			else { return 1; }
		}
	}
	/*---------------------------------------------------------------------------------------------------------*/
	return 0;
}

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
char *DiagFileData = 0; uint16_t ReadSize = 600;

uint8_t ReadDiagnosticsFileNUpload(void)
{
	uint32_t filesize = 0, filelen = 0, TotalLen = 0; uint8_t  d = 0;
	uint16_t ReadLen = 0; UINT *length = 0;   char fcmd[256] = {0};

	Read_File_Length_Only((char *)LogsFile,&filesize);
	TotalLen = filelen = filesize;    // DiagFileName

	printf("<---- FTP File Name = %s ---->\n",GetDiagnostics.fileName);
	printf("<---- FTP File Length = %lu ---->\n",TotalLen);
	StartLocation = 0;
	/*---------------------------------------------------------------------------------------------------------*/

	while(TotalLen)
	{
		printf("<---- Pending Length : %lu ---->\n",TotalLen);
		if (TotalLen > ReadSize)
		{
			// Continues uploading file on server
			/*---------------------------------------------------------------------------------------------------------*/
			/*Read data from SD card*/
			DiagFileData = 0;  char *ReadData = 0;
			ReadData = Read_File_From_Ptr ((char *)LogsFile, length, StartLocation, ReadSize);  ReadData[ReadSize] = 0;
			//printf("\n<---- Data Length = %u ---->\n",strlen(DiagFileData));
//			printf("\n"); printf("%s",ReadData); printf("\n");

			/*---------------------------------------------------------------------------------------------------------*/
			/*Send data to the GSM module*/
			memset(fcmd,0,sizeof(fcmd));
			sprintf(fcmd,"AT+QFTPPUT=\"%s\",\"COM:\",%lu,%u,%u\r\n",GetDiagnostics.fileName, StartLocation, 599, 1);
			ClrBuffer(); d = Send_CMD_Wait(fcmd,"CONNECT",3000);
			//printf("<--------- FTP Cmd : %s",fcmd);  //printf("%s",Gbuf);
			/*---------------------------------------------------------------------------------------------------------*/
			if ((d < RSPOK) || (strstr(Gbuf,"ERROR:")))
			{
				/*----------------------------------------------------------------*/
				ClrBuffer(); d = Send_CMD_Wait("+++","OK",500);   // 2000
				if(d < RSPOK)	{ PrintError((char *)Gbuf);  printf("<--- FTP Upload ERROR : %s\n",Gbuf); }
				PrintError((char *)Gbuf);  printf("<---------FTP QFTPPUT Response Error : %s\n",Gbuf);
				sprintf(fcmd,"AT+QFTPCLOSE\r"); ClrBuffer(); d = Send_CMD_Wait(fcmd,"OK",2000);
				return 0;
				/*----------------------------------------------------------------*/
			}
			/*---------------------------------------------------------------------------------------------------------*/
			else
			{
				/*----------------------------------------------------------------*/
				ClrBuffer(); d = Send_CMD_Wait((char *)ReadData,"+QFTPPUT: 0",5000);      // Send FTP data
				//printf("%s",Gbuf);
				char * eurl = strstr(Gbuf,"+QFTPPUT");
				unsigned int du = 0; sscanf(eurl+12,"%u",&du);
				if (du == EndLocation){ }
				else { }
				StartLocation += ReadSize;    // todo
				TotalLen = TotalLen - ReadSize;
				EndLocation += ReadSize;  // todo
				/*----------------------------------------------------------------*/
			}
		}
		else
		{
			// Last bytes uploading on server OR Ending file uploading
			ReadLen = TotalLen;
			/*---------------------------------------------------------------------------------------------------------*/
			/*Read data from SD card*/
			DiagFileData = 0;  char *ReadData1 = 0;
			ReadData1 = Read_File_From_Ptr ((char *)LogsFile, length, StartLocation, ReadLen);  ReadData1[ReadLen] = 0;
			//printf("\n<---- Data Length = %u ---->\n",strlen(ReadData1));  //printf("%s",ReadData1);

			//ReadLen += StartLocation;
			/*---------------------------------------------------------------------------------------------------------*/
			/*Send data to the GSM module*/
			memset(fcmd,0,sizeof(fcmd));
			sprintf(fcmd,"AT+QFTPPUT=\"%s\",\"COM:\",%lu,%u,%u\r\n",GetDiagnostics.fileName, StartLocation, ReadLen, 1);
			ClrBuffer(); d = Send_CMD_Wait(fcmd,"CONNECT",2000);
			//printf("<--------- FTP Cmd : %s",fcmd);  printf("%s",Gbuf);
			/*---------------------------------------------------------------------------------------------------------*/
			if(d < RSPOK)
			{
				ClrBuffer(); d = Send_CMD_Wait("+++","OK",500);   // 2000
				if(d < RSPOK)	{ PrintError((char *)Gbuf);  printf("<--- FTP Upload ERROR : %s\n",Gbuf); }
				PrintError((char *)Gbuf);  printf("<---------FTP QFTPPUT Response Error : %s\n",Gbuf);
				sprintf(fcmd,"AT+QFTPCLOSE\r"); ClrBuffer(); d = Send_CMD_Wait(fcmd,"OK",2000);
				return 0;
			}
			/*---------------------------------------------------------------------------------------------------------*/
			else
			{
				/*----------------------------------------------------------------*/
				ClrBuffer(); d = Send_CMD_Wait((char *)ReadData1,"+QFTPPUT",5000);      // Send FTP data
				//printf("%s",Gbuf);
				char * eurl = strstr(Gbuf,"+QFTPPUT");
				unsigned int du = 0; sscanf(eurl+12,"%u",&du);
				/*----------------------------------------------------------------*/
			}
			TotalLen = 0;

			ClrBuffer(); d = Send_CMD_Wait("+++","OK",500);   // 2000
			if(d < RSPOK)	{ PrintError((char *)Gbuf);  printf("<--- FTP Upload ERROR : %s\n",Gbuf); }
			else {  }
			sprintf(fcmd,"AT+QFTPCLOSE\r"); ClrBuffer(); d = Send_CMD_Wait(fcmd,"OK",2000);
			if(d < RSPOK)	{ PrintError((char *)Gbuf);  printf("<--- FTP Upload ERROR : %s\n",Gbuf); }
			else {   return 1; }
		}
	}
	/*---------------------------------------------------------------------------------------------------------*/
	return 0;
}

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
uint8_t PrintError(char * buff)
{
	if(strstr(buff,"ERROR"))
	{
		unsigned int errocode = 0; char * err = strstr(buff,"ERROR");
		sscanf(err+7,"%u",&errocode); GSMErrorCodes(errocode);
	}
	return 0;
}

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
uint8_t UploadDiagFileToFTPServer(char *url)// ftp://user:pass@url/path
{
	char * ftpUser = strstr(url,"ftp:"); uint16_t port = 0;
	char *ftpip = {0};

	/*---------------------------------------------------------------------------------------------------------*/
	if(ftpUser)
	{
		ftpUser+=6;	char *fip = strstr(ftpUser,"@");
		if(fip)
		{
			fip[0] = 0; fip++;
			char *ftpPass = strstr(ftpUser,":");

			if(ftpPass)
			{
				/*---------------------------------------------------------------------------------------------------------*/
				ftpPass[0] = 0; ftpPass++;
				char fcmd[256] = {0}; int d = 0;
				sprintf(fcmd,"AT+QFTPCLOSE\r"); ClrBuffer(); d = Send_CMD_Wait(fcmd,"OK",2000);
				if(d < RSPOK)	{ PrintError((char *)Gbuf);  printf("<--- 1. FTP Upload ERROR : %s\n",Gbuf); }
				sprintf(fcmd,"AT+QFTPCFG=\"account\",\"%s\",\"%s\"\r",ftpUser,ftpPass);
				d = Send_CMD_Wait(fcmd,"OK",1000);
				if(d < RSPOK){ return 0; }
				char *fport = strstr(fip,":");
				char *fpath = strstr(fip,"/");
				if(fport){
					fport[0] = 0; fport++; unsigned int pno;
					if(sscanf(fport,"%u",&pno) == 1){ port = pno; }
					else {  return 0;  }
				}
				else { port = 21;  }
				/*---------------------------------------------------------------------------------------------------------*/
				if(fpath)
				{

					sprintf(ftpip,"%s",fip);
					uint8_t len = strlen(ftpip);
					for(uint8_t i = 0;i<len;i++) { if(ftpip[i] == '/') {  ftpip[i] = 0;  break;	} }

					/*---------------------------------------------------------------------------------------------------------*/
					sprintf(fcmd,"AT+QFTPOPEN=\"%s\",%u\r",ftpip,port); // Ftp Open
					ClrBuffer(); d = Send_CMD_Wait(fcmd,"QFTPOPEN",3000);  // QFTPOPEN
					/*---------------------------------------------------------------------------------------------------------*/
					printf("<---- FTP CMD = %s\n",fcmd);
					/*---------------------------------------------------------------------------------------------------------*/
					if(d < RSPOK)   //(d < RSPOK)
					{
						printf("<---- 2. FTP CMD = %s\n",fcmd);
						printf("<--- 3. FTP CMD Response Error = %s\r\n",Gbuf);
						if(strstr(Gbuf,"ERROR"))
						{
							unsigned int errocode = 0; char * err = strstr(Gbuf,"ERROR");
							sscanf(err+7,"%u",&errocode); GSMErrorCodes(errocode);
						}
						return 0;
					}
					else
					{
						/*---------------------------------------------------------------------------------------------------------*/
						fpath[0] = 0; fpath++;
						sprintf(fcmd,"AT+QFTPCWD=\"/%s\"\r",fpath); printf("%s\r\n",fcmd);
						ClrBuffer(); d = Send_CMD_Wait(fcmd,"+QFTPCWD:",3000);
//						printf("\n<---- FTP CMD = %s\n",fcmd);
//						printf("<--- FTP CMD Response = %s\r\n",Gbuf);
						if(d < RSPOK){
							printf("\n<---- 4. FTP CMD = %s\n",fcmd);
							printf("<--- 5. FTP CMD Response Error = %s\r\n",Gbuf);
							return 0; }
						else {
							if (ReadDiagnosticsFileNUpload())
							{
								printf("<--------- Uploaded Successfully \n");
								return 1;
							}
						}
						/*---------------------------------------------------------------------------------------------------------*/
					}
				}
				/*---------------------------------------------------------------------------------------------------------*/
			}
		}
	}
	/*---------------------------------------------------------------------------------------------------------*/
	return 0;
}

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
uint16_t DataLenToRead = 400;

uint8_t ReadAndUploadHTTPSDiagnosticsFile(void)
{
	uint32_t filesize = 0, filelen = 0, TotalLen = 0; uint8_t  d = 0;
	uint16_t ReadLen = 0; UINT *length = 0;   char fcmd[256] = {0};

	StartLocation = 0;

	Read_File_Length_Only((char *)LogsFile,&filesize);

	TotalLen = filelen = filesize;    // DiagFileName
	if (TotalLen >= 1024000) { StartLocation = filesize - 1024000; TotalLen =  1024000; }
	else if (TotalLen >= 524000) { StartLocation = filesize - 524000; TotalLen =  524000; }
	else {   StartLocation = 0; }

	printf("<---- Total Bytes To Upload = %lu ---->\n",TotalLen);
	printf("<---- Start Address = %lu ---->\n",StartLocation);

	/*---------------------------------------------------------------------------------------------------------*/
	sprintf(fcmd,"AT+QHTTPPOST=%lu,300,300\r\n",TotalLen);     // 300 -> 5 min
	ClrBuffer(); d = Send_CMD_Wait(fcmd,"CONNECT",3000);
	if(d < RSPOK) { printf("<---- QHTTP Command Response = %s ---->\n",Gbuf);  return 0; }
	else {

		while(TotalLen)
		{
			printf("<---- Pending Length : %lu ---->\n",TotalLen);

			if (TotalLen > DataLenToRead)
			{
				/*---------------------------------------------------------------------------------------------------------*/
				/*Read data from SD card*/
				char *ReadData = 0;
				ReadData = Read_File_From_Ptr ((char *)LogsFile, length, StartLocation, DataLenToRead);  ReadData[DataLenToRead] = 0;
				/*---------------------------------------------------------------------------------------------------------*/
				/*Send data*/
				HAL_UART_Transmit(&huart2,(uint8_t *)ReadData,strlen(ReadData),1000);
				/*---------------------------------------------------------------------------------------------------------*/
				StartLocation += DataLenToRead;  TotalLen -= DataLenToRead;
				/*---------------------------------------------------------------------------------------------------------*/
			}
			else
			{
				ReadLen = TotalLen;
				/*---------------------------------------------------------------------------------------------------------*/
				/*Read data from SD card*/
				char *ReadData1 = 0;
				ReadData1 = Read_File_From_Ptr ((char *)LogsFile, length, StartLocation, ReadLen);  ReadData1[ReadLen] = 0;
				/*---------------------------------------------------------------------------------------------------------*/
				/*Send data*/
				HAL_UART_Transmit(&huart2,(uint8_t *)ReadData1,strlen(ReadData1),1000);
				printf("<---- End Address : %lu ---->\n",(StartLocation+ReadLen));
				printf("<---- HTTPS File Upload Completed ---->\n");
				TotalLen = 0;
				/*---------------------------------------------------------------------------------------------------------*/
			}
		}
	}

	/*---------------------------------------------------------------------------------------------------------*/
	StartLocation = 0;
	if (TotalLen == 0) { return 1;}
	else { return 0;}
	/*---------------------------------------------------------------------------------------------------------*/
}

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
uint8_t DiagnosticsFileUploadViaHTTPS(void)
{
	int d = 0;  char urlcmd[28] , curl[200];

	sprintf(curl,"%.198s",GetDiagnostics.location);
	ClrBuffer(); Send_CMD_Wait("at+qfclose=3000\r","OK",500); HAL_Delay(600);
	ClrBuffer(); d = Send_CMD_Wait("AT+QHTTPCFG=\"sslctxid\",4\r","OK",150); HAL_Delay(300);
	sprintf(urlcmd,"AT+QHTTPURL=%u,60\r",strlen(curl));
	ClrBuffer(); d = Send_CMD_Wait(urlcmd,"CONNECT",60000);

	ClrBuffer(); d = Send_CMD_Wait(curl,"OK",500); if(d < RSPOK){ return 0; }
	ClrBuffer(); d = Send_CMD_Wait("AT+QHTTPPOST=?\r","OK",1000);  printf("%s\r\n",Gbuf);

    if (ReadAndUploadHTTPSDiagnosticsFile()) {

    	printf("<------- File Uploaded successfully \r\n");
		ClearDiagFile(LogsFile);                      // Clear FTP file
		CreateFile(LogsFile);
		return 1;
    }
    else { printf("<------- GSM: HTPPS File Upload Error\r\n"); }
	/*---------------------------------------------------------------------------------------------------------*/
	return 0;
}

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
void GSMErrorCodes(uint16_t code)
{
 switch(code)
 {
 case 421: printf("<---- Error: Service not available, closing control connection ---->\n");          break;
 case 425: printf("<---- Error: Open data connection failed ---->\n");                                break;
 case 426: printf("<---- Error: Connection closed; transfer aborted ---->\n");                        break;
 case 450: printf("<---- Error: Requested file action not taken ---->\n");                            break;
 case 451: printf("<---- Error: Requested action aborted: local error in processing ---->\n");        break;
 case 452: printf("<---- Error: Requested action not taken: insufficient system storage ---->\n");    break;
 case 500: printf("<---- Error: Syntax error, command unrecognized ---->\n");                         break;
 case 501: printf("<---- Error: Syntax error in parameters or arguments ---->\n");                    break;
 case 502: printf("<---- Error: Command not implemented ---->\n");                                    break;
 case 503: printf("<---- Error: Bad sequence of commands ---->\n");                                   break;
 case 504: printf("<---- Error: Command parameter not implemented ---->\n");                          break;
 case 530: printf("<---- Error: Not logged in ---->\n");                                              break;
 case 532: printf("<---- Error: Need account for storing files ---->\n");                             break;
 case 550: printf("<---- Error: Requested action not taken: file unavailable ---->\n");               break;
 case 551: printf("<---- Error: Requested action aborted: page type unknown ---->\n");                break;
 case 552: printf("<---- Error: Requested file action aborted: exceeded storage allocation ---->\n"); break;
 case 553: printf("<---- Error: Requested action not taken: file name not allowed  ---->\n");         break;
 case 601: printf("<---- Error: Unknown error ---->\n");                                              break;
 case 602: printf("<---- Error: FTP(S) server blocked ---->\n");                                      break;
 case 603: printf("<---- Error: FTP(S) server busy ---->\n");                                         break;
 case 604: printf("<---- Error: DNS parse failed ---->\n");                                           break;
 case 605: printf("<---- Error: Network error ---->\n");                                              break;
 case 606: printf("<---- Error: Control connection closed ---->\n");                                  break;
 case 607: printf("<---- Error: Data connection closed ---->\n");                                     break;
 case 608: printf("<---- Error: Socket closed by peer ---->\n");                                      break;
 case 609: printf("<---- Error: Timeout error ---->\n");                                              break;
 case 610: printf("<---- Error: Invalid parameter ---->\n");                                          break;
 case 611: printf("<---- Error: Failed to open file ---->\n");                                        break;
 case 612: printf("<---- Error: File position invalid ---->\n");                                      break;
 case 613: printf("<---- Error: File error ---->\n");                                                 break;
 case 614: printf("<---- Error: Service not available, closing control connection ---->\n");          break;
 case 615: printf("<---- Error: Open data connection failed ---->\n");                                break;
 case 616: printf("<---- Error: Connection closed; transfer aborted ---->\n");                        break;
 case 617: printf("<---- Error: Requested file action not taken ---->\n");                            break;
 case 618: printf("<---- Error: Requested action aborted: local error in processing ---->\n");        break;
 case 619: printf("<---- Error: Requested action not taken: insufficient system storage ---->\n");    break;
 case 620: printf("<---- Error: Syntax error, command unrecognized ---->\n");                         break;
 case 621: printf("<---- Error: Syntax error in parameters or arguments ---->\n");                    break;
 case 622: printf("<---- Error: Command not implemented ---->\n");                                    break;
 case 623: printf("<---- Error: Bad sequence of commands ---->\n");                                   break;
 case 624: printf("<---- Error: Command parameter not implemented ---->\n");                          break;
 case 625: printf("<---- Error: Not logged in ---->\n");                                              break;
 case 626: printf("<---- Error: Need account for storing files ---->\n");                             break;
 case 627: printf("<---- Error: Requested action not taken ---->\n");                                 break;
 case 628: printf("<---- Error: Requested action aborted: page type unknown ---->\n");                break;
 case 629: printf("<---- Error: Requested file action aborted ---->\n");                              break;
 case 630: printf("<---- Error: Requested file name invalid ---->\n");                                break;
 case 631: printf("<---- Error: SSL authentication failed ---->\n");                                  break;
 default :  break;
 }
}


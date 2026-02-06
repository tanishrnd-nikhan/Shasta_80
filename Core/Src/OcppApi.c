/*
 * OcppApi.c
 *
 *  Created on: Dec 2, 2024
 *      Author: Ankit
 */


#include"main.h"
#include"OcppApi.h"
#include"WebSocket.h"
#include"ExtFlash.h"
#include"LocalAuthList.h"
#include"SdCard.h"
#include"ChargState.h"
#include"Gsm.h"
#include"ChargerData.h"
#include"ErrorCode.h"
#include"Ocpp2.h"
#include "EEPROM.h"
#include"ChargingProfile.h"
#include"Dwin.h"

/*-------------------------------------------------------------------------------------------------------*/
OcppServer	PrimServer = {0} , SecServer = {0};
OcppSession Conn1OcppSes = {0}, Conn2OcppSes = {0};  // Conn0OcppSes = {0},
TypeDefEEPROMConfig EEPROMConfiguration, LocalEEPROMConfiguration;

TypedefGetDiagnostics GetDiagnostics;

uint8_t ScheduledChangeAvailabilityFlag_0 = 0;
uint8_t ScheduledChangeAvailabilityFlag_1 = 0;
uint8_t ScheduledChangeAvailabilityFlag_2 = 0;

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
uint8_t  MsgResponseId = 0, MsgResponseIDSec = 0;
uint8_t Fdata[MaxPayloadSize] = {0};     /*For testing only*/
uint8_t FirmTest = 0;  // For testing only


/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
volatile uint16_t DefaultMessageTimer = 0;
uint16_t SecServerHeartbeatInterval = 30;
extern uint32_t RdId1Timer;
char RFID_Gbuf[24];

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
void ParseClearCacheMessage(char *jsonstr, WebSock * wsPack);
void ParseSendLocalListMessage(char *jsonstr, WebSock * wsPack);
void ResponseLocalListVersion(WebSock * wsPack);
void ParseGetLocalListVersionMessage(char *jsonstr, WebSock * wsPack);
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/


uint16_t mSTimer = 0;
void OcppTimerCallBack(void)
{
	mSTimer++;
	if (WiFiCmdTimer) { WiFiCmdTimer--; }
	if(mSTimer >= 1000)
	{
		mSTimer = 0;
		WifiCheckTimeOut++;
		//# Clear The RFID Counter
		if(RdId1Timer){ RdId1Timer--; }
		Conn1OcppSes.MeterTimer++;
		if (PrimServer.ResponseTout > 0){ PrimServer.ResponseTout++; }         /*Primary Server OCPP Messages Transmit Delay*/
	    if (FirmwareDownloadTimer) { FirmwareDownloadTimer++; }

		if (PrimServer.ServerState == Ocpplinkup) { PrimServer.HartbeatTimer++; }
		if (SecServer.ServerState == Ocpplinkup)  { SecServer.HartbeatTimer++;  }
		if(Chrg1State.StateFlags & STARTCHARGE){ PlugIn_Ch1_TimeOut++; } else{ PlugIn_Ch1_TimeOut = 0;}
        if(Authpagetimeout){Authpagetimeout--;}
	}
}


/****************************************************************************************************************************************/
/**************************************************** Status Response *******************************************************************/
/****************************************************************************************************************************************/
uint8_t StatusNofiResponse(uint8_t conn, WebSock * wsPack)
{
	char * pstr = strstr((char *)wsPack->payload,"[3,\"");
	if(pstr)
	{
		unsigned long rkey = 0;
		sscanf(pstr+4,"%lu",&rkey);
		if(rkey == wsPack->Ocppmsgid){
			if(wsPack->Connid == 0)   {  CheckStatusResponse(conn); /*StatusResponse();*/ }
			else if(wsPack->Connid == 1)  {  StatusResponseSecServer(conn); }
			return 1;
		}
	}
	return 0;
}
/****************************************************************************************************************************************/
/**************************************************** Status Response *******************************************************************/
/****************************************************************************************************************************************/
uint8_t StatusNofiResponseNotSupported(uint8_t conn, WebSock * wsPack)
{
	char * pstr = strstr((char *)wsPack->payload,"[4,\"");
	if(pstr)
	{
		unsigned long rkey = 0;
		sscanf(pstr+4,"%lu",&rkey);
		if(rkey == wsPack->Ocppmsgid){
			if(wsPack->Connid == 0)   {  CheckStatusResponse(conn); /*StatusResponse();*/ }
			else if(wsPack->Connid == 1)  {  StatusResponseSecServer(conn); }
			return 1;
		}
	}
	return 0;
}

/*---------------------------------------------------------------------------------------------------------*/
 /*OCPP Response Check Sent TO Server indicated by [3,\" in the received string*/
/*---------------------------------------------------------------------------------------------------------*/
void BootNofiResponse(WebSock * wsPack)//[3,"3171561873",{"currentTime":"2023-03-10T14:26:40.367685","interval":300,"status":"Accepted"}]
{
	char * pstr = strstr((char *)wsPack->payload,"[3,\"");

	if(pstr)
	{
		unsigned long rkey = 0;
		sscanf(pstr+4,"%lu",&rkey);
		if(rkey == wsPack->Ocppmsgid)
		{
			pstr = strstr((char *)wsPack->payload,"currentTime"); if(pstr){ SetRtcDateTime(pstr+16); }
			pstr = strstr((char *)wsPack->payload,"interval");
			if(pstr){ unsigned int ui =0 ; sscanf(pstr+10,"%u",&ui); if(wsPack->Connid == 0) { ChrgConfig.HeartbeatInterval = ui; } }
			if(ChrgConfig.HeartbeatInterval <= 5) { ChrgConfig.HeartbeatInterval = 300;  }
			/*---------------------------------------------------------------------------------------------------------*/
			if(strstr((char *)wsPack->payload,"Accepted")){
				if(wsPack->Connid == 0){ PrimServer.Status =  Accepted; PrimServer.ServerState = Ocpplinkup; }
				if(wsPack->Connid == 1){ SecServer.Status =  Accepted; SecServer.ServerState = Ocpplinkup; } }
			else if(strstr((char *)wsPack->payload,"Pending")){
				if(wsPack->Connid == 0){ PrimServer.Status =  Pending;  PrimServer.interval = ChrgConfig.HeartbeatInterval; PrimServer.ServerState = OcpplinkupFailed;  }
				if(wsPack->Connid == 1){ SecServer.Status =  Pending;  SecServer.interval = ChrgConfig.HeartbeatInterval; SecServer.ServerState = OcpplinkupFailed;  } }
			else if(strstr((char *)wsPack->payload,"Rejected")){
				if(wsPack->Connid == 0){ PrimServer.Status =  Rejected; PrimServer.interval = ChrgConfig.HeartbeatInterval /*PrimServer.interval = 900*/;  PrimServer.ServerState = OcpplinkupFailed;  }
				if(wsPack->Connid == 1){ SecServer.Status =  Rejected; SecServer.interval = ChrgConfig.HeartbeatInterval /*SecServer.interval = 900*/ ;  SecServer.ServerState = OcpplinkupFailed; }}
			/*---------------------------------------------------------------------------------------------------------*/
		}
	}
}

/****************************************************************************************************************************************/
/****************************************************** Hearbeat Response ***************************************************************/
/****************************************************************************************************************************************/
uint8_t HearbeatResponse(WebSock * wsPack)
{
	char * pstr = strstr((char *)wsPack->payload,"[3,\"");
	if(pstr)
	{
		unsigned long rkey = 0;
		sscanf(pstr+4,"%lu",&rkey);
		if(rkey == wsPack->Ocppmsgid)
		{
		   //char * pstr = strstr((char *)wsPack->payload,"currentTime"); if(pstr){ SetRtcDateTime(pstr+16); }
           return 1;
		}
	}
	return 0;
}
/****************************************************************************************************************************************/
/****************************************************** Authorize Response **************************************************************/
/****************************************************************************************************************************************/
void AuthorizeResponse(OcppSession *ocs,ChrgState *chst,WebSock * wsPack)
{
	char * pstr = strstr((char *)wsPack->payload,"[3,\"");
	if(pstr)
	{
		unsigned long rkey = 0;
		uint8_t status = 0;
		sscanf(pstr+4,"%lu",&rkey);
		if(rkey == wsPack->Ocppmsgid)
		{
			/*---------------------------------------------------------------------------------------------------------*/
			if(strstr((char *)wsPack->payload,"Accepted"))
			{
				PlayBuzzer(2);
				status = Accepted;
				chst->StateFlags |= STARTCHARGE;
				Chrg1State.RfidState = cardauthpass;
				Chrg1State.rfiddisplaytime = RFIDDISTIMEOUT;

				Preparing_Flag = 1; // Start Trans
				printf("<--- IdTag Accepted --->\r\n");
				sprintf(ocs->LocalRfid,"%s",RFID_Gbuf);

				//memset(chst->RfidTag,0,sizeof(chst->RfidTag));   //chst->RfidTag[0] = 0;
				for(uint8_t i = 0;i<=sizeof(chst->RfidTag);i++) { chst->RfidTag[i] = 0; }

				if(chst->connectorid == 1)  {
					PlugIn_Ch1_TimeOutFlag = SET;
					Timers.T_PlugIn_Ch1_TimeOut = ChrgConfig.ConnectionTimeOut + PlugInTimeAddUp;
				}
			}
			/*---------------------------------------------------------------------------------------------------------*/
			else if(strstr((char *)wsPack->payload,"Blocked")) {
				PlayBuzzer(3);
				status = Blocked;
            	Chrg1State.RfidState = cardblocked;
            	Chrg1State.rfiddisplaytime = RFIDDISTIMEOUT;
				printf("<--- Tag Blocked --->\r\n");
				memset(chst->RfidTag,0,sizeof(chst->RfidTag));
			}
			/*---------------------------------------------------------------------------------------------------------*/
			else if(strstr((char *)wsPack->payload,"Expired")) {
				PlayBuzzer(3);
				status = Expired;
            	Chrg1State.RfidState = cardexpire;
            	Chrg1State.rfiddisplaytime = RFIDDISTIMEOUT;
				printf("<--- Tag Expired --->\r\n");
				memset(chst->RfidTag,0,sizeof(chst->RfidTag));
			}
			/*---------------------------------------------------------------------------------------------------------*/
			else if(strstr((char *)wsPack->payload,"Invalid")) {
				PlayBuzzer(3);
				status = Invalid;
            	Chrg1State.RfidState = cardinvelid;
            	Chrg1State.rfiddisplaytime = RFIDDISTIMEOUT;
				printf("<--- Invalid Tag --->\r\n");
				memset(chst->RfidTag,0,sizeof(chst->RfidTag));

			}
			/*---------------------------------------------------------------------------------------------------------*/
			else if(strstr((char *)wsPack->payload,"ConcurrentTx")) {
				PlayBuzzer(3);
				status = ConcurrentTx;
				printf("<--- Tag ConcurrentTx --->\r\n");
				memset(chst->RfidTag,0,sizeof(chst->RfidTag));
			}
			/*---------------------------------------------------------------------------------------------------------*/
			if(strstr((char *)wsPack->payload,"parentIdTag"))
			{
               /*Write code here*/
			}
			/*---------------------------------------------------------------------------------------------------------*/
			if(status == Accepted)
			{
				if(strstr((char *)wsPack->payload,"expiryDate"))
				{
					char * pstr = strstr((char *)wsPack->payload,"expiryDate");
					if(pstr){
						if (UpdateInCache((char *)ocs->LocalRfid,status,pstr+15))   /*Update RFID In Cache List*/
						{printf("<---- Cache List Updated ---->\n"); }
						else { printf("<---- Cache List Update Failed ---->\n"); }
					}
				}
				/*---------------------------------------------------------------------------------------------------------*/
				else
				{
					if (UpdateInCache((char *)ocs->LocalRfid,status,0))            /*Update RFID In Cache List*/
					{printf("<---- Cache List Updated ---->\n");}
					else { printf("<---- Cache List Update Failed ---->\n"); }
				}
			}
			if(chst->connectorid == 1)       { RFID1_Status = status; }             /*Start Connector timeout*/
			/*---------------------------------------------------------------------------------------------------------*/
			//memset(chst->RfidTag,0,sizeof(chst->RfidTag)); //chst->RfidTag[0] = 0;   // Clear RFID Tag Buffer
			/*---------------------------------------------------------------------------------------------------------*/
		}
	}
}
/****************************************************************************************************************************************/
/************************************************* StartTransaction Response ************************************************************/
/****************************************************************************************************************************************/
void StartTransactionResponse(OcppSession *ocs,ChrgState *chst,WebSock * wsPack)
{
	char * pstr = strstr((char *)wsPack->payload,"[3,\"");
	if(pstr)
	{
		unsigned long rkey = 0;
		sscanf(pstr+4,"%lu",&rkey);
		/*---------------------------------------------------------------------------------------------------------*/
		if(rkey == wsPack->Ocppmsgid)
		{
			ocs->OcppFlags &= ~StartTransFlag;
			if(strstr((char *)wsPack->payload,"Accepted"))
			{
				char *trid = strstr((char *)wsPack->payload,"transactionId");
				if(trid)
				{
					trid+=15; unsigned long tid = 0;
					if(sscanf(trid,"%lu",&tid) == 1)
					{
						ocs->transactionId = tid;
						chst->StateFlags |= STARTSTATUSUPDATE;
						EEPROMConfiguration.TxnId_ra = ocs->transactionId;
						UpdateOtherConfiguration();
					}
					if (Ocppdebug) { printf("<---- Transaction Id: %lu---->\n",ocs->transactionId ); }
				}
			}
			/*---------------------------------------------------------------------------------------------------------*/
			else if(strstr((char *)wsPack->payload,"Rejected")){
				printf("<-- StartTransaction Rejected -- >\r\n");
				ocs->transactionId = 0;
				chst->StateFlags |= STOPCHARGE;
				Preparing_Flag = 0; // Stop Trans
				EEPROMConfiguration.TxnId_ra = ocs->transactionId;
				UpdateOtherConfiguration();

			}
			/*---------------------------------------------------------------------------------------------------------*/
			else if(strstr((char *)wsPack->payload,"ConcurrentTx")){
				printf("<-- StartTransaction ConcurrentTx -- >\r\n");
				ocs->transactionId = 0;
				chst->StateFlags |= STOPCHARGE;
				Preparing_Flag = 0; // Stop Trans
				EEPROMConfiguration.TxnId_ra = ocs->transactionId;
				UpdateOtherConfiguration();

			}
			/*---------------------------------------------------------------------------------------------------------*/
			else if(strstr((char *)wsPack->payload,"Invalid"))
			{
				if (ChrgConfig.FreeVendMode) //((ChrgConfig.SoftFreeVendMode == SET)|| (HardFreeVend == SET))
				{
					char *trid = strstr((char *)wsPack->payload,"transactionId");
					if(trid)
					{
						trid+=15; unsigned long tid = 0;
						if(sscanf(trid,"%lu",&tid) == 1)
						{
							ocs->transactionId = tid;
							chst->StateFlags |= STARTSTATUSUPDATE;
							EEPROMConfiguration.TxnId_ra = ocs->transactionId;
							UpdateOtherConfiguration();
						}
					}
				}
				else if (ChrgConfig.StopTransactionOnInvalidId == SET)
				{
					char *trid = strstr((char *)wsPack->payload,"transactionId");
					if(trid)
					{
						trid+=15; unsigned long tid = 0;
						if(sscanf(trid,"%lu",&tid) == 1)
						{
							ocs->transactionId = tid;
							//chst->StateFlags |= STARTSTATUSUPDATE;
							chst->StateFlags |= STOPCHARGE;
							Preparing_Flag = 0; // Stop Trans
//							EEPROMConfiguration.TxnId_ra = ocs->transactionId;
//							UpdateOtherConfiguration();

						}
						if (Ocppdebug) { printf("<---- Transaction Id: %lu---->\n",ocs->transactionId ); }
					}
				}
			}
			/*---------------------------------------------------------------------------------------------------------*/
		}
	}
}
/****************************************************************************************************************************************/
/************************************************** StopTransaction Response ************************************************************/
/****************************************************************************************************************************************/
void StopTransactionResponse(OcppSession *ocs,ChrgState *chst,WebSock * wsPack)
{
	char * pstr = strstr((char *)wsPack->payload,"[3,\"");
	if(pstr)
	{
		unsigned long rkey = 0;
		sscanf(pstr+4,"%lu",&rkey);
		if(rkey == wsPack->Ocppmsgid)
		{
			ocs->OcppFlags &= ~StopTransFlag;
			for(uint8_t i = 0;i<=sizeof(chst->RfidTag);i++) { chst->RfidTag[i] = 0; }
			for(uint8_t i = 0;i<=sizeof(ocs->LocalRfid);i++) { ocs->LocalRfid[i] = 0; }
			memset(RFID_Gbuf, 0, sizeof(RFID_Gbuf));
			ocs->StopReason = 0;   // Clear Stop Reason


			if(strstr((char *)wsPack->payload,"Accepted")) {
				printf("<-- StopTransaction Accepted -- >\r\n");

//				if(chst->connectorid == 1) { ChrgConfig.Transaction_1 = 0 ; ChrgConfig.Conn1_State = Available;   }
//				else if(chst->connectorid == 2) {  ChrgConfig.Transaction_2 = 0; ChrgConfig.Conn2_State = Available; }
//				SaveConfiguration();
			}
			else if(strstr((char *)wsPack->payload,"Rejected")) {
				printf("<-- StopTransaction Rejected -- >\r\n");
			}
			else if(strstr((char *)wsPack->payload,"Blocked")) {
				printf("<-- StopTransaction Rejected -- >\r\n");
			}
			else if(strstr((char *)wsPack->payload,"Expired")) {
				printf("<-- StopTransaction RFid Expired -- >\r\n");
			}
			else if(strstr((char *)wsPack->payload,"ConcurrentTx")) {
				printf("<-- StopTransaction ConcurrentTx -- >\r\n");
			}
			else if(strstr((char *)wsPack->payload,"Invalid")) {
				printf("<-- Invalid Transaction -- >\r\n");

			}
			ocs->transactionId = 0;
			EEPROMConfiguration.TxnId_ra = ocs->transactionId;
			UpdateOtherConfiguration();
		}
	}
}

/****************************************************************************************************************************************/
   /************************************************** Violation Response ************************************************************/
/****************************************************************************************************************************************/
void ViolationResponse(OcppSession *ocs,ChrgState *chst,WebSock * wsPack)
{
	char * pstr = strstr((char *)wsPack->payload,"[4,\"");
	if(pstr)
	{
		unsigned long rkey = 0;
		sscanf(pstr+4,"%lu",&rkey);
		if(rkey == wsPack->Ocppmsgid)
		{
			ocs->OcppFlags &= ~StopTransFlag;
			memset(chst->RfidTag,0,sizeof(chst->RfidTag));
			if(strstr((char *)wsPack->payload,"Invalid")) {  printf("<-- Invalid Transaction -- >\r\n");  }

			ocs->transactionId = 0;
			chst->LastStatus=Finishing;
			EEPROMConfiguration.TxnId_ra = ocs->transactionId;
			UpdateOtherConfiguration();


			if(chst->connectorid == 1) { ChrgConfig.Transaction_1 = 0 ; ChrgConfig.Conn1_State = Available;   }
		}
		else  {  /* Write code here */  }
	}
}
/****************************************************************************************************************************************/
   /************************************************** Violation Response ************************************************************/
/****************************************************************************************************************************************/
void ViolationResponseHandler(OcppSession *ocs,ChrgState *chst,WebSock * wsPack)
{

	char * pstr = strstr((char *)wsPack->payload,"[4,\"");
	unsigned long rkey = 0;
	sscanf(pstr+4,"%lu",&rkey);

	if(rkey == wsPack->Ocppmsgid)
	{
		switch(MsgResponseId)
		{
		case StatusNRsp:
			break;
		case Status1Rsp:

			break;
		case Status2Rsp:

			break;
		case HEARTBEAT:

			break;
		case AUTHORIZE1:

			break;
		case AUTHORIZE2:

			break;
		case START_TRANS1:
			ocs->OcppFlags &= ~StartTransFlag;
			chst->StateFlags |= STOPCHARGE;
			Preparing_Flag = 0; // Stop Trans


			break;
		case START_TRANS2:

			break;
		case STOP_TRANS1:


			break;
		case STOP_TRANS2:

			break;
		case METER_VALUE1:

			break;
		case METER_VALUE2:

			break;
		case FirmStatusRsp:

			break;
		case DiagnosStatusRsp:

			break;
		case ClockAliMeterValue1:

			break;
		case ClockAliMeterValue2:

			break;
		case NotifiEventRsp_1:

			break;
		case NotifiEventRsp_2:

			break;
		case 19:

			break;
		case 20:

			break;
		case 21:

			break;
		case 22:

			break;
		case 23:

			break;
		default : break;
		}
	}

}
/****************************************************************************************************************************************/
/***************************************************** Meter Value Response *************************************************************/
/****************************************************************************************************************************************/
uint8_t MeterValueResponse(WebSock * wsPack)
{
	char * pstr = strstr((char *)wsPack->payload,"[3,\"");
	if(pstr)
	{
		unsigned long rkey = 0;
		sscanf(pstr+4,"%lu",&rkey);
		if(rkey == wsPack->Ocppmsgid){ return 1; }
	}
	return 0;
}

/*<--------------------------------------------------------------------------------------------------------------------------------->*/

uint8_t FrameErrorCheck(uint8_t *str)
{
	uint16_t x = 0;
	char * pstr = strstr((char *)str,"[");

	if (pstr)
	{
		for(uint16_t i = 0;i<MaxPayloadSize;i++)
		{ if(*pstr == 0x0A)  { pstr++; }  if(*pstr == 0x20)  { pstr++; } else {  Fdata[x] = *pstr++; x++; } }
	}
	//printf("<----'%s'---->\n",Fdata);
	return 0;
}

/****************************************************************************************************************************************/
/************************************************ Parse Vending Price Data Transfer *****************************************************/
/****************************************************************************************************************************************/

//static int CopyJsonDataString(const char *src, char *out)
//{
//    const char *p = strstr(src, "\"data\"");
//    if(!p) return 0;
//
//    p = strchr(p, ':');
//    if(!p) return 0;
//    p++;
//
//    while(*p == ' ') p++;
//    if(*p != '\"') return 0;
//    p++;   // skip opening quote
//
//    const char *e = p;
//    while(*e)
//    {
//        if(*e == '\"' && *(e - 1) != '\\')
//            break;
//        e++;
//    }
//
//    if(!*e) return 0;
//
//    size_t len = e - p;
//    strncpy(out, p, len);
//    out[len] = '\0';
//
//    return 1;
//}
//
//
//
//static uint32_t CopyJsonInt(char *src, char *key)
//{
//    char *p = strstr(src, key);
//    if(!p) return 0;
//
//    p = strchr(p, ':');
//    if(!p) return 0;
//
//    return (uint32_t)atoi(p + 1);
//}
//
//static float CopyJsonFloat(char *src, char *key)
//{
//    char *p = strstr(src, key);
//    if(!p) return 0.0f;
//
//    p = strchr(p, ':');
//    if(!p) return 0.0f;
//
//    return (float)atof(p + 1);
//}
//
//static void JsonUnescape(char *s)
//{
//    char *r = s;
//    char *w = s;
//
//    while (*r)
//    {
//        if (*r == '\\' && *(r + 1))
//            r++;
//        *w++ = *r++;
//    }
//    *w = '\0';
//}
//
//
//static int CopyJsonString(const char *src, const char *key, char *out)
//{
//    const char *p = strstr(src, key);
//    if(!p) return 0;
//
//    p = strchr(p, ':');
//    if(!p) return 0;
//    p++;
//
//    while(*p == ' ' || *p == '\"') p++;
//
//    const char *e = strchr(p, '\"');
//    if(!e) return 0;
//
//    size_t len = e - p;
//    strncpy(out, p, len);
//    out[len] = '\0';
//
//    return 1;
//}
//
//
//
//void ParseUpdateVendingPrice(char *jsonstr, WebSock *wsPack)
//{
//    char dataStr[256] = {0};
//
//    if(!strstr(jsonstr, "\"DataTransfer\"")) goto REJECT;
//    if(!strstr(jsonstr, "\"vendorId\":\"Blink\"")) goto REJECT;
//    if(!strstr(jsonstr, "\"messageId\":\"UpdateVendingPrice\"")) goto REJECT;
//
//    /* Extract & unescape data */
//    if(!CopyJsonDataString(jsonstr, dataStr)) goto REJECT;
//    JsonUnescape(dataStr);
//
//    /* Clear old values */
//    memset(&ChrgConfig, 0, sizeof(ChrgConfig));
//
//    /* Parse values */
//    CopyJsonString(dataStr, "\"type\"", ChrgConfig.Type);
//    ChrgConfig.PREP        = CopyJsonInt  (dataStr, "\"PREP\"");
//    ChrgConfig.VPM         = CopyJsonFloat(dataStr, "\"VPM\"");
//    ChrgConfig.SessionCost = CopyJsonFloat(dataStr, "\"CONST\"");
//    ChrgConfig.ParkingCost = CopyJsonFloat(dataStr, "\"OPM\"");
//    ChrgConfig.GPM         = CopyJsonInt  (dataStr, "\"GPM\"");
//    ChrgConfig.MOF         = CopyJsonFloat(dataStr, "\"MOF\"");
//
//    /* DEBUG */
//    printf("\r\n--- VENDING PRICE UPDATE ---\r\n");
//    printf("Type  : %s\r\n", ChrgConfig.Type);
//    printf("PREP  : %lu\r\n", ChrgConfig.PREP);
//    printf("VPM   : %.2f\r\n", ChrgConfig.VPM);
//    printf("CONST : %.2f\r\n", ChrgConfig.SessionCost);
//    printf("OPM   : %.2f\r\n", ChrgConfig.ParkingCost);
//    printf("GPM   : %u\r\n", ChrgConfig.GPM);
//    printf("MOF   : %.2f\r\n", ChrgConfig.MOF);
//
//  /*  SaveConfiguration();*/
//    SendResponse(wsPack, Accepted);
//    return;
//
//REJECT:
//    SendResponse(wsPack, Rejected);
//}




/*---------------------------------------------------------------------------------------------------------*/
// Server Command Check Recived From Server indicated by [2,\" in the received string
/*---------------------------------------------------------------------------------------------------------*/
void ServerMsgCommand(WebSock * wsPack)
{
	if(wsPack->Connid == 0)
	{
		char * pstr = strstr((char *)wsPack->payload,"[2,\"");
		if((pstr) && (PrimServer.Status !=  Rejected))
		{
			char * npstr = strstr(pstr+4,"\"");
			if(npstr)
			{
				npstr[0] = 0; sprintf(wsPack->Servmsgid,"%.63s",pstr+4);
				/*---------------------------------------------------------------------------------------------------------*/
				if(strstr(npstr+1,"RemoteStartTransaction")){         /*Remote Start Transaction Command Implemented*/
					ParseRemoteStartTransaction(npstr+1,wsPack);
				}
				/*---------------------------------------------------------------------------------------------------------*/
				else if(strstr(npstr+1,"RemoteStopTransaction")){     /*Remote Stop Transaction Command Implemented*/
					ParseRemoteStopTransaction(npstr+1,wsPack);
				}
				/*---------------------------------------------------------------------------------------------------------*/
				else if(strstr(npstr+1,"GetConfiguration")){          /*GetConfiguration Command Implemented*/
					ParseGetConfiguration(npstr+1,wsPack);
				}
				/*---------------------------------------------------------------------------------------------------------*/
				else if(strstr(npstr+1,"ChangeConfiguration")){       /*ChangeConfiguration Command Implemented*/
					ParseChangeConfiguration(npstr+1,wsPack);
				}
				/*---------------------------------------------------------------------------------------------------------*/
				else if(strstr(npstr+1,"ChangeAvailability")){        /*ChangeAvailability Command Implemented*/
					ParseChangeAvailability(npstr+1,wsPack);
				}
				/*---------------------------------------------------------------------------------------------------------*/
				else if(strstr(npstr+1,"SetChargingProfile")){        /*SetChargingProfile  Implementation pending*/
					ParseSetChargingProfile(npstr+1,wsPack);
				}
				/*---------------------------------------------------------------------------------------------------------*/
				else if(strstr(npstr+1,"UpdateFirmware")){            /*Update Firmware Message Command Implemented*/
					ParseUpdateFirmware(npstr+1,wsPack);
				}
				/*---------------------------------------------------------------------------------------------------------*/
				else if(strstr(npstr+1,"TriggerMessage")){            /*Trigger Message Command Implemented*/
					ParseTriggerMessage(npstr+1,wsPack);
				}
				/*---------------------------------------------------------------------------------------------------------*/
				else if(strstr(npstr+1,"Reset")){                     /*Reset Message Command Implemented*/
					ParseResetMessage(npstr+1,wsPack);
				}
				/*---------------------------------------------------------------------------------------------------------*/
				else if(strstr(npstr+1,"ClearChargingProfile")){      /*Clear Profile Message Command Implemented*/
					ParseClearProfileMessage(npstr+1,wsPack);
				}
				/*---------------------------------------------------------------------------------------------------------*/
				else if(strstr(npstr+1,"GetCompositeSchedule")){      /*Get Composite Message Command Implementation Pending*/
					//ParseGetCompositeMessage(npstr+1,wsPack);
				}
				/*---------------------------------------------------------------------------------------------------------*/
				else if(strstr(npstr+1,"SendLocalList")){             /*Send Local List Message Command Implementation Pending*/
					ParseSendLocalListMessage(npstr+1,wsPack);
				}
				/*---------------------------------------------------------------------------------------------------------*/
				else if(strstr(npstr+1,"GetLocalListVersion")){       /*Get Local List Version Command Implementation Pending*/
					ParseGetLocalListVersionMessage(npstr+1,wsPack);
				}
				/*---------------------------------------------------------------------------------------------------------*/
				else if(strstr(npstr+1,"ClearCache")){                /*Clear Cache List Command Implemented*/
					ParseClearCacheMessage(npstr+1,wsPack);
				}
				/*---------------------------------------------------------------------------------------------------------*/
				else if(strstr(npstr+1,"GetDiagnostics")){            /*Get-Diagnostics Command Implementation Pending*/
					ParseGetDiagnosticsMessage(npstr+1,wsPack);
				}
				/*---------------------------------------------------------------------------------------------------------*/
				else if(strstr(npstr+1,"DataTransfer")){              /*Data Transfer Command Implementation Pending*/
					//ParseDataTransferMessage(npstr+1,wsPack);
				    /* DataTransfer command */
				    //#=========================================================#//
					if(strstr(npstr+1,"\"messageId\":\"UpdateVendingPrice\""))
				    {
				        /*ParseUpdateVendingPrice(npstr+1, wsPack);*/
				    }
				    else
				    {
				        /* Unknown DataTransfer */
				        SendResponse(wsPack, Rejected);
				    }
				}
				/*---------------------------------------------------------------------------------------------------------*/
				else { SendResponse(wsPack,Rejected); }         //ResponseNotsupported(wsPack);
			}
		}
	}
	/*---------------------------------------------------------------------------------------------------------*/
//	else if(wsPack->Connid == 1)
//	{
//		char * pstr = strstr((char *)wsPack->payload,"[2,\"");
//		if((pstr) && (SecServer.Status !=  Rejected))
//		{
//			char * npstr = strstr(pstr+4,"\"");
//			if(npstr)
//			{
//				npstr[0] = 0; sprintf(wsPack->Servmsgid,"%.63s",pstr+4);
//				/*---------------------------------------------------------------------------------------------------------*/
//				if(strstr(npstr+1,"GetConfiguration")){               /*GetConfiguration Command Implemented*/
//					//ParseSecServerGetConfiguration(npstr+1,wsPack);
//				}
//				/*---------------------------------------------------------------------------------------------------------*/
//				else if(strstr(npstr+1,"ChangeConfiguration")){       /*Accepted, Implementation pending*/
//					//ParseSecServerChangeConfiguration(npstr+1,wsPack);
//				}
//				/*---------------------------------------------------------------------------------------------------------*/
//				else if(strstr(npstr+1,"TriggerMessage")){            /*Trigger Message Command Implemented*/
//					//ParseTriggerMessageSecServer(npstr+1,wsPack);
//				}
//				/*---------------------------------------------------------------------------------------------------------*/
//				else if(strstr(npstr+1,"UpdateFirmware")){            /*Update Firmware Message Command Implemented*/
//					//ParseUpdateFirmware(npstr+1,wsPack);
//				}
//				/*---------------------------------------------------------------------------------------------------------*/
//				else if(strstr(npstr+1,"Reset")){                     /*Reset Message Command Implemented*/
//					//ParseResetMessage(npstr+1,wsPack);
//				}
//				/*---------------------------------------------------------------------------------------------------------*/
//				else if(strstr(npstr+1,"ChangeAvailability")){         /*ChangeAvailability Message Command Implemented*/
//				//	ParseChangeAvailability(npstr+1,wsPack);
//				}
//				/*---------------------------------------------------------------------------------------------------------*/
//				else if(strstr(npstr+1,"GetDiagnostics")){            /*Get-Diagnostics Command Implementation Pending*/
//					ParseGetDiagnosticsMessage(npstr+1,wsPack);
//				}
//			    /*---------------------------------------------------------------------------------------------------------*/
////			    if(strstr(npstr+1,"RemoteStartTransaction")){         /*Remote Start Transaction Command Implemented*/
////				ParseRemoteStartTransaction(npstr+1,wsPack);
////			    }
////			    /*---------------------------------------------------------------------------------------------------------*/
////			    else if(strstr(npstr+1,"RemoteStopTransaction")){     /*Remote Stop Transaction Command Implemented*/
////				ParseRemoteStopTransaction(npstr+1,wsPack);
////			    }
////				/*---------------------------------------------------------------------------------------------------------*/
////				else if(strstr(npstr+1,"SetChargingProfile")){         /*Accepted, Implementation pending*/
////					ParseSetChargingProfile(npstr+1,wsPack);
////				}
//				/*---------------------------------------------------------------------------------------------------------*/
////				else if(strstr(npstr+1,"ClearChargingProfile")){       /*Clear Profile Message Command Implemented*/
////					ParseClearProfileMessage(npstr+1,wsPack);
////				}
////				/*---------------------------------------------------------------------------------------------------------*/
////				else if(strstr(npstr+1,"GetCompositeSchedule")){       /*Get Composite Message Command Implementation Pending*/
////					ParseGetCompositeMessage(npstr+1,wsPack);
////				}
////				/*---------------------------------------------------------------------------------------------------------*/
////				else if(strstr(npstr+1,"SendLocalList")){              /*Send Local List Message Command Implementation Pending*/
////					ParseSendLocalListMessage(npstr+1,wsPack);
////				}
////				/*---------------------------------------------------------------------------------------------------------*/
////				else if(strstr(npstr+1,"GetLocalListVersion")){        /*Get Local List Version Command Implementation Pending*/
////					ParseGetLocalListVersionMessage(npstr+1,wsPack);
////				}
////				/*---------------------------------------------------------------------------------------------------------*/
////				else if(strstr(npstr+1,"ClearCache")){                 /*Get Local List Version Command Implementation Pending*/
////					ParseClearCacheMessage(npstr+1,wsPack);
////				}
//				/*---------------------------------------------------------------------------------------------------------*/
//				else {
//					//SendResponse(wsPack,NotSupported); //ResponseNotsupported(wsPack);
//				}
//			}
//		}
//	}

}

/*---------------------------------------------------------------------------------------------------------*/
 /*OCPP Response Sent by Server indicated by [3" in the received string*/
/*---------------------------------------------------------------------------------------------------------*/
void OcppServerResponse(WebSock * wsPack)
{
	if(wsPack->Connid == 0)
	{
		if(strstr((char *)wsPack->payload,"[3")) /*Response Msg*/
		{
			/*****************************************************/
		    char *normalized = (char*)malloc(wsPack->plength);
		    if(normalized != NULL)
		    {
		        memset(normalized, 0, wsPack->plength);
		        NormalizeOcppResponse((char *)wsPack->payload, normalized);
		        strcpy((char *)wsPack->payload, normalized);
		        wsPack->plength = strlen((char *)wsPack->payload);
		        free(normalized);
		    }
		    /*****************************************************/

			if (Ocppdebug) { printf("<--- Server ID = %d, Response Msg : '%s' --->\r\n",wsPack->Connid,(char *)&wsPack->payload); }
			DefaultMessageTimer = 0;  // Clear Default Message Timer
			UpdateLogInSDCard((char *)wsPack->payload);
			/*---------------------------------------------------------------------------------------------------------*/
			if(PrimServer.ServerState == BootNotif) { BootNofiResponse(wsPack);  }
			/*---------------------------------------------------------------------------------------------------------*/
			else if(PrimServer.ServerState == Ocpplinkup)
			{
				if(MsgResponseId == StatusNRsp){ if(StatusNofiResponse(StatusNRsp,wsPack)) { MsgResponseId = 0; UpdateLogFile("Status Response Connector 0"); }  }
				else if(MsgResponseId == Status1Rsp){ if(StatusNofiResponse(Status1Rsp,wsPack)) { MsgResponseId = 0; UpdateLogFile("Status Response Connector 1"); }  }
				//else if(MsgResponseId == Status2Rsp){ if(StatusNofiResponse(Status2Rsp,wsPack)) { MsgResponseId = 0; UpdateLogFile("Status Response Connector 2"); }  }
				else if(MsgResponseId == HEARTBEAT){ if (HearbeatResponse(wsPack)) { MsgResponseId = 0;  UpdateLogFile("Heart-beat Response "); } }
				else if(MsgResponseId == AUTHORIZE1){ AuthorizeResponse(&Conn1OcppSes,&Chrg1State,wsPack); UpdateLogFile("RFID 1 Authorization Response "); }
				//else if(MsgResponseId == AUTHORIZE2){ AuthorizeResponse(&Conn2OcppSes,&Chrg2State,wsPack); UpdateLogFile("RFID 2 Authorization Response ");  }
				else if(MsgResponseId == START_TRANS1){ StartTransactionResponse(&Conn1OcppSes,&Chrg1State,wsPack); UpdateLogFile("Connector 1 Start Transaction Response ");  }
				//else if(MsgResponseId == START_TRANS2){ StartTransactionResponse(&Conn2OcppSes,&Chrg2State,wsPack); UpdateLogFile("Connector 2 Start Transaction Response "); }
				else if(MsgResponseId == STOP_TRANS1){  StopTransactionResponse(&Conn1OcppSes,&Chrg1State,wsPack); UpdateLogFile("Connector 1 Stop Transaction Response "); }
				//else if(MsgResponseId == STOP_TRANS2){  StopTransactionResponse(&Conn2OcppSes,&Chrg2State,wsPack); UpdateLogFile("Connector 2 Stop Transaction Response "); }
				else if(MsgResponseId == METER_VALUE1){ if(MeterValueResponse(wsPack)) { MsgResponseId = 0;} UpdateLogFile("Connector 1 MeterValue Message Response "); }
				//else if(MsgResponseId == METER_VALUE2){ if(MeterValueResponse(wsPack)) { MsgResponseId = 0;} UpdateLogFile("Connector 2 MeterValue Message Response "); }
				else if(MsgResponseId == FirmStatusRsp){ if(StatusNofiResponse(FirmStatusRsp,wsPack)) { MsgResponseId = 0; UpdateLogFile("Firmware Status Response "); }  }
				else if(MsgResponseId == DiagnosStatusRsp){ if(StatusNofiResponse(DiagnosStatusRsp,wsPack)) { MsgResponseId = 0; UpdateLogFile("Diagnostics Status Response "); }  }
				else if(MsgResponseId == ClockAliMeterValue1){ if(MeterValueResponse(wsPack)) { MsgResponseId = 0; Conn1OcppSes.OcppFlags &= ~ClockAlignedM1Flag; UpdateLogFile("Clock Aligned Meter-1 Value Status Response "); } }
				//else if(MsgResponseId == ClockAliMeterValue2){ if(MeterValueResponse(wsPack)) { MsgResponseId = 0; Conn2OcppSes.OcppFlags &= ~ClockAlignedM2Flag; UpdateLogFile("Clock Aligned Meter-2 Value Status Response "); } }
				else if(MsgResponseId == NotifiEventRsp_1){ if(StatusNofiResponse(NotifiEventRsp_1,wsPack)) { MsgResponseId = 0; UpdateLogFile("NotifyEventRsp CH 1"); }  }
				//else if(MsgResponseId == NotifiEventRsp_2){ if(StatusNofiResponse(NotifiEventRsp_2,wsPack)) { MsgResponseId = 0; UpdateLogFile("NotifyEventRsp CH 2"); }  }
			}
			/*---------------------------------------------------------------------------------------------------------*/
			if ((PrimServer.Status ==  Pending)||(PrimServer.Status ==  Rejected)) {  }
			else { PrimServer.ResponseTout = 0; }
		}
		else if(strstr((char *)wsPack->payload,"[4")) /*Response*/
		{
			if(Ocppdebug)
			{  printf("<--- Server ID = %d, Msg Error : '%s' --->\r\n",wsPack->Connid,(char *)&wsPack->payload);  }
			 UpdateLogInSDCard((char *)wsPack->payload);

			if(MsgResponseId == START_TRANS1){  ViolationResponseHandler(&Conn1OcppSes,&Chrg1State,wsPack); MsgResponseId = 0; }
			else if(MsgResponseId == STOP_TRANS1){  ViolationResponse(&Conn1OcppSes,&Chrg1State,wsPack); }
			else if(MsgResponseId == STOP_TRANS2){  ViolationResponse(&Conn2OcppSes,&Chrg2State,wsPack); }

			if (MsgResponseId == DiagnosStatusRsp) if(StatusNofiResponseNotSupported(DiagnosStatusRsp,wsPack)) { MsgResponseId = 0; }

			MsgResponseId = 0;
			PrimServer.ResponseTout = 0;
		}
		/*---------------------------------------------------------------------------------------------------------*/
		else if(strstr((char *)wsPack->payload,"[2"))    /*Server Command message*/
		{
			FrameErrorCheck((uint8_t *)&wsPack->payload);      /*Frame Error Check*/
			for(uint16_t i=0;i<MaxPayloadSize;i++) { wsPack->payload[i] = 0; wsPack->payload[i] = Fdata[i];  }
			if(Ocppdebug){ printf("<--- Server ID = %d, Request Msg : '%s' --->\r\n",wsPack->Connid,(char *)&wsPack->payload); }
			 UpdateLogInSDCard((char *)wsPack->payload);
			 ServerMsgCommand(wsPack);
		}
		/*---------------------------------------------------------------------------------------------------------*/
		else if(strstr((char *)wsPack->payload,"["))    /*Server Command message*/
		{
			FrameErrorCheck((uint8_t *)&wsPack->payload);      /*Frame Error Check*/
			for(uint16_t i=0;i<MaxPayloadSize;i++) { wsPack->payload[i] = 0; wsPack->payload[i] = Fdata[i];  }
			if(Ocppdebug){ printf("<--- Server ID = %d, Request Msg : '%s' --->\r\n",wsPack->Connid,(char *)&wsPack->payload); }
			 UpdateLogInSDCard((char *)wsPack->payload);
			 ServerMsgCommand(wsPack);
		}
		/*---------------------------------------------------------------------------------------------------------*/
		else
		{
			if(Ocppdebug){ printf("<--- Server ID = %d, Unknown Msg : '%s' --->\r\n",wsPack->Connid,(char *)&wsPack->payload);  }
			 UpdateLogInSDCard((char *)wsPack->payload);
		}
	}
	/*---------------------------------------------------------------------------------------------------------*/
	/*---------------------------------------------------------------------------------------------------------*/
	else if(wsPack->Connid == 1)
	{
		if(strstr((char *)wsPack->payload,"[3"))  /*Response Msg*/
		{
			if(Ocppdebug) {	printf("<--- Server ID = %d, Response Msg : '%s' --->\r\n",wsPack->Connid,(char *)&wsPack->payload);  }
			/*---------------------------------------------------------------------------------------------------------*/
			if(SecServer.ServerState == BootNotif){ /* SecServerBootNofiResponse(wsPack); */	}
			/*---------------------------------------------------------------------------------------------------------*/
			else if(SecServer.ServerState == Ocpplinkup)
			{
				if(MsgResponseIDSec == StatusNRsp)         { if(StatusNofiResponse(StatusNRsp,wsPack))         { MsgResponseIDSec = 0; } }
				if(MsgResponseIDSec == Status1Rsp)         { if(StatusNofiResponse(Status1Rsp,wsPack))         { MsgResponseIDSec = 0; } }
				if(MsgResponseIDSec == Status2Rsp)         { if(StatusNofiResponse(Status2Rsp,wsPack))         { MsgResponseIDSec = 0; } }
				else if(MsgResponseIDSec == FirmStatusRsp) { if(StatusNofiResponse(FirmStatusRsp,wsPack))      { MsgResponseIDSec = 0; } }
				else if(MsgResponseIDSec == DiagnosStatusRsp){ if(StatusNofiResponse(DiagnosStatusRsp,wsPack)) { MsgResponseIDSec = 0; } }
				else if(MsgResponseIDSec == HEARTBEAT){ if (HearbeatResponse(wsPack)) { MsgResponseIDSec = 0; } }
			}
			/*---------------------------------------------------------------------------------------------------------*/
			if ((SecServer.Status ==  Pending)||(PrimServer.Status ==  Rejected)) {  }
			else { SecServer.ResponseTout = 0; }
		}
		/*---------------------------------------------------------------------------------------------------------*/
		else if(strstr((char *)wsPack->payload,"[4"))  /*Response*/
		{
			if(Ocppdebug) { printf("<--- Server ID = %d, Msg Error : '%s' --->\r\n",wsPack->Connid,(char *)&wsPack->payload); }
			MsgResponseIDSec = 0;
			SecServer.ResponseTout = 0;
		}
		/*---------------------------------------------------------------------------------------------------------*/
		else if(strstr((char *)wsPack->payload,"[2"))    /*Server Command message*/
		{
			if(Ocppdebug){ printf("<--- Server ID = %d, Request Msg : '%s' --->\r\n",wsPack->Connid,(char *)&wsPack->payload); }
			ServerMsgCommand(wsPack);
		}
		/*---------------------------------------------------------------------------------------------------------*/
		else
		{
			if(Ocppdebug){ printf("<--- Server ID = %d, Unknown Msg : '%s' --->\r\n",wsPack->Connid,(char *)&wsPack->payload); }
		}
	}
}

/*<---------------------------------------------------------------------------------------------------------------------------------->*/
/*<---------------------------------------------------------------------------------------------------------------------------------->*/
/*<---------------------------------------------------------------------------------------------------------------------------------->*/
void Ocpp_COM_Task(void)
{
	/*---------------------------------------------------------------------------------------------------------*/
	if((GsmliveStatus.WsState & Socket1)||(Internetgatewaytype == WiFi))
	{
		if(PrimServer.ResponseTout == 0)
		{
			if(PrimServer.ServerState == BootNotif)
			{
				//GetNewFirmware("https://nikhancontrols.com/nchex/up/Shasta_80.hex");

				/*GetNewFirmwareFTP("ftp://dlpuser:rNrKYTX9g7z3RgJRmxWuGHbeu@ftp.dlptest.com/V0SH80V01_B.hex");*/
				SendBootNotification(&PrimWebSock);  /*Sending boot notification*/
				PrimServer.ResponseTout++;
			}
			/*<--------------------------------------------------------------->*/
			else if(PrimServer.ServerState == Ocpplinkup)
			{
				uint8_t nState = StatusCheck();

				if(nState == BoardStateChange){
					SendStatusNotification(&ChrgNState,&PrimWebSock); MsgResponseId = StatusNRsp;
					PrimServer.ResponseTout++; return;
				}

			    /*------------------------- Start Transaction -------------------------------------------------------------*/
				switch(ChrgConfig.FreeVendMode){

				case 0 :
					//# In AuthMode
					if((Conn1OcppSes.OcppFlags & StartTransFlag)&&(Conn1OcppSes.transactionId == 0)) {

						StartTransaction(&Conn1OcppSes,&Chrg1State,&PrimWebSock);
						MsgResponseId = START_TRANS1;
						PrimServer.ResponseTout++; return;
					}
					break;

				case 1:
                         //# Hard FreeVend Mode
					break;

				case 2:
					//# Soft Freevend Mode
					if((Chrg1State.ConnHFMState == HfStsStartTrans)&&(Conn1OcppSes.transactionId == 0)) {
						StartTransaction(&Conn1OcppSes,&Chrg1State,&PrimWebSock);
						Chrg1State.ConnHFMState = HfStsStartTransSent;
						MsgResponseId = START_TRANS1;
						PrimServer.ResponseTout++; return;
					}
					break;

				default:
					break;
				}

				/*------------------------- Stop Transaction --------------------------------------------------------------*/
				switch(ChrgConfig.FreeVendMode){

				case 0:
                      //# In Auth Mode
					if((Conn1OcppSes.OcppFlags & StopTransFlag)&&(Conn1OcppSes.transactionId)){
				    StopTransaction(&Conn1OcppSes,&Chrg1State,&PrimWebSock); MsgResponseId = STOP_TRANS1;
				    PrimServer.ResponseTout++; return;
				    }
                    break;

				case 1:
					//# Hard FreeVend Mode
                    break;

				case 2:
					//# Soft FreeVend Mode
					if((Chrg1State.ConnHFMState == HfStopTrans)&&(Conn1OcppSes.transactionId)){
				    StopTransaction(&Conn1OcppSes,&Chrg1State,&PrimWebSock);
				    MsgResponseId = STOP_TRANS1;
				    PrimServer.ResponseTout++; return;
				    Chrg1State.ConnHFMState = HfStsIdle;
					}

					break;

				default:
					break;
				}

				/*------------------------- Status Notification Check ----------------------------------------------------*/
				if(nState == Conn1StateChange){
					SendStatusNotification(&Chrg1State,&PrimWebSock); MsgResponseId = Status1Rsp;
					PrimServer.ResponseTout++; return;
				}
				if(nState == FirmwareStatusUpdate){
					SendFirmStatusNotification(&ChrgNState,&PrimWebSock); MsgResponseId = FirmStatusRsp;
					PrimServer.ResponseTout++; return;
				}
//		TODO	if(nState == DiagnosStatusUpdate){
//					SendDiagnosStatusNotification(&ChrgNState,&PrimWebSock);

				MsgResponseId = DiagnosStatusRsp;
//					PrimServer.ResponseTout++; return;
//				}
				/*------------------------- Authorize Request -------------------------------------------------------------*/
				if (Chrg1State.RfidTag[0])
				{
					if((Chrg1State.chargerstate == Charging) || (Chrg1State.chargerstate == SuspendedEV))
					{
						if(strstr(Conn1OcppSes.LocalRfid,Chrg1State.RfidTag))
						{
							memset(Chrg1State.RfidTag,0,sizeof(Chrg1State.RfidTag));    /*Clear RFID buffer*/
							Chrg1State.StateFlags |= STOPCHARGE;                        /*Set stop transaction flag*/
							Preparing_Flag = 0; // Stop Trans
							Conn1OcppSes.StopReason = Local;                            /*Set stop transaction reason*/
							PlayBuzzer(2);
							return;
						}
						else {
							printf("<--- RFID TAG Not Matched --->\r\n");
							UpdateLogFile("Connector 1 RFID TAG Not Matched\n");
							memset(Chrg1State.RfidTag,0,sizeof(Chrg1State.RfidTag));   /*Clear RFID buffer*/
							PlayBuzzer(3);
							return;
						}
					}
					/*---------------------------------------------------------------------------------------------------------*/
					else if ((ChrgConfig.Conn0Availability == SET) && (ChrgConfig.Conn1Availability == SET) && (Connector1.chargerstate != Faulted))
					{
						if (ChrgConfig.LocalAuthListEnabled == SET)
						{
							if(CheckLocalList((char *)Chrg1State.RfidTag))
							{
								sprintf(Conn1OcppSes.LocalRfid,"%s",Chrg1State.RfidTag);  /*Store RFID in local buffer*/
								Chrg1State.StateFlags |= STARTCHARGE;                     /*Set start transaction flag for CH1*/
							    Preparing_Flag = 1; // Start Trans

								memset(Chrg1State.RfidTag,0,sizeof(Chrg1State.RfidTag));  /*Clear RFID buffer*/
								PlayBuzzer(2);                                            /*Play buzzer one time*/
								PlugIn_Ch1_TimeOutFlag = SET;                             /*Start Connector timeout*/
								Timers.T_PlugIn_Ch1_TimeOut = ChrgConfig.ConnectionTimeOut + PlugInTimeAddUp;
								RFID1_Status =  Accepted;
								return;
							}
							else { printf("<---- CH1, RfId Not found in local list ---->\n"); }
						}
						/*---------------------------------------------------------------------------------------------------------*/
						if (ChrgConfig.AuthorizationCacheEnabled == SET)
						{
							if(CheckCashe((char *)Chrg1State.RfidTag))
							{
								sprintf(Conn1OcppSes.LocalRfid,"%s",Chrg1State.RfidTag);  /*Store RFID in local buffer*/
								Chrg1State.StateFlags |= STARTCHARGE;                     /*Set start transaction flag for CH1*/
								Preparing_Flag = 1; // Start Trans
								memset(Chrg1State.RfidTag,0,sizeof(Chrg1State.RfidTag));  /*Clear RFID buffer*/
								PlayBuzzer(2);                                            /*Play buzzer one time*/
								PlugIn_Ch1_TimeOutFlag = SET;                             /*Start Connector timeout*/
								Timers.T_PlugIn_Ch1_TimeOut = ChrgConfig.ConnectionTimeOut + PlugInTimeAddUp;
								RFID1_Status =  Accepted;
								return;
							}
							else
							{
								printf("<---- CH1, RfId Not found in cache list ---->\n");
								AuthorizeRequest(&Chrg1State,&PrimWebSock);
								MsgResponseId = AUTHORIZE1;
								PrimServer.ResponseTout++;
		//						PlugIn_Ch1_TimeOut = HAL_GetTick();                          /*Start Connector timeout*/
								return;
							}
						}
						/*---------------------------------------------------------------------------------------------------------*/
						else
						{
 							AuthorizeRequest(&Chrg1State,&PrimWebSock);
							MsgResponseId = AUTHORIZE1;
							PrimServer.ResponseTout++;
	//						PlugIn_Ch1_TimeOut = HAL_GetTick();                               /*Start Connector timeout*/
							return;
						}
					}
					else
					{
						RFID1_Status =  Invalid;
						PlayBuzzer(4);
						memset(Chrg1State.RfidTag,0,sizeof(Chrg1State.RfidTag));
						printf("<---- Check Connector 1 Availability ---->\n");
						UpdateLogFile("Check Connector 1 Availability\n");
					}
					/*---------------------------------------------------------------------------------------------------------*/
				}
				/*------------------------- METER VALUE Timer -------------------------------------------------------------*/
				if(Chrg1State.chargerstate == Charging)
				{
					if ((Conn1OcppSes.MeterTimer >= ChrgConfig.MeterValueSampleInterval) && (Conn1OcppSes.transactionId != 0))
					{
						Conn1OcppSes.MeterTimer = 0;
						SendMetervaluePacket(&Conn1OcppSes,&Chrg1State,&PrimWebSock,Periodic);
						PrimServer.ResponseTout++; return;
					}
				}
				else{ Conn1OcppSes.MeterTimer = 0; }
//				/*------------------------- Clock Aligned METER VALUE Timer -----------------------------------------------*/
//				if(Chrg1State.chargerstate == Charging)
//				{
//					if (Conn1OcppSes.OcppFlags & ClockAlignedM1Flag)
//					{
//						SendMetervaluePacket(&Conn1OcppSes,&Chrg1State,&PrimWebSock,Clock); MsgResponseId = ClockAliMeterValue1;
//						PrimServer.ResponseTout++; return;
//					}
//				}
				/*------------------------- Hear Beat Timer ---------------------------------------------------------------*/
				if(PrimServer.HartbeatTimer >= ChrgConfig.HeartbeatInterval) /*Send OCPP Heart beat*/
				{
					if(Chrg1State.chargerstate != Charging)
					{
						PrimServer.HartbeatTimer = 0;
						SendHeartBeat(&PrimWebSock); MsgResponseId = HEARTBEAT;
						PrimServer.ResponseTout++; return;
					}
					else { PrimServer.HartbeatTimer = 0; }
				}
				/*-------------------------- Trigger Message ---------------------------------------------------------------*/
				if (TriggerMsg & TrigM1_Value)
				{
					TriggerMsg &= ~TrigM1_Value;
					SendTriggerMetervaluePacket(&Conn1OcppSes, &Chrg1State, &PrimWebSock, Trigger); MsgResponseId = METER_VALUE1;
					PrimServer.ResponseTout++; return;
				}
				else if (TriggerMsg & TrigHeartBeat)
				{
					TriggerMsg &= ~TrigHeartBeat;
					SendHeartBeat(&PrimWebSock); MsgResponseId = HEARTBEAT;
					PrimServer.ResponseTout++; return;
				}
//				/*--------------------------------------------------------------------------------------------------------*/
//				else if(DefaultMessageTimer > EEPROMConfiguration.DefaultInterval)
//				{
//					printf("<--- Default Messages Interval = %u ---->",EEPROMConfiguration.DefaultInterval);
//					DefaultMessageTimer = 0;
//					Chrg1State.LastStatus = 0;
//					Chrg2State.LastStatus = 0;
//
//				}
//				/*--------------------------------------------------------------------------------------------------------*/
//				else if((Conn1OcppSes.OcppFlags & NotifyEventCH_1Flag) && (PrimWebSock.OcppPrt == Ocpp201))
//				{
//					NotifyEventRequest(&Chrg1State,&PrimWebSock);
//					MsgResponseId = NotifiEventRsp_1;
//					PrimServer.ResponseTout++; return;
//				}
//				/*---------------------------------------------------------------------------------------------------------*/
//
//				/*---------------------------------------------------------------------------------------------------------*/
			}
			else if(PrimServer.ServerState == OcpplinkupFailed){

				if(ChrgConfig.HeartbeatInterval >= PrimServer.interval){
					ChrgConfig.HeartbeatInterval = 0;
					PrimServer.ServerState = BootNotif;
				}

			}
		}
		if (PrimServer.ResponseTout >= ChrgConfig.TransactionMessageRetryInterval)
		{
			PrimServer.ResponseTout = 0;
		}
	}

//		/*---------------------------------------------------------------------------------------------------------*/
//		else if(PrimServer.ResponseTout >= PrimServer.interval)   /*Response time out after sending packet ->30 sec*/
//		{
//			PrimServer.ResponseTout = 0;
////			if(MsgResponseId == METER_VALUE1) { Conn1OcppSes.MeterTimer = ChrgConfig.Meter1Interval; PrimServer.ResponseTout = 0; }
//		}
//		/*---------------------------------------------------------------------------------------------------------*/
//		else if(PrimServer.ResponseTout >= 10)
//		{
//			if (MsgResponseId == StatusNRsp) {
//				PrimServer.ResponseTout = 0;
//			}
//		}
//		/*---------------------------------------------------------------------------------------------------------*/
//		else {
//
//		}
//		/*---------------------------------------------------------------------------------------------------------*/
//	}
//	/*---------------------------------------------------------------------------------------------------------*/
//	else
//	{
//		if (PrimServer.HartbeatTimer) { PrimServer.HartbeatTimer = 0; }
//		if (MsgResponseId == METER_VALUE1) { Conn1OcppSes.MeterTimer = ChrgConfig.Meter1Interval; PrimServer.ResponseTout = 0; }
//		//PrimServer.ServerState = BootNotif;      /*No need to send boot notification if connection lost.*/
//	}
	/*---------------------------------------------------------------------------------------------------------------------*/
	/*------------------------------------------------- Secondary Server----------------------------------------*/
	/*---------------------------------------------------------------------------------------------------------------------*/
	if(GsmliveStatus.WsState & Socket2)
	{
		if(SecServer.ResponseTout == 0)
		{
			if(SecServer.ServerState == BootNotif)
			{
				SendBootNotification(&SecWebSock);    /*Sending boot notification to secondary server*/
				SecServer.ResponseTout++;
			}
//			else if(SecServer.ServerState == Ocpplinkup)
//			{
//				uint8_t nState = StatusCheckSecServer();
//				/*------------------------- Status Notification Check ----------------------------------------------------*/
//				if(nState == BoardStateChange){
//					SendStatusNotification(&ChrgNStateSecSer,&SecWebSock); MsgResponseIDSec = StatusNRsp;
//					SecServer.ResponseTout++; return;
//				}
//				else if(nState == Conn1StateChange){
//					SendStatusNotification(&Chrg1StateSecSer,&SecWebSock); MsgResponseIDSec = Status1Rsp;
//					SecServer.ResponseTout++; return;
//				}
//				else if(nState == Conn2StateChange){
//					SendStatusNotification(&Chrg2StateSecSer,&SecWebSock); MsgResponseIDSec = Status2Rsp;
//					SecServer.ResponseTout++; return;
//				}
//				else if(nState == FirmwareStatusUpdate){
//					SendFirmStatusNotification(&ChrgNStateSecSer,&SecWebSock); MsgResponseIDSec = FirmStatusRsp;
//					SecServer.ResponseTout++; return;
//				}
//				else if(nState == DiagnosStatusUpdate){
//					SendDiagnosStatusNotification(&ChrgNState,&SecWebSock); MsgResponseIDSec = DiagnosStatusRsp;
//					SecServer.ResponseTout++; return;
//				}
//				/*------------------------- Hear Beat Timer ---------------------------------------------------------------*/
				else if (SecServer.HartbeatTimer >= SecServerHeartbeatInterval)
				{
					SecServer.HartbeatTimer = 0;
					SendHeartBeat(&SecWebSock); MsgResponseIDSec = HEARTBEAT;
					SecServer.ResponseTout++; return;
				}
//				/*-------------------------- Trigger Message ---------------------------------------------------------------*/
//				if (SecServerTriggerMsg & TrigM1_Value)
//				{
//					SecServerTriggerMsg &= ~TrigM1_Value;
//					SendTriggerMetervaluePacket(&Conn1OcppSes,&Chrg1State,&SecWebSock,Trigger); MsgResponseIDSec = METER_VALUE1;
//					SecServer.ResponseTout++; return;
//				}
//				else if (SecServerTriggerMsg & TrigM2_Value)
//				{
//					SecServerTriggerMsg &= ~TrigM2_Value;
//					SendTriggerMetervaluePacket(&Conn2OcppSes,&Chrg2State,&SecWebSock,Trigger); MsgResponseIDSec = METER_VALUE2;
//					SecServer.ResponseTout++; return;
//				}
//				else if (SecServerTriggerMsg & TrigHeartBeat)
//				{
//					SecServerTriggerMsg &= ~TrigHeartBeat;
//					SendHeartBeat(&SecWebSock); MsgResponseIDSec = HEARTBEAT;
//					SecServer.ResponseTout++; return;
//				}
			}
		else if(SecServer.ServerState == OcpplinkupFailed){

			if(ChrgConfig.HeartbeatInterval >= SecServer.interval){
				ChrgConfig.HeartbeatInterval = 0;
				SecServer.ServerState = BootNotif;
			}

		}
	}
//		else if(SecServer.ResponseTout >= SecServer.interval)
//		{
//			SecServer.ResponseTout = 0;
//		}
//	}
//	else
//	{
//		SecServer.HartbeatTimer = 0;
//	}
	/*---------------------------------------------------------------------------------------------------------*/
}
/****************************************************************************************************************************************/
/*************************************************** SendBootNotification ***************************************************************/
/****************************************************************************************************************************************/
void SendBootNotification(WebSock * wsPack)
{
	uint32_t rmask = 0; HAL_RNG_GenerateRandomNumber(&hrng, &rmask);
	wsPack->wsopcode = TEXT1;
	wsPack->maskKey = rmask;
	wsPack->pmask = MASK_SET;
	char *jsonstr = (char *)wsPack->payload;
	Connector1.fv[6] = 0;

//	uint8_t PBFVlen = sizeof((char *)Connector1.fv);
//	Connector1.fv[PBFVlen] = 0;
	/*---------------------------------------------------------------------------------------------------------*/
	HAL_RNG_GenerateRandomNumber(&hrng, &wsPack->Ocppmsgid);
	sprintf(jsonstr,"[2,\"%lu\",\"BootNotification\",{",(unsigned long)wsPack->Ocppmsgid);
	switch(wsPack->OcppPrt)	{
	case Ocpp16:
		sprintf(jsonstr+strlen(jsonstr),"\"chargePointModel\":\"%s\",",ChrgConfig.Model);
		sprintf(jsonstr+strlen(jsonstr),"\"chargePointSerialNumber\":\"%s\",",ChrgConfig.ChargePointID);
		sprintf(jsonstr+strlen(jsonstr),"\"chargePointVendor\":\"ZEMETRIC\",");
		if (Connector1.fv[0]){sprintf(jsonstr+strlen(jsonstr),"\"firmwareVersion\":\"%s\",",FirmwareVersion);}
		else { sprintf(jsonstr+strlen(jsonstr),"\"firmwareVersion\":\"%s\",",FirmwareVersion); }
		sprintf(jsonstr+strlen(jsonstr),"\"chargeBoxSerialNumber\":\"%s\",",ChrgConfig.SerialNumber);       /* 25 byte max*/
		sprintf(jsonstr+strlen(jsonstr),"\"iccid\":\"%s\",",GsmliveStatus.SimCCID);                         /* 20 byte max*/
		sprintf(jsonstr+strlen(jsonstr),"\"imsi\":\"%s\",",GsmliveStatus.IMSI);                             /* 20 byte max*/
		sprintf(jsonstr+strlen(jsonstr),"\"meterSerialNumber\":\"%u\",",1234);                  			/* 25 byte max*/
		sprintf(jsonstr+strlen(jsonstr),"\"meterType\":\"%s\"","AC");                                       /* 25 byte max*/
		break;

	case Ocpp201:
		sprintf(jsonstr+strlen(jsonstr),"\"reason\":\"PowerUp\",");
		sprintf(jsonstr+strlen(jsonstr),"\"chargingStation\":{");

		sprintf(jsonstr+strlen(jsonstr),"\"model\":\"%s\",",ChrgConfig.Model);
		sprintf(jsonstr+strlen(jsonstr),"\"serialNumber\":\"%s\",",ChrgConfig.ChargePointID);
		sprintf(jsonstr+strlen(jsonstr),"\"vendorName\":\"ZEMETRIC\",");
		if (Connector1.fv[0]){sprintf(jsonstr+strlen(jsonstr),"\"firmwareVersion\":\"%s/%s\",",FirmwareVersion,Connector1.fv);}
		else { sprintf(jsonstr+strlen(jsonstr),"\"firmwareVersion\":\"%s\"},",FirmwareVersion); }
		sprintf(jsonstr+strlen(jsonstr),"\"modem\":{");

		sprintf(jsonstr+strlen(jsonstr),"\"iccid\":\"%s\",",GsmliveStatus.SimCCID);                         /* 20 byte max*/
		sprintf(jsonstr+strlen(jsonstr),"\"imsi\":\"%s\"}}",GsmliveStatus.IMSI);                             /* 20 byte max*/
		break;

	default:
		printf("BootNotification: ERROR - Wrong OCPP Protocol Version");
	}

	sprintf(jsonstr+strlen(jsonstr),"}]");
	/*---------------------------------------------------------------------------------------------------------*/
	wsPack->plength = strlen(jsonstr); if(Ocppdebug){ printf("<--- %s --->\r\n",jsonstr); }
	/*---------------------------------------------------------------------------------------------------------*/
	if(QsendToWebSocket(wsPack)){ printf("<--- Boot Notification Sent --->\r\n");  }
}
/****************************************************************************************************************************************/
/************************************************ Send Status Notification **************************************************************/
/****************************************************************************************************************************************/
void SendStatusNotification(ChrgState *chst, WebSock * wsPack)
{
	uint32_t rmask = 0; HAL_RNG_GenerateRandomNumber(&hrng, &rmask);
	wsPack->wsopcode = TEXT1;
	wsPack->maskKey = rmask;
	wsPack->pmask = MASK_SET;
	char *jsonstr = (char *)wsPack->payload;
	HAL_Delay(20);
	RTC_DateTypeDef Date; RTC_TimeTypeDef Time;
	HAL_RTC_GetTime(&hrtc, &Time, RTC_FORMAT_BIN);
	HAL_RTC_GetDate(&hrtc, &Date, RTC_FORMAT_BIN);
//    memset(wsPack->Ocppmsgid)
	HAL_RNG_GenerateRandomNumber(&hrng, &wsPack->Ocppmsgid);

	sprintf(jsonstr,"[2,\"%lu\",\"StatusNotification\",{",(unsigned long)wsPack->Ocppmsgid);

	switch(wsPack->OcppPrt)	{
	case Ocpp16:

		sprintf(jsonstr+strlen(jsonstr),"\"connectorId\":%u,",chst->connectorid);

		if ((chst->chargerstate == Preparing)||(chst->chargerstate == Available))
		{
			chst->falutcode = NoError;
		}
		sprintf(jsonstr+strlen(jsonstr),"\"errorCode\":\"%s\",",GetErrorCodeStr(chst->falutcode));
		sprintf(jsonstr+strlen(jsonstr),"\"status\":\"%s\",",GetStatusStr(chst->chargerstate, wsPack->OcppPrt));
		sprintf(jsonstr+strlen(jsonstr),"\"timestamp\":\"20%02d-%02d-%02dT%02d:%02d:%02d.%04luZ\",",
				Date.Year,Date.Month,Date.Date, Time.Hours, Time.Minutes, Time.Seconds, Time.SubSeconds);
		sprintf(jsonstr+strlen(jsonstr),"\"vendorId\":\"ZEMETRIC\",");                                         /* 255 byte max*/

		/*---------------------------------------------------------------------------------------------------------*/
		if ((wsPack->Connid == 1) && (chst->falutcode != NoError))  // Secondary server
		{
			if(chst->falutcode == WeakSignal)
			{
				chst->VendorErrorCode = GSMWeakSignalStrength;
				sprintf(jsonstr+strlen(jsonstr),"\"vendorErrorCode\":\"%u\",",chst->VendorErrorCode);                          /* String 50 byte*/
				sprintf(jsonstr+strlen(jsonstr),"\"info\":\"LowSignal_%d\"",Low_CSQ); //GsmliveStatus.CSQlvl);
			}
			else if (chst->falutcode == CABLE_TAMPER_ALERT)
			{
				chst->VendorErrorCode = WireTampError;
				sprintf(jsonstr+strlen(jsonstr),"\"vendorErrorCode\":\"%u\",",chst->VendorErrorCode);                          /* String 50 byte*/
				sprintf(jsonstr+strlen(jsonstr),"\"info\":\"%s\"",GetVendorErrorCodeStr(chst->falutcode));
			}
			else if (chst->falutcode == DOOR_OPEN_ALERT)
			{
				chst->VendorErrorCode = OpenDoorError;
				sprintf(jsonstr+strlen(jsonstr),"\"vendorErrorCode\":\"%u\",",chst->VendorErrorCode);                          /* String 50 byte*/
				sprintf(jsonstr+strlen(jsonstr),"\"info\":\"%s\"",GetVendorErrorCodeStr(chst->falutcode));
			}
			else if (chst->falutcode != NoError)
			{
				sprintf(jsonstr+strlen(jsonstr),"\"vendorErrorCode\":\"%u\",",chst->VendorErrorCode);                          /* String 50 byte*/
				sprintf(jsonstr+strlen(jsonstr),"\"info\":\"%s\"",GetVendorErrorCodeStr(chst->falutcode));
			}
			else
			{
				sprintf(jsonstr+strlen(jsonstr),"\"vendorErrorCode\":\"%u\",",chst->VendorErrorCode);                          /* String 50 byte*/
				sprintf(jsonstr+strlen(jsonstr),"\"info\":\"%s\"","Null");
			}
		}
		/*---------------------------------------------------------------------------------------------------------*/
		else    // Primary server
		{

			if(chst->falutcode == WeakSignal)
			{
				chst->VendorErrorCode = GSMWeakSignalStrength;
				sprintf(jsonstr+strlen(jsonstr),"\"vendorErrorCode\":\"%u\",",chst->VendorErrorCode);                           /* String 50 byte*/
				sprintf(jsonstr+strlen(jsonstr),"\"info\":\"LowSignal_%d\"",Low_CSQ); //GsmliveStatus.CSQlvl);
			}
			else if (chst->falutcode == CABLE_TAMPER_ALERT)
			{
				sprintf(jsonstr+strlen(jsonstr),"\"vendorErrorCode\":\"%u\",",chst->VendorErrorCode);                          /* String 50 byte*/
				sprintf(jsonstr+strlen(jsonstr),"\"info\":\"%s\"",GetVendorErrorCodeStr(chst->falutcode));
			}
			else if (chst->falutcode == DOOR_OPEN_ALERT)
			{
				sprintf(jsonstr+strlen(jsonstr),"\"vendorErrorCode\":\"%u\",",chst->VendorErrorCode);                          /* String 50 byte*/
				sprintf(jsonstr+strlen(jsonstr),"\"info\":\"%s\"",GetVendorErrorCodeStr(chst->falutcode));
			}
			else if (chst->chargerstate == SuspendedEV)
			{
				sprintf(jsonstr+strlen(jsonstr),"\"vendorErrorCode\":\"%u\",",chst->VendorErrorCode);                           /* String 50 byte*/
				sprintf(jsonstr+strlen(jsonstr),"\"info\":\"%s\"","EVSideDisconnected");
			}
			else if(chst->VendorErrorCode != noError)
			{
				sprintf(jsonstr+strlen(jsonstr),"\"vendorErrorCode\":\"%u\",",chst->VendorErrorCode);                            /* String 50 byte*/
				sprintf(jsonstr+strlen(jsonstr),"\"info\":\"%s\"",GetVendorErrorCodeStr(chst->VendorErrorCode));
			}
			else if(chst->falutcode != NoError)
			{
				sprintf(jsonstr+strlen(jsonstr),"\"vendorErrorCode\":\"%u\",",chst->VendorErrorCode);                            /* String 50 byte*/
				sprintf(jsonstr+strlen(jsonstr),"\"info\":\"%s\"",GetVendorErrorCodeStr(chst->VendorErrorCode));
			}
			else
			{
				if (chst->connectorid == 0)
				{
					sprintf(jsonstr+strlen(jsonstr),"\"info\":\"CSQ%u\"",GsmliveStatus.CSQlvl);
				}
				else
				{
					sprintf(jsonstr+strlen(jsonstr),"\"vendorErrorCode\":\"%u\",",chst->VendorErrorCode);                            /* String 50 byte*/
					sprintf(jsonstr+strlen(jsonstr),"\"info\":\"%s\"","Null");
				}
			}
		}
		break;

	case Ocpp201:

		sprintf(jsonstr+strlen(jsonstr),"\"connectorId\":%u,",chst->connectorid);
		 sprintf(jsonstr + strlen(jsonstr), "\"evseId\": %d,", chst->connectorid);   // todo
		sprintf(jsonstr+strlen(jsonstr),"\"connectorStatus\":\"%s\",",GetStatusStr(chst->chargerstate, wsPack->OcppPrt));
		sprintf(jsonstr+strlen(jsonstr),"\"timestamp\":\"20%02d-%02d-%02dT%02d:%02d:%02d.%04luZ\"",
				Date.Year,Date.Month,Date.Date, Time.Hours, Time.Minutes, Time.Seconds, Time.SubSeconds);
		break;

	default:
		printf("StatusNotification: ERROR - Wrong OCPP Protocol Version\n");
	}
	/*---------------------------------------------------------------------------------------------------------*/
	sprintf(jsonstr+strlen(jsonstr),"}]");
	chst->falutcode = noError;
	chst->falutcode = noError;
	/*---------------------------------------------------------------------------------------------------------*/
	wsPack->plength = strlen(jsonstr); if(Ocppdebug){ printf("<--- %s --->\r\n",jsonstr); }
	/*---------------------------------------------------------------------------------------------------------*/
	if(QsendToWebSocket(wsPack)){ printf("<--- StatusNotification Sent --->\r\n");       UpdateLogInSDCard((char *)jsonstr);    }
}
//------------------------------------------------------------------------------------------------------------------------------------//
//------------------------------------------------------------------------------------------------------------------------------------//
void StartTransaction(OcppSession *ocs,ChrgState *chst, WebSock * wsPack)
{
	uint32_t rmask = 0; HAL_RNG_GenerateRandomNumber(&hrng, &rmask);
	wsPack->wsopcode = TEXT1;
	wsPack->maskKey = rmask;
	wsPack->pmask = MASK_SET;
	char *jsonstr = (char *)wsPack->payload;
	HAL_RNG_GenerateRandomNumber(&hrng, &wsPack->Ocppmsgid);
	RTC_DateTypeDef Date; RTC_TimeTypeDef Time;
	HAL_RTC_GetTime(&hrtc, &Time, RTC_FORMAT_BIN);
	HAL_RTC_GetDate(&hrtc, &Date, RTC_FORMAT_BIN);

	if(ChrgConfig.FreeVendMode == 2){strcpy(ocs->LocalRfid, "BLINKFIDTAG001");}

	if (ocs->LocalRfid[0] == 0)
	{
		/*if(chst->connectorid == 1) { sprintf(ocs->LocalRfid,"%lX",Idtag_list[0]);}
		else { sprintf(ocs->LocalRfid,"%lX",Idtag_list[1]); }
		*/
		if(chst->connectorid == 1) { sprintf(ocs->LocalRfid,"%s",chst->RfidTag);}
		else {sprintf(ocs->LocalRfid,"%s",chst->RfidTag); }
	}

	switch(wsPack->OcppPrt)
	{
	case Ocpp16:
		chst->connectorid = 1;
		sprintf(jsonstr,"[2,\"%lu\",\"StartTransaction\",{",(unsigned long)wsPack->Ocppmsgid);
		sprintf(jsonstr+strlen(jsonstr),"\"connectorId\":%u,",chst->connectorid);
		sprintf(jsonstr+strlen(jsonstr),"\"idTag\":\"%s\",",ocs->LocalRfid);
		sprintf(jsonstr+strlen(jsonstr),"\"meterStart\":%lu,",EvStatus.SessionTkwh);
		sprintf(jsonstr+strlen(jsonstr),"\"timestamp\":\"20%02d-%02d-%02dT%02d:%02d:%02d.%04luZ\"",
						Date.Year,Date.Month,Date.Date, Time.Hours, Time.Minutes, Time.Seconds, Time.SubSeconds);
		sprintf(jsonstr+strlen(jsonstr),"}]");
		break;
	case Ocpp201:
		sprintf(jsonstr,"[2,\"%lu\",\"TransactionEvent\",{",(unsigned long)wsPack->Ocppmsgid);
		sprintf(jsonstr+strlen(jsonstr), "\"eventType\":\"Started\",");
		sprintf(jsonstr+strlen(jsonstr), "\"timestamp\":\"20%02d-%02d-%02dT%02d:%02d:%02d.%04luZ\",",                    // required
				Date.Year,Date.Month,Date.Date, Time.Hours, Time.Minutes, Time.Seconds, Time.SubSeconds);
		sprintf(jsonstr+strlen(jsonstr), "\"triggerReason\":\"%s\",", enum_to_str(TriggerReasonEnum, TRIG_RSN_Authorized));    // todo required - fixing authorized as of now
		sprintf(jsonstr+strlen(jsonstr), "\"seqNo\":%d,", 1);                                                        // required - putting to 0 as of now
		//sprintf(jsonstr+strlen(jsonstr), "\"offline\":\"false\",");          // setting to false
		// sprintf(jsonstr+strlen(jsonstr), "\"numberOfPhasesUsed\":1,");       // optional
		// sprintf(jsonstr+strlen(jsonstr), "\"cableMaxCurrent\":80,");         // optional
		// sprintf(jsonstr+strlen(jsonstr), "\"reservationId\":1234,");         // optional
		sprintf(jsonstr+strlen(jsonstr), "\"transactionInfo\":{");
		sprintf(jsonstr+strlen(jsonstr), "\"transactionId\":\"%s\"},","123456789");                                     // required
		// sprintf(jsonstr+strlen(jsonstr), "\"chargingState\":\"%s\",",enum_to_str(ChargingStateEnum, ChargingStateEnumType));		// optional
		// sprintf(jsonstr+strlen(jsonstr), "\"timeSpentCharging\":0,");
		// sprintf(jsonstr+strlen(jsonstr), "\"stoppedReason\":\"DUMMY\",");
		// sprintf(jsonstr+strlen(jsonstr), "\"remoteStartId\":0},");
		sprintf(jsonstr+strlen(jsonstr), "\"idToken\":{");
		sprintf(jsonstr+strlen(jsonstr), "\"idToken\":\"%s\",", ocs->LocalRfid);                                        // required
		sprintf(jsonstr+strlen(jsonstr), "\"type\":\"ISO14443\"");                                                      // required - hard coding right now
		// sprintf(jsonstr+strlen(jsonstr), "\"additionalInfo\":{");
		// sprintf(jsonstr+strlen(jsonstr), "\"additionalIdToken\":\"DUMMY\",");
		//sprintf(jsonstr+strlen(jsonstr), "\"type\":\"DUMMY\"}");
		sprintf(jsonstr+strlen(jsonstr), "},\"evse\":{");
		sprintf(jsonstr+strlen(jsonstr), "\"id\":%d,",chst->connectorid);                                                // required
		sprintf(jsonstr+strlen(jsonstr), "\"connectorId\":1},");
		sprintf(jsonstr+strlen(jsonstr), "\"meterValue\":[{");
		sprintf(jsonstr+strlen(jsonstr), "\"timestamp\":\"20%02d-%02d-%02dT%02d:%02d:%02d.%04luZ\",",                    // required
				Date.Year,Date.Month,Date.Date, Time.Hours, Time.Minutes, Time.Seconds, Time.SubSeconds);
		sprintf(jsonstr+strlen(jsonstr), "\"sampledValue\":[{");                                                          // required
		sprintf(jsonstr+strlen(jsonstr), "\"value\":%.2f",chst->meterdata);                                    // required
		// sprintf(jsonstr+strlen(jsonstr), "\"context\":\"DUMMY\",");
		 sprintf(jsonstr+strlen(jsonstr), ",\"measurand\":\"Energy.Active.Import.Register\",");
		// sprintf(jsonstr+strlen(jsonstr), "\"phase\":\"DUMMY\",");
		// sprintf(jsonstr+strlen(jsonstr), "\"location\":\"DUMMY\",");
		// sprintf(jsonstr+strlen(jsonstr), "\"signedMeterValue\":{");
		// sprintf(jsonstr+strlen(jsonstr), "\"signedMeterData\":\"DUMMY\",");
		// sprintf(jsonstr+strlen(jsonstr), "\"signingMethod\":\"DUMMY\",");
		// sprintf(jsonstr+strlen(jsonstr), "\"encodingMethod\":\"DUMMY\",");
		// sprintf(jsonstr+strlen(jsonstr), "\"publicKey\":\"DUMMY\"},");
		sprintf(jsonstr+strlen(jsonstr), "\"unitOfMeasure\":{");
		sprintf(jsonstr+strlen(jsonstr), "\"unit\":\"Wh\",");                                                            // preset
		sprintf(jsonstr+strlen(jsonstr), "\"multiplier\":0}");
		sprintf(jsonstr+strlen(jsonstr), "}]}]}]");    // }}]}]
		break;
	default:
		printf("ERROR - Start Transaction Wrong OCPP Protocol Version Selected\n");
	}
	/*---------------------------------------------------------------------------------------------------------*/
	wsPack->plength = strlen(jsonstr); if(Ocppdebug){ printf("<--- %s --->\r\n",jsonstr); }
	/*---------------------------------------------------------------------------------------------------------*/
	if(QsendToWebSocket(wsPack)){ printf("<--- Connector %d Start Transaction Sent --->\r\n",chst->connectorid);   UpdateLogInSDCard((char *)jsonstr);  }
	/*---------------------------------------------------------------------------------------------------------*/
}
/****************************************************************************************************************************************/
/***************************************************** Stop Transaction *****************************************************************/
/****************************************************************************************************************************************/
void StopTransaction(OcppSession *ocs, ChrgState *chst, WebSock * wsPack)
{

	if(ChrgConfig.FreeVendMode == 2 && ocs->StopReason == 0){ ocs->StopReason = EVDisconnected;}
	if (ChrgNState.StateFlags & SOFTRESET) { ocs->StopReason = SoftReset; }
	if (ChrgNState.StateFlags & HARDRESET) { ocs->StopReason = HardReset; }

	uint32_t rmask = 0; HAL_RNG_GenerateRandomNumber(&hrng, &rmask);
	wsPack->wsopcode = TEXT1;
	wsPack->maskKey = rmask;
	wsPack->pmask = MASK_SET;
	char *jsonstr = (char *)wsPack->payload;
	HAL_RNG_GenerateRandomNumber(&hrng, &wsPack->Ocppmsgid);
	RTC_DateTypeDef Date; RTC_TimeTypeDef Time;
	HAL_RTC_GetTime(&hrtc, &Time, RTC_FORMAT_BIN);
	HAL_RTC_GetDate(&hrtc, &Date, RTC_FORMAT_BIN);
    uint32_t MeterStopValue = EvStatus.SessionTkwh*1000;

	if(ChrgConfig.FreeVendMode == 2){strcpy(ocs->LocalRfid, "BLINKFIDTAG001");}

	if(ocs->StopReason == 0) { ocs->StopReason = Local; }

	sprintf(jsonstr,"[2,\"%lu\",\"StopTransaction\",{",(unsigned long)wsPack->Ocppmsgid);
	sprintf(jsonstr+strlen(jsonstr),"\"transactionId\":%lu,",(unsigned long)ocs->transactionId);
	sprintf(jsonstr+strlen(jsonstr),"\"idTag\":\"%s\",",ocs->LocalRfid);
	sprintf(jsonstr+strlen(jsonstr),"\"reason\":\"%s\",",GetReasonStr(ocs->StopReason));
	sprintf(jsonstr+strlen(jsonstr),"\"meterStop\":%lu,",MeterStopValue);
	sprintf(jsonstr+strlen(jsonstr),"\"timestamp\":\"20%02d-%02d-%02dT%02d:%02d:%02d.%04luZ\",",
					Date.Year,Date.Month,Date.Date, Time.Hours, Time.Minutes, Time.Seconds, Time.SubSeconds);
	sprintf(jsonstr+strlen(jsonstr),"\"transactionData\":[{");

	sprintf(jsonstr+strlen(jsonstr),"\"timestamp\":\"20%02d-%02d-%02dT%02d:%02d:%02d.%04luZ\",",
					Date.Year,Date.Month,Date.Date, Time.Hours, Time.Minutes, Time.Seconds, Time.SubSeconds);

	sprintf(jsonstr+strlen(jsonstr),"\"sampledValue\":[{");

	sprintf(jsonstr+strlen(jsonstr),"\"value\":\"%lu\",\"context\":\"Transaction.End\","
			                         "\"format\":\"Raw\",\"measurand\":\"Energy.Active.Import.Register\","
									 "\"location\":\"Outlet\",\"unit\": \"Wh\"}]",EvStatus.TotalPowerConsumeWh/*chst->meterdata*/);

	sprintf(jsonstr+strlen(jsonstr),"}]}]");
	/*---------------------------------------------------------------------------------------------------------*/
	wsPack->plength = strlen(jsonstr); if(Ocppdebug){ printf("<--- %s --->\r\n",jsonstr); }
	/*---------------------------------------------------------------------------------------------------------*/
	if(QsendToWebSocket(wsPack)){ printf("<--- Connector %d Stop Transaction Sent --->\r\n",chst->connectorid);       UpdateLogInSDCard((char *)jsonstr);   }
	/*---------------------------------------------------------------------------------------------------------*/
}
/****************************************************************************************************************************************/
/*********************************************** Send FirmStatus Notification ***********************************************************/
/****************************************************************************************************************************************/
void SendFirmStatusNotification(ChrgState *chst, WebSock * wsPack)
{
/*	if(EEPROMConfiguration.OTAState == InstallationFailed && FirmwareInfo.FirmUpdateFlag == SET){
		chst->FirmwareState = InstallationFailed;
	}*/

	uint32_t rmask = 0; HAL_RNG_GenerateRandomNumber(&hrng, &rmask);
	wsPack->wsopcode = TEXT1;
	wsPack->maskKey = rmask;
	wsPack->pmask = MASK_SET;
	char *jsonstr = (char *)wsPack->payload;

	HAL_RNG_GenerateRandomNumber(&hrng, &wsPack->Ocppmsgid);
	sprintf(jsonstr,"[2,\"%lu\",\"FirmwareStatusNotification\",{",(unsigned long)wsPack->Ocppmsgid);
	sprintf(jsonstr+strlen(jsonstr),"\"status\":\"%s\"",GetFirmStatusStr(chst->FirmwareState));
	sprintf(jsonstr+strlen(jsonstr),"}]");
	/*---------------------------------------------------------------------------------------------------------*/
	wsPack->plength = strlen(jsonstr); if(Ocppdebug)  { printf("<--- %s --->\r\n",jsonstr); }
	/*---------------------------------------------------------------------------------------------------------*/
	if(QsendToWebSocket(wsPack))  {  printf("<--- Firmware Status Notification Sent --->\r\n");   UpdateLogInSDCard((char *)jsonstr); }
}
/****************************************************************************************************************************************/
/*********************************************************** Response  ******************************************************************/
/****************************************************************************************************************************************/
void SendResponse(WebSock * wsPack,uint8_t res)
{
	uint32_t rmask = 0; HAL_RNG_GenerateRandomNumber(&hrng, &rmask);
	wsPack->wsopcode = TEXT1;
	wsPack->maskKey = rmask;
	wsPack->pmask = MASK_SET;
	sprintf((char *)wsPack->payload, "[3,\"%s\",{\"status\":\"%s\"}]", wsPack->Servmsgid,GetStr(res));

	wsPack->plength = strlen((char *)wsPack->payload); if(Ocppdebug){ printf("<--- %s --->\r\n",(char *)wsPack->payload); }
	/*---------------------------------------------------------------------------------------------------------*/
	if(QsendToWebSocket(wsPack)){ printf("<--- %s Response Sent --->\r\n",GetStr(res));  }

	 UpdateLogInSDCard((char *)wsPack->payload);
	/*---------------------------------------------------------------------------------------------------------*/
}



/*<------------------------------------------------------------------------------------------------------------------------------------------------>*/
/*<------------------------------------------------------- Parse Message's ------------------------------------------------------------------------>*/
/*<------------------------------------------------------------------------------------------------------------------------------------------------>*/



/****************************************************************************************************************************************/
/************************************************ Parse RemoteStartTransaction **********************************************************/
/****************************************************************************************************************************************/
void ParseRemoteStartTransaction(char *jsonstr, WebSock * wsPack)
{
	uint8_t Res = 0;
	char * pstr = strstr(jsonstr,"connectorId");

	if ((pstr) && (ChrgConfig.Conn0Availability == 1) && (Connector1.chargerstate != Faulted))
	{
		pstr+=11;
		ChrgState *chst;
		OcppSession * ocs;
		uint8_t status = 0;

//		for(uint8_t i = 0; i<=4;i++)
//		{
//			if(*pstr == '1')
//			{
//				ocs = &Conn1OcppSes; chst = &Chrg1State; status = 1;
//				PlugIn_Ch1_TimeOut = HAL_GetTick(); break;
//			}
//			pstr++;
//		}
		/*---------------------------------------------------------------------------------------------------------*/
		if ((strstr(jsonstr,"connectorId\":1"))&&(ChrgConfig.Conn1Availability == SET))  {
			ocs = &Conn1OcppSes; chst = &Chrg1State; status = 1;
			PlugIn_Ch1_TimeOutFlag = SET;
			Timers.T_PlugIn_Ch1_TimeOut = ChrgConfig.ConnectionTimeOut + PlugInTimeAddUp;
		}


		/*<-------------------- In Shasta 80 There is only Connector 1 is used ------------------------>*/


		if ((strstr(jsonstr,"connectorId\":0"))&&(ChrgConfig.Conn0Availability == SET))
		{
			pstr = strstr(jsonstr,"idTag");
			if(pstr)
			{
				pstr+=7; pstr = strstr(pstr,"\"");
				if(pstr)
				{
					pstr++;
					char *etag = strstr(pstr,"\"");

					if(etag)
					{
						etag[0] = 0;
						if ((Chrg1State.chargerstate == Available)||(Chrg1State.chargerstate == Preparing))
						{
							sprintf(Conn1OcppSes.LocalRfid,"%.22s",pstr);
							Chrg1State.StateFlags |= STARTCHARGE;
							Preparing_Flag = 1; // Start Trans
							Chrg1State.RfidState = cardauthpass;
							Chrg1State.rfiddisplaytime = RFIDDISTIMEOUT;
							PlugIn_Ch1_TimeOutFlag = SET;
							Timers.T_PlugIn_Ch1_TimeOut = ChrgConfig.ConnectionTimeOut + 10;
							Res = 1;
						}
					}
				}
			}
		}

		/*---------------------------------------------------------------------------------------------------------*/
		if (((chst->chargerstate == Available)||(chst->chargerstate == Preparing)) && (status == 1))
		{
			pstr = strstr(jsonstr,"idTag");
			if(pstr)
			{
				pstr+=7; pstr = strstr(pstr,"\"");
				if(pstr)
				{
					pstr++;
					char *etag = strstr(pstr,"\"");

					if(etag)
					{
						etag[0] = 0;
						sprintf(ocs->LocalRfid,"%.22s",pstr);		//chst->RfidTag = itag;
						Chrg1State.RfidState = cardauthpass;
						Chrg1State.rfiddisplaytime = RFIDDISTIMEOUT;
						chst->StateFlags |= STARTCHARGE;			//ocs->OcppFlags |= StartTransFlag;
						Preparing_Flag = 1; // Start Trans
						Res = 1;
					}
				}
			}
		}
	}
	if(Res == 1) { SendResponse(wsPack,Accepted); }
	else{ SendResponse(wsPack,Rejected); }
}
/****************************************************************************************************************************************/
/************************************************* Parse Remote Stop Transaction ********************************************************/
/****************************************************************************************************************************************/
void ParseRemoteStopTransaction(char *jsonstr,WebSock * wsPack)
{
	char * trid = strstr(jsonstr,"transactionId");
	uint8_t ret = 0;
	if(trid)
	{
		trid+=15; unsigned long tid = 0;
		if(sscanf(trid,"%lu",&tid) == 1)
		{
			/*----------------------------------------------------------------------------------------------------*/
			if (Conn1OcppSes.transactionId == tid) {
				Conn1OcppSes.StopReason = Remote;
				Chrg1State.StateFlags |= STOPCHARGE;
				Preparing_Flag = 0; // Stop Trans
				Conn1OcppSes.MeterTimer = 0;
				ret = 1;
			}
			/*----------------------------------------------------------------------------------------------------*/
//			Conn1OcppSes.transactionId = tid;      /*for testing only*/
//			Conn1OcppSes.StopReason = Remote;      /*for testing only*/
//			Chrg1State.StateFlags |= STOPCHARGE;   /*for testing only*/
//			SendResponse(wsPack,Accepted);         /*for testing only*/
			/*----------------------------------------------------------------------------------------------------*/
		}
	}
	if(ret == 1) { SendResponse(wsPack,Accepted); }
	else{ SendResponse(wsPack,Rejected); }
}

/****************************************************************************************************************************************/
/************************************************* Parse Request Stop Transaction ********************************************************/
/****************************************************************************************************************************************/
void ParseRequestStopTransaction(char *jsonstr,WebSock * wsPack)
{
	char * trid = strstr(jsonstr,"transactionId");
	uint8_t ret = 0;
	if(trid)
	{
		trid+=16; unsigned long tid = 0;
		if(sscanf(trid,"%lu",&tid) == 1)
		{
			/*----------------------------------------------------------------------------------------------------*/
			if (Conn1OcppSes.transactionId == tid) {
				Conn1OcppSes.StopReason = Remote;
				Chrg1State.StateFlags |= STOPCHARGE;
				Preparing_Flag = 0; // Stop Trans
				Conn1OcppSes.MeterTimer = 0;
				ret = 1;
			}
		}
	}
	if(ret == 1) { SendResponse(wsPack,Accepted); }
	else{ SendResponse(wsPack,Rejected); }
}
/****************************************************************************************************************************************/
/***************************************************** ParseGetConfiguration ************************************************************/
/****************************************************************************************************************************************/
uint8_t ParseGetConfiguration(char *jsonstr, WebSock * wsPack)
{
	uint32_t rmask = 0; HAL_RNG_GenerateRandomNumber(&hrng, &rmask);
	wsPack->wsopcode = TEXT1;
	wsPack->maskKey = rmask;
	wsPack->pmask = MASK_SET;
	uint8_t get_key = 0;
	char *pstr = '\0';
	sprintf((char *)pstr,"%s",jsonstr);
	char *jstr = (char *)wsPack->payload;
	/*-----------------------------------------------------------------------------------------------------------------------------------*/

	sprintf(jstr,"[3,\"%s\",{\"configurationKey\":[",wsPack->Servmsgid);
	/*------------------------------------------------------------------------------------------------------------------------------------*/
	if(strstr(pstr,"HeartbeatInterval"))
	{
		sprintf(jstr+strlen(jstr),"{\"key\":\"HeartbeatInterval\",\"readonly\": false,\"value\":\"%u\"}",
				ChrgConfig.HeartbeatInterval);
		get_key++;
	}

	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if(strstr(pstr,"MeterValueSampleInterval"))
	{
		if (get_key != 0) {sprintf(jstr+strlen(jstr),",{\"key\":\"MeterValueSampleInterval\",\"readonly\":false,\"value\":\"%u\"}",ChrgConfig.MeterValueSampleInterval); }
		else {sprintf(jstr+strlen(jstr),"{\"key\":\"MeterValueSampleInterval\",\"readonly\":false,\"value\":\"%u\"}",ChrgConfig.MeterValueSampleInterval); }
		get_key++;
	}
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if(strstr(pstr,"PluginTimeout"))
	{
		if (get_key != 0) {sprintf(jstr+strlen(jstr),",{\"key\":\"PluginTimeout\",\"readonly\":false,\"value\":\"%u\"}",ChrgConfig.PluginTimeout); }
		else {sprintf(jstr+strlen(jstr),"{\"key\":\"PluginTimeout\",\"readonly\":false,\"value\":\"%u\"}",ChrgConfig.PluginTimeout); }
		get_key++;
	}
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if(strstr(pstr,"WireChkPeriod"))
	{
		if (get_key != 0) {sprintf(jstr+strlen(jstr),",{\"key\":\"WireChkPeriod\",\"readonly\":false,\"value\":\"%u\"}",ChrgConfig.WireChkPeriod); }
		else {sprintf(jstr+strlen(jstr),"{\"key\":\"WireChkPeriod\",\"readonly\":false,\"value\":\"%u\"}",ChrgConfig.WireChkPeriod); }
		get_key++;
	}

	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if(strstr(pstr,"MessageAttempts"))
	{
		if (get_key != 0) {sprintf(jstr+strlen(jstr),",{\"key\":\"TransactionMessageAttempts\",\"readonly\":false,\"value\":\"%u\"}",ChrgConfig.TransactionMessageAttempts); }
		else {sprintf(jstr+strlen(jstr),"{\"key\":\"TransactionMessageAttempts\",\"readonly\":false,\"value\":\"%u\"}",ChrgConfig.TransactionMessageAttempts); }
		get_key++;
	}
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if(strstr(pstr,"MessageRetryInterval"))
	{
		if (get_key != 0) { sprintf(jstr+strlen(jstr),",{\"key\":\"TransactionMessageRetryInterval\",\"readonly\":false,\"value\":\"%u\"}",
				ChrgConfig.TransactionMessageRetryInterval);}
		else { sprintf(jstr+strlen(jstr),"{\"key\":\"TransactionMessageRetryInterval\",\"readonly\":false,\"value\":\"%u\"}",
				ChrgConfig.TransactionMessageRetryInterval);}
		get_key++;
	}
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if(strstr(pstr,"ConnectionTimeOut"))
	{
		if (get_key != 0) { sprintf(jstr+strlen(jstr),",{\"key\":\"ConnectionTimeOut\",\"readonly\":false,\"value\":\"%u\"}",
				ChrgConfig.ConnectionTimeOut); }
		else { sprintf(jstr+strlen(jstr),"{\"key\":\"ConnectionTimeOut\",\"readonly\":false,\"value\":\"%u\"}",
				ChrgConfig.ConnectionTimeOut); }
		get_key++;
	}
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if(strstr(pstr,"StopTransactionOnInvalidId"))
	{
		if (get_key != 0) { sprintf(jstr+strlen(jstr),",{\"key\":\"StopTransactionOnInvalidId\",\"readonly\":false,\"value\":\"%s\"}",
				ChrgConfig.StopTransactionOnInvalidId ? "true":"false"); }
		else { sprintf(jstr+strlen(jstr),"{\"key\":\"StopTransactionOnInvalidId\",\"readonly\":false,\"value\":\"%s\"}",
				ChrgConfig.StopTransactionOnInvalidId ? "true":"false"); }
		get_key++;
	}
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if(strstr(pstr,"StopTransactionOnEVSideDisconnect"))
	{
		if (get_key != 0) { sprintf(jstr+strlen(jstr),",{\"key\":\"StopTransactionOnEVSideDisconnect\",\"readonly\":false,\"value\":\"%s\"}",
				ChrgConfig.StopTransactionOnEVSideDisconnect ? "true":"false"); }
		else { sprintf(jstr+strlen(jstr),"{\"key\":\"StopTransactionOnEVSideDisconnect\",\"readonly\":false,\"value\":\"%s\"}",
				ChrgConfig.StopTransactionOnEVSideDisconnect ? "true":"false"); }
		get_key++;
	}
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if(strstr(pstr,"ResetRetries"))
	{
		if (get_key != 0) { sprintf(jstr+strlen(jstr),",{\"key\":\"ResetRetries\",\"readonly\":false,\"value\":\"%u\"}",
				ChrgConfig.ResetRetries); }
		else { 	sprintf(jstr+strlen(jstr),"{\"key\":\"ResetRetries\",\"readonly\":false,\"value\":\"%u\"}",
				ChrgConfig.ResetRetries); }
		get_key++;
	}
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if(strstr(pstr,"LocalAuthListEnabled"))
	{
		if (get_key != 0) { sprintf(jsonstr+strlen(jsonstr),",{\"key\":\"LocalAuthListEnabled\",\"readonly\":false,\"value\":\"%s\"}",
				ChrgConfig.LocalAuthListEnabled ? "true":"false"); }
		else { sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"LocalAuthListEnabled\",\"readonly\":false,\"value\":\"%s\"}",
				ChrgConfig.LocalAuthListEnabled ? "true":"false"); }
		get_key++;
	}
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if(strstr(pstr,"AuthorizationCacheEnabled"))
	{
		if (get_key != 0) { sprintf(jsonstr+strlen(jsonstr),",{\"key\":\"AuthorizationCacheEnabled\",\"readonly\":false,\"value\":\"%s\"}",
				ChrgConfig.AuthorizationCacheEnabled ? "true":"false");  }
		else { 	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"AuthorizationCacheEnabled\",\"readonly\":false,\"value\":\"%s\"}",
				ChrgConfig.AuthorizationCacheEnabled ? "true":"false");  }
		get_key++;
	}
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if(strstr(pstr,"AllowOfflineTxForUnknownId"))
	{
		if (get_key != 0) { sprintf(jsonstr+strlen(jsonstr),",{\"key\":\"AllowOfflineTxForUnknownId\",\"readonly\":false,\"value\":\"%s\"}",
				ChrgConfig.AllowOfflineTxForUnknownId ? "true":"false");  }
		else { 	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"AllowOfflineTxForUnknownId\",\"readonly\":false,\"value\":\"%s\"}",
				ChrgConfig.AllowOfflineTxForUnknownId ? "true":"false");  }
		get_key++;
	}
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if(strstr(pstr,"LocalAuthorizeOffline"))
	{
		if (get_key != 0) { sprintf(jsonstr+strlen(jsonstr),",{\"key\":\"LocalAuthorizeOffline\",\"readonly\":false,\"value\":\"%s\"}",
				ChrgConfig.LocalAuthorizeOffline ? "true":"false");  }
		else { 	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"LocalAuthorizeOffline\",\"readonly\":false,\"value\":\"%s\"}",
				ChrgConfig.LocalAuthorizeOffline ? "true":"false");   }
		get_key++;
	}
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if(strstr(pstr,"LocalPreAuthorize"))
	{
		if (get_key != 0) { sprintf(jsonstr+strlen(jsonstr),",{\"key\":\"LocalPreAuthorize\",\"readonly\":false,\"value\":\"%s\"}",
				ChrgConfig.LocalPreAuthorize ? "true":"false");  }
		else { 	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"LocalPreAuthorize\",\"readonly\":false,\"value\":\"%s\"}",
				ChrgConfig.LocalPreAuthorize ? "true":"false");   }
		get_key++;
	}
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if(strstr(pstr,"ClockAlignedDataInterval"))
	{
		if (get_key != 0) { sprintf(jsonstr+strlen(jsonstr),",{\"key\":\"ClockAlignedDataInterval\",\"readonly\":false,\"value\":\"%u\"}",
				ChrgConfig.ClockAlignedDataInterval);  }
		else { sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"ClockAlignedDataInterval\",\"readonly\":false,\"value\":\"%u\"}",
				ChrgConfig.ClockAlignedDataInterval);  }
		get_key++;
	}
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if(strstr(pstr,"FUFT"))
	{
		if (get_key != 0) { sprintf(jsonstr+strlen(jsonstr),",{\"key\":\"FUFT\",\"readonly\":false,\"value\":\"%s\"}",
				FirmTest ? "true":"false");  }
		else { sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"FUFT\",\"readonly\":false,\"value\":\"%s\"}",
				FirmTest ? "true":"false");  }
		get_key++;
	}
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if(strstr(pstr,"InfoPage"))
	{
		if (get_key != 0) { sprintf(jsonstr+strlen(jsonstr),",{\"key\":\"InfoPage\",\"readonly\":false,\"value\":\"%u\"}",
				Chrg1State.InfopageSet);  }
		else { sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"InfoPage\",\"readonly\":false,\"value\":\"%u\"}",
				Chrg1State.InfopageSet);  }
		get_key++;
	}
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if (strstr(pstr, "HelplineNo"))
	{
	    if (get_key != 0){ sprintf(jstr + strlen(jstr),",{\"key\":\"HelplineNo\",\"readonly\":false,\"value\":\"%s\"}",
	    		ChrgConfig.HelplineNo);	    }
	    else
	    {	        sprintf(jstr + strlen(jstr),
	                "{\"key\":\"HelplineNo\",\"readonly\":false,\"value\":\"%s\"}",
					ChrgConfig.HelplineNo);}
	    get_key++;
	}
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if (strstr(pstr, "ChargingCost"))
	{
	    if (get_key != 0)
	    {
	        sprintf(jstr + strlen(jstr),
	                ",{\"key\":\"ChargingCost\",\"readonly\":false,\"value\":\"%.2f\"}",
	                ChrgConfig.ChargingCost);
	    }
	    else
	    {
	        sprintf(jstr + strlen(jstr),
	                "{\"key\":\"ChargingCost\",\"readonly\":false,\"value\":\"%.2f\"}",
	                ChrgConfig.ChargingCost);
	    }
	    get_key++;
	}
/*	-----------------------------------------------------------------------------------------------------------------------------------*/
	if (strstr(pstr, "ParkingCost"))
	{
	    if (get_key != 0)
	    {
	        sprintf(jstr + strlen(jstr),
	                ",{\"key\":\"ParkingCost\",\"readonly\":false,\"value\":\"%.2f\"}",
	                ChrgConfig.ParkingCost);
	    }
	    else
	    {
	        sprintf(jstr + strlen(jstr),
	                "{\"key\":\"ParkingCost\",\"readonly\":false,\"value\":\"%.2f\"}",
	                ChrgConfig.ParkingCost);
	    }
	    get_key++;
	}

	/*	-----------------------------------------------------------------------------------------------------------------------------------*/
		if (strstr(pstr, "SessionCost"))
		{
		    if (get_key != 0)
		    {
		        sprintf(jstr + strlen(jstr),
		                ",{\"key\":\"SessionCost\",\"readonly\":false,\"value\":\"%.2f\"}",
		                ChrgConfig.SessionCost);
		    }
		    else
		    {
		        sprintf(jstr + strlen(jstr),
		                "{\"key\":\"SessionCost\",\"readonly\":false,\"value\":\"%.2f\"}",
		                ChrgConfig.SessionCost);
		    }
		    get_key++;
		}
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
		if(strstr(pstr,"ParkingPaid"))
		{
			if (get_key != 0) { 	sprintf(jsonstr+strlen(jsonstr),",{\"key\":\"ParkingPaid\",\"readonly\":false,\"value\":\"%s\"}",
					ChrgConfig.ParkingPaid ? "true":"false");  }
			else { 	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"ParkingPaid\",\"readonly\":false,\"value\":\"%s\"}",
					ChrgConfig.ParkingPaid ? "true":"false");  }
			get_key++;
		}
		/*-----------------------------------------------------------------------------------------------------------------------------------*/
		if (strstr(pstr, "FirmwareKey"))
		{
		    if (get_key != 0)
		    {
		        sprintf(jstr + strlen(jstr),
		                ",{\"key\":\"FirmwareKey\",\"readonly\":false,\"value\":\"%lu\"}",
		                ChrgConfig.FirmwareKey);
		    }
		    else
		    {
		        sprintf(jstr + strlen(jstr),
		                "{\"key\":\"FirmwareKey\",\"readonly\":false,\"value\":\"%lu\"}",
		                ChrgConfig.FirmwareKey);
		    }
		    get_key++;
		}
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if(strstr(pstr,"FreeVend"))
	{
		if (get_key != 0) { 	sprintf(jsonstr+strlen(jsonstr),",{\"key\":\"FreeVendMode\",\"readonly\":false,\"value\":\"%s\"}",
				ChrgConfig.FreeVendMode ? "true":"false");  }
		else { 	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"FreeVendMode\",\"readonly\":false,\"value\":\"%s\"}",
				ChrgConfig.FreeVendMode ? "true":"false");  }
		get_key++;
	}
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if(strstr(pstr,"WireFault"))
	{
		if (get_key != 0) { 	sprintf(jsonstr+strlen(jsonstr),",{\"key\":\"WireFault\",\"readonly\":false,\"value\":\"%s\"}",
				EEPROMConfiguration.WireFault ? "true":"false");  }
		else { 	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"WireFault\",\"readonly\":false,\"value\":\"%s\"}",
				EEPROMConfiguration.WireFault ? "true":"false");  }
		get_key++;
	}
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if(strstr(pstr,"DoorFault"))
	{
		if (get_key != 0) { 	sprintf(jsonstr+strlen(jsonstr),",{\"key\":\"DoorFault\",\"readonly\":false,\"value\":\"%s\"}",
				EEPROMConfiguration.DoorFault ? "true":"false");  }
		else { 	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"DoorFault\",\"readonly\":false,\"value\":\"%s\"}",
				EEPROMConfiguration.DoorFault ? "true":"false");  }
		get_key++;
	}


	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if(strstr(pstr,"SupportedFeatureProfiles"))
	{
		if (get_key != 0) { 	sprintf(jsonstr+strlen(jsonstr),",{\"key\":\"SupportedFeatureProfiles\",\"readonly\":true,\"value\":\"%s\"}",
				"Core,FirmwareManagement,SmartCharging,RemoteTrigger,LocalAuthListManagement");  }
		else { 	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"SupportedFeatureProfiles\",\"readonly\":true,\"value\":\"%s\"}",
				"Core,FirmwareManagement,SmartCharging,RemoteTrigger,LocalAuthListManagement");  }
		get_key++;
	}
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if(strstr(pstr,"MeterValuesSampledData"))
	{
		if (get_key != 0) { 	sprintf(jsonstr+strlen(jsonstr),",{\"key\":\"MeterValuesSampledData\",\"readonly\":true,\"value\":\"%s\"}",
				"Energy.Active.Import.Register,Voltage,Temperature,Current.Import");  }
		else { 	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"MeterValuesSampledData\",\"readonly\":true,\"value\":\"%s\"}",
				"Energy.Active.Import.Register,Voltage,Temperature,Current.Import");  }
		get_key++;
	}
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if(strstr(pstr,"AuthorizeRemoteTxRequests"))
	{
		if (get_key != 0) { 	sprintf(jsonstr+strlen(jsonstr),",{\"key\":\"AuthorizeRemoteTxRequests\",\"readonly\":false,\"value\":\"%s\"}",
				ChrgConfig.AuthorizeRemoteTxRequests ? "true":"false");  }
		else { 	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"AuthorizeRemoteTxRequests\",\"readonly\":false,\"value\":\"%s\"}",
				ChrgConfig.AuthorizeRemoteTxRequests ? "true":"false");  }

//		sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"AuthorizeRemoteTxRequests\",\"readonly\":false,\"value\":\"%s\"},",
//				ChrgConfig.AuthorizeRemoteTxRequests ? "true":"false");

		get_key++;
	}
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if(strstr(pstr,"LoadBalancing"))
	{
		if (get_key != 0) { 	sprintf(jsonstr+strlen(jsonstr),",{\"key\":\"LoadBalancing\",\"readonly\":false,\"value\":\"%s\"}",
				ChrgConfig.LoadBalancing ? "true":"false");  }
		else { 	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"LoadBalancing\",\"readonly\":false,\"value\":\"%s\"}",
				ChrgConfig.LoadBalancing ? "true":"false");  }
		get_key++;
	}
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if(strstr(pstr,"GSMRebootTimeOut"))
	{
		if (get_key != 0) { 	sprintf(jsonstr+strlen(jsonstr),",{\"key\":\"GSMRebootTimeOut\",\"readonly\":false,\"value\":\"%u\"}",
				ChrgConfig.GsmResetTimeOut);  }
		else { 	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"GSMRebootTimeOut\",\"readonly\":false,\"value\":\"%u\"}",
				ChrgConfig.GsmResetTimeOut);  }
		get_key++;
	}
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if(strstr(pstr,"DefaultMessagesInterval"))
	{
		if (get_key != 0) { 	sprintf(jsonstr+strlen(jsonstr),",{\"key\":\"DefaultMessagesInterval\",\"readonly\":false,\"value\":\"%u\"}",
				EEPROMConfiguration.DefaultInterval);  }
		else { 	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"DefaultMessagesInterval\",\"readonly\":false,\"value\":\"%u\"}",
				EEPROMConfiguration.DefaultInterval);  }
		get_key++;
	}
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	sprintf(jstr+strlen(jstr),"]}]");
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	if (get_key >= 1) {
		wsPack->plength = strlen((char *)wsPack->payload);
		if(Ocppdebug){ printf("<--- %s --->\r\n",(char *)wsPack->payload); }
		if(QsendToWebSocket(wsPack)){ printf("<--- GetConfig Response Sent --->\r\n"); }
	}
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	else {	GetConfigResponse(wsPack);  }
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	return 0;
}


/****************************************************************************************************************************************/
/************************************************* Parse ChangeConfiguration ************************************************************/
/****************************************************************************************************************************************/
uint8_t ParseChangeConfiguration(char *jsonstr, WebSock * wsPack)
{
	char * pstr = strstr(jsonstr,"key"); uint8_t status = 0;
	if(pstr)
	{
		unsigned long tid = 0;
		/*---------------------------------------------------------------------------------------------------------*/
		if (strstr(jsonstr, "HeartbeatInterval"))
		{
		    pstr = strstr(jsonstr, "value");
		    if (pstr)
		    {
		        pstr += 8;

		        if (sscanf(pstr, "%lu", &tid) == 1)
		        {
		            if (tid >= MinHeartbeatinterval && tid <= MaxHeartbeatinterval)
		            {
		                ChrgConfig.HeartbeatInterval = tid;
		                status = Accepted;
		                PlayBuzzer(2);
		            }
		            else
		            {
		                status = Rejected;
		            }
		        }
		        else
		        {
		            status = Rejected;
		        }
		    }
		}
		/*---------------------------------------------------------------------------------------------------------*/
		/*Default messages Interval*/
		/*sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"FirmKey\",\"readonly\":false,\"value\":\"%u\"},",
				EEPROMConfiguration.Dummy_17); ConfigKeyCount++;


		if(strstr(jsonstr,"FirmKey")) {
			pstr = strstr(jsonstr,"value");
			pstr+=8;
			if(sscanf(pstr,"%lu",&tid) == 1) {
				ChrgConfig.FirmwareKey = tid;
				ExtfErase(Sec4Kb, firmkeyAddr);
				uint8_t firmKeyArray[20] = {0};
				sprintf((char*)firmKeyArray, "%lu", tid);
				ExtfWrite(firmKeyArray, firmkeyAddr, sizeof(firmKeyArray));

				memset(firmKeyArray, 0 , sizeof(firmKeyArray));
				ExtfRead(firmKeyArray, firmkeyAddr, sizeof(firmKeyArray));
				printf(" CRC Value == %s\n\r",firmKeyArray);

				status = Accepted;
				}
				else{
				status = Rejected;}
			}*/
		/*---------------------------------------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "FirmKey"))
		{
		    pstr = strstr(jsonstr, "value");
		    if (!pstr)
		    {
		        status = Rejected;
		    }
		    else
		    {
		        pstr += 8;   // move after value":

		        char *endptr = NULL;
		        tid = strtoul(pstr, &endptr, 10);

		        /* Strict validation */
		        if ((endptr == pstr) ||                                  // no digits parsed
		            (*endptr != ',' && *endptr != '}' && *endptr != '"')) // garbage after number
		        {
		            status = Rejected;
		        }
		        else
		        {
		            ChrgConfig.FirmwareKey = tid;

		            ExtfErase(Sec4Kb, firmkeyAddr);

		            uint8_t firmKeyArray[20] = {0};
		            sprintf((char *)firmKeyArray, "%lu", tid);

		            ExtfWrite(firmKeyArray,
		                      firmkeyAddr,
		                      strlen((char *)firmKeyArray) + 1);

		            memset(firmKeyArray, 0, sizeof(firmKeyArray));
		            ExtfRead(firmKeyArray, firmkeyAddr, sizeof(firmKeyArray));

		            printf("FirmwareKey == %s\n\r", firmKeyArray);

		            status = Accepted;
		            PlayBuzzer(2);
		        }
		    }
		}

		/*--------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "MeterValueSampleInterval"))
		{
		    pstr = strstr(jsonstr, "value");
		    if (pstr)
		    {
		        pstr += 8;

		        if (sscanf(pstr, "%lu", &tid) == 1)
		        {
		            if (tid >= MinMeterValueIntervalLim && tid <= MaxMeterValueInterval)
		            {
		                ChrgConfig.MeterValueSampleInterval = tid;
		                status = Accepted;
		                PlayBuzzer(2);
		            }
		            else
		            {
		                status = Rejected;
		            }
		        }
		        else
		        {
		            status = Rejected;
		        }
		    }
		}
		/*--------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "MessageAttempts"))
		{
		    pstr = strstr(jsonstr, "value");
		    if (pstr)
		    {
		        pstr += 8;

		        if (sscanf(pstr, "%lu", &tid) == 1)
		        {
		            ChrgConfig.TransactionMessageAttempts = tid;
		            status = Accepted;
		            PlayBuzzer(2);
		        }
		        else
		        {
		            status = Rejected;
		        }
		    }
		    else
		    {
		        status = Rejected;
		    }
		}
		/*--------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "MessageRetryInterval"))
		{
		    pstr = strstr(jsonstr, "value");
		    if (pstr)
		    {
		        pstr += 8;

		        if (sscanf(pstr, "%lu", &tid) == 1)
		        {
		            ChrgConfig.TransactionMessageRetryInterval = tid;
		            PrimServer.interval = tid;
		            status = Accepted;
		            PlayBuzzer(2);
		        }
		        else
		        {
		            status = Rejected;
		        }
		    }
		    else
		    {
		        status = Rejected;
		    }
		}
		/*--------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "StopTransactionOnInvalidId"))
		{
		    pstr = strstr(jsonstr, "value");
		    if (pstr)
		    {
		        if (strstr(pstr, "true"))
		        {
		            ChrgConfig.StopTransactionOnInvalidId = 1;
		            status = Accepted;
		            PlayBuzzer(2);
		        }
		        else if (strstr(pstr, "false"))
		        {
		            ChrgConfig.StopTransactionOnInvalidId = 0;
		            status = Accepted;
		            PlayBuzzer(2);
		        }
		        else
		        {
		            status = Rejected; // optional: reject invalid string
		        }
		    }
		    else
		    {
		        status = Rejected; // missing "value" field
		    }
		}
		/*--------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "StopTransactionOnEVSideDisconnect"))
		{
		    pstr = strstr(jsonstr, "value");
		    if (pstr)
		    {
		        if (strstr(pstr, "true"))
		        {
		            ChrgConfig.StopTransactionOnEVSideDisconnect = SET;
		            status = Accepted;
		            PlayBuzzer(2);
		        }
		        else if (strstr(pstr, "false"))
		        {
		            ChrgConfig.StopTransactionOnEVSideDisconnect = RESET;
		            status = Accepted;
		            PlayBuzzer(2);
		        }
		        else
		        {
		            status = Rejected; // optional: reject invalid string
		        }
		    }
		    else
		    {
		        status = Rejected; // missing "value" field
		    }
		}
		/*--------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "LocalAuthListEnabled"))
		{
		    pstr = strstr(jsonstr, "value");
		    if (pstr)
		    {
		        if (strstr(pstr, "true"))
		        {
		            ChrgConfig.LocalAuthListEnabled = SET;
		            status = Accepted;
		            PlayBuzzer(2);
		        }
		        else if (strstr(pstr, "false"))
		        {
		            ChrgConfig.LocalAuthListEnabled = RESET;
		            status = Accepted;
		            PlayBuzzer(2);
		        }
		        else
		        {
		            status = Rejected; // optional: reject invalid value
		        }
		    }
		    else
		    {
		        status = Rejected; // missing "value" field
		    }
		}
		/*--------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "AuthorizationCacheEnabled"))
		{
		    pstr = strstr(jsonstr, "value");
		    if (pstr)
		    {
		        if (strstr(pstr, "true"))
		        {
		            ChrgConfig.AuthorizationCacheEnabled = SET;
		            status = Accepted;
		            PlayBuzzer(2);
		        }
		        else if (strstr(pstr, "false"))
		        {
		            ChrgConfig.AuthorizationCacheEnabled = RESET;
		            status = Accepted;
		            PlayBuzzer(2);
		        }
		        else
		        {
		            status = Rejected; // optional: invalid value
		        }
		    }
		    else
		    {
		        status = Rejected; // missing "value" field
		    }
		}
		/*--------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "AllowOfflineTxForUnknownId"))
		{
		    pstr = strstr(jsonstr, "value");
		    if (pstr)
		    {
		        if (strstr(pstr, "true"))
		        {
		            ChrgConfig.AllowOfflineTxForUnknownId = SET;
		            status = Accepted;
		            PlayBuzzer(2);
		        }
		        else if (strstr(pstr, "false"))
		        {
		            ChrgConfig.AllowOfflineTxForUnknownId = RESET;
		            status = Accepted;
		            PlayBuzzer(2);
		        }
		        else
		        {
		            status = Rejected; // optional: invalid value
		        }
		    }
		    else
		    {
		        status = Rejected; // missing "value" field
		    }
		}
		/*--------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "LocalAuthorizeOffline"))
		{
		    pstr = strstr(jsonstr, "value");
		    if (pstr)
		    {
		        if (strstr(pstr, "true"))
		        {
		            ChrgConfig.LocalAuthorizeOffline = SET;
		            status = Accepted;
		            PlayBuzzer(2);
		        }
		        else if (strstr(pstr, "false"))
		        {
		            ChrgConfig.LocalAuthorizeOffline = RESET;
		            status = Accepted;
		            PlayBuzzer(2);
		        }
		        else
		        {
		            status = Rejected; // optional: invalid value
		        }
		    }
		    else
		    {
		        status = Rejected; // missing "value" field
		    }
		}
		/*--------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "ConnectionTimeOut"))
		{
		    pstr = strstr(jsonstr, "value");
		    if (pstr)
		    {
		        pstr += 8; // move past "value":
		        if (sscanf(pstr, "%lu", &tid) == 1)
		        {
		            ChrgConfig.ConnectionTimeOut = tid;
		            status = Accepted;
		            PlayBuzzer(2);
		        }
		    }
		}
		/*--------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "ResetRetries"))
		{
		    pstr = strstr(jsonstr, "value");
		    if (pstr)
		    {
		        pstr += 8; // move past "value":
		        if (sscanf(pstr, "%lu", &tid) == 1)
		        {
		            ChrgConfig.ResetRetries = tid;
		            status = Accepted;
		            PlayBuzzer(2);
		        }
		    }
		}
		/*--------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "WireFault"))
		{
			uint8_t Pstate = ReadPilotState();

			pstr = strstr(jsonstr, "value");
		    if (pstr && Pstate == Available)
		    {
		        if (strstr(pstr, "true"))
		        {
		        	EEPROMConfiguration.WireFault = SET;
		            status = Accepted;
		            UpdateOtherConfiguration();
		            PlayBuzzer(2);
		        }
		        else if (strstr(pstr, "false"))
		        {
		        	EEPROMConfiguration.WireFault = RESET;
		            status = Accepted;
		            UpdateOtherConfiguration();
		            PlayBuzzer(2);
		        }
		    }
		    else
		    {
		    	status = Rejected;
		    }
		}
		/*--------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "DoorFault"))
		{
			uint8_t Pstate = ReadPilotState();

			pstr = strstr(jsonstr, "value");
		    if (pstr && Pstate == Available)
		    {
		        if (strstr(pstr, "true"))
		        {
		        	EEPROMConfiguration.DoorFault = SET;
		            status = Accepted;
		            UpdateOtherConfiguration();
		            PlayBuzzer(2);
		        }
		        else if (strstr(pstr, "false"))
		        {
		        	EEPROMConfiguration.DoorFault = RESET;
		            status = Accepted;
		            UpdateOtherConfiguration();
		            PlayBuzzer(2);
		        }
		    }
		    else
		    {
		    	status = Rejected;
		    }
		}
		/*--------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "FreeVendMode"))
		{
			uint8_t Pstate = ReadPilotState();

			pstr = strstr(jsonstr, "value");
		    if (pstr && Pstate == Available)
		    {
		        if (strstr(pstr, "true"))
		        {
		            ChrgConfig.FreeVendMode = SoftFreeVendMode;
		            status = Accepted;
		            Conn1OcppSes.OcppFlags = RESET;
		            PlayBuzzer(2);
		        }
		        else if (strstr(pstr, "false"))
		        {
		            ChrgConfig.FreeVendMode = RESET;
		            status = Accepted;
		            Conn1OcppSes.OcppFlags = RESET;
		            PlayBuzzer(2);
		        }
		    }
		    else
		    {
		    	status = Rejected;
		    }
		}
		/*--------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "LoadBalancing"))
		{
		    pstr = strstr(jsonstr, "value");
		    if (pstr)
		    {
		        if (strstr(pstr, "true"))
		        {
		            ChrgConfig.LoadBalancing = SET;
		            status = Accepted;
		            PlayBuzzer(2);
		        }
		        else if (strstr(pstr, "false"))
		        {
		            ChrgConfig.LoadBalancing = RESET;
		            status = Accepted;
		            PlayBuzzer(2);
		        }
		    }
		}
		/*--------------------------------------------------------------------------*/
//		else if(strstr(jsonstr,"ESP32Enable"))
//		{
//			pstr = strstr(jsonstr,"value");
//			if(strstr(pstr,"true"))	{ ChrgConfig.Config = RESET; status = Accepted; }
//			else if(strstr(pstr,"false")) { ChrgConfig.Config = SET; status = Accepted; }
//		}
		/*--------------------------------------------------------------------------*/
		/*else if(strstr(jsonstr,"InfoPage"))
		{
			pstr = strstr(jsonstr,"value");
			if(strstr(pstr,"true"))	{ Chrg1State.InfopageSet = SET; status = Accepted; }
			else if(strstr(pstr,"false")) { Chrg1State.InfopageSet = RESET; status = Accepted; }
		}*/

		/*-----------------------------------------------------------------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "InfoPage"))
		{
		    _Bool CanChangeInfoPageValue = (PilotState == Available) || (PilotState == Faulted);

		    pstr = strstr(jsonstr, "value");
		    if (pstr)
		    {
		        pstr += 8;

		        if (sscanf(pstr, "%lu", &tid) == 1)
		        {
		            if ((tid <= 5) && CanChangeInfoPageValue)
		            {
		                Chrg1State.InfopageSet = tid;
		                status = Accepted;
		                PlayBuzzer(2);
		            }
		            else
		            {
		                status = Rejected;
		            }
		        }
		        else
		        {
		            status = Rejected;
		        }
		    }
		}
		/*-----------------------------------------------------------------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "HelplineNo"))
		{
		    pstr = strstr(jsonstr, "\"value\"");
		    if (pstr)
		    {
		        pstr = strchr(pstr, ':');   // move to :
		        if (pstr)
		        {
		            pstr++;                 // move after :
		            if (*pstr == '"') pstr++;  // skip opening quote

		            int i = 0;
		            while (i < 23 && pstr[i] != '"' && pstr[i] != '\0')
		            {
		                ChrgConfig.HelplineNo[i] = pstr[i];
		                i++;
		            }
		            ChrgConfig.HelplineNo[i] = '\0';

		            status = Accepted;
		            printf("\n<---- New Helpline No Set: %s ---->\r\n", ChrgConfig.HelplineNo);
		            PlayBuzzer(2);
		        }
		    }
		}
		/*-----------------------------------------------------------------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "ParkingPaid"))
		{
		    pstr = strstr(jsonstr, "value");
		    if (pstr)
		    {
		        if (strstr(pstr, "true"))
		        {
		            ChrgConfig.ParkingPaid = SET;
		            status = Accepted;
		            PlayBuzzer(2);
		        }
		        else if (strstr(pstr, "false"))
		        {
		            ChrgConfig.ParkingPaid = RESET;
		            status = Accepted;
		            PlayBuzzer(2);
		        }
		        else
		        {
		            status = Rejected;
		        }
		    }
		}
		/*-----------------------------------------------------------------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "ChargingCost"))
		{
		    pstr = strstr(jsonstr, "\"value\"");
		    if (pstr)
		    {
		        pstr = strchr(pstr, ':');   // move to :
		        if (pstr)
		        {
		            pstr++;                 // move after :
		            if (*pstr == '"') pstr++;  // skip opening quote

		            char tmp[16] = {0};
		            int i = 0;
		            while (i < 15 && pstr[i] != '"' && pstr[i] != '\0')
		            {
		                tmp[i] = pstr[i];
		                i++;
		            }
		            tmp[i] = '\0';

		            ChrgConfig.ChargingCost = atof(tmp);

		            status = Accepted;
		            printf("\n<---- New Charging Cost Set: %.2f ---->\r\n",
		                   ChrgConfig.ChargingCost);
		            PlayBuzzer(2);
		        }
		    }
		}
		/*-----------------------------------------------------------------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "ParkingCost"))
		{
		    pstr = strstr(jsonstr, "\"value\"");
		    if (pstr)
		    {
		        pstr = strchr(pstr, ':');   // move to :
		        if (pstr)
		        {
		            pstr++;                 // move after :
		            if (*pstr == '"') pstr++;  // skip opening quote

		            char tmp[16] = {0};
		            int i = 0;
		            while (i < 15 && pstr[i] != '"' && pstr[i] != '\0')
		            {
		                tmp[i] = pstr[i];
		                i++;
		            }
		            tmp[i] = '\0';

		            ChrgConfig.ParkingCost = atof(tmp);

		            status = Accepted;
		            printf("\n<---- New Parking Cost Set: %.2f ---->\r\n",
		                   ChrgConfig.ParkingCost);
		            PlayBuzzer(2);
		        }
		    }
		}


		/*-----------------------------------------------------------------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "SessionCost"))
		{
		    pstr = strstr(jsonstr, "\"value\"");
		    if (pstr)
		    {
		        pstr = strchr(pstr, ':');   // move to :
		        if (pstr)
		        {
		            pstr++;                 // move after :
		            if (*pstr == '"') pstr++;  // skip opening quote

		            char tmp[16] = {0};
		            int i = 0;
		            while (i < 15 && pstr[i] != '"' && pstr[i] != '\0')
		            {
		                tmp[i] = pstr[i];
		                i++;
		            }
		            tmp[i] = '\0';

		            ChrgConfig.SessionCost = atof(tmp);

		            status = Accepted;
		            printf("\n<---- New SessionCost Cost Set: %.2f ---->\r\n",
		                   ChrgConfig.SessionCost);
		            PlayBuzzer(2);
		        }
		    }
		}

		/*-----------------------------------------------------------------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "PlugInTimeout"))
		{
		    pstr = strstr(jsonstr, "value");
		    if (pstr)
		    {
		        pstr += 8;

		        if (sscanf(pstr, "%lu", &tid) == 1)
		        {
		            if (tid >= 60 && tid <= 600)
		            {
		                ChrgConfig.PluginTimeout = tid;
		                status = Accepted;
		                PlayBuzzer(2);
		            }
		            else
		            {
		                status = Rejected;
		            }
		        }
		    }
		}
		/*-----------------------------------------------------------------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "WireChkPeriod"))
		{
		    pstr = strstr(jsonstr, "value");
		    if (pstr)
		    {
		        pstr += 8;

		        if (sscanf(pstr, "%lu", &tid) == 1)
		        {
		            if (tid >= 20 && tid <=1000)
		            {
		                ChrgConfig.WireChkPeriod = tid;
		                status = Accepted;
		                PlayBuzzer(2);
		                printf("Wire Check Period set to %lu\r\n",ChrgConfig.WireChkPeriod);
		            }
		            else
		            {
		                status = Rejected;
		            }
		        }
		    }
		}
		/*-----------------------------------------------------------------------------------------------------------------------------------*/
//		else if(strstr(jsonstr,"FUFT"))     // Firmware Update For Testing
//		{
//
//			memset(FirmwareInfo.Location,0,sizeof(FirmwareInfo.Location));
//			FirmwareInfo.AccessType = 0;
//			FirmwareInfo.Retries = 0;
//			FirmwareInfo.RetryInterval = 0;
//
//			char * pstr = strstr(jsonstr,"value");
//			if ((pstr) && (FirmwareInfo.FirmUpdateFlag == RESET))   //&&(Chrg1State.chargerstate == Available)&&(Chrg2State.chargerstate == Available)))
//			{
//				 char * surl = strstr(jsonstr,"http");
//				 if(surl)
//				 {
//					char * eurl = strstr(pstr,"http");
//				    for (uint16_t i =  0;i <= 1690;i++)
//				    {
//				    	FirmwareInfo.Location[i] = *eurl++;
//				    	if(FirmwareInfo.Location[i] == '\"') { FirmwareInfo.Location[i] = 0;  break; }
//				    }
//					printf("FOTA Command from server ='%.1690s'\r\n",FirmwareInfo.Location);
//					FirmwareInfo.AccessType = HTTPS;
//					/*---------------------------------------------------------------------*/
//					if(pstr) { char * filen = strstr(pstr,"ZMT"); if(filen){  } }
//					status = Accepted;
//					FirmwareInfo.FirmUpdateFlag = SET;    // Set Firmware Flag
//					FirmwareInfo.Retries = 2;
//					FirmwareInfo.RetryInterval = 10;
//					SendResponse(wsPack,Accepted);  return 1;
//				 }
//
//				 surl = strstr(jsonstr,"ftp");
//				 if(surl)
//				 {
//					char * eurl = strstr(pstr,"ftp");
//				    for (uint16_t i =  0;i <= 1690;i++)
//				    {
//				    	FirmwareInfo.Location[i] = *eurl++;
//				    	if(FirmwareInfo.Location[i] == '\"') { FirmwareInfo.Location[i] = 0;  break; }
//				    }
//					printf("FOTA Command from server ='%.1690s'\r\n",FirmwareInfo.Location);
//					FirmwareInfo.AccessType = FTP;
//					/*---------------------------------------------------------------------*/
//					if(pstr) { char * filen = strstr(pstr,"ZMT"); if(filen) { } }
//					status = Accepted;
//					FirmwareInfo.FirmUpdateFlag = SET;    // Set Firmware Flag
//					FirmwareInfo.Retries = 2;
//					FirmwareInfo.RetryInterval = 10;
//					SendResponse(wsPack,Accepted);  return 1;
//				 }
//				 SendResponse(wsPack,Rejected);  return 0;
//			}
//			else { status = Rejected; SendResponse(wsPack,Rejected);  return 0; }
//
////			if(strstr(jsonstr,"10"))
////			{
////				pstr = strstr(jsonstr,"value");
////				pstr+=8;
////
////				for (uint8_t i=0;i<=10;i++){ if (pstr[i] == '"'){ pstr[i] = '\0'; break;} }
////				printf("<---- %s ---->\n",pstr);
////
////				sprintf(FirmwareInfo.Location,"https://zemetric-firmware-files.s3.amazonaws.com/EC211025V20%s.zem",pstr);
////				char * loc = strstr(FirmwareInfo.Location,"https");
////				printf("<---- %s ---->\n",loc);
////
////				FirmTest = SET; status = Accepted;
////			}
////			else { status = Rejected; }
//
//			SendResponse(wsPack,Accepted);  return 0;
//		}
		/*--------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "ClockAlignedDataInterval"))
		{
		    pstr = strstr(jsonstr, "value");
		    if (pstr)
		    {
		        pstr += 8;

		        if (sscanf(pstr, "%lu", &tid) == 1)
		        {
		            if ((tid >= MinClkAlignedIntervalLim) &&
		                (tid <= MaxClkAlignedIntervalLim))
		            {
		                ChrgConfig.ClockAlignedDataInterval = tid;
		                status = Accepted;
		                PlayBuzzer(2);
		            }
		            else
		            {
		                status = Rejected;
		            }
		        }
		    }
		}
		/*--------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "LocalPreAuthorize"))
		{
		    pstr = strstr(jsonstr, "value");
		    if (pstr)
		    {
		        if (strstr(pstr, "true"))
		        {
		            ChrgConfig.LocalPreAuthorize = SET;
		            status = Accepted;
		            PlayBuzzer(2);
		        }
		        else if (strstr(pstr, "false"))
		        {
		            ChrgConfig.LocalPreAuthorize = RESET;
		            status = Accepted;
		            PlayBuzzer(2);
		        }
		    }
		}
		/*--------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "GSMAcknowledgeTimeout"))
		{
		    pstr = strstr(jsonstr, "value");
		    if (pstr)
		    {
		        pstr += 8;

		        if (sscanf(pstr, "%lu", &tid) == 1)
		        {
		            EEPROMConfiguration.GSMAcknowledgeTimeout = tid;
		            status = Accepted;
		            PlayBuzzer(2);
		        }
		    }
		}
		/*--------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "DefaultMessagesInterval"))
		{
		    pstr = strstr(jsonstr, "value");
		    if (pstr)
		    {
		        pstr += 8;

		        if (sscanf(pstr, "%lu", &tid) == 1)
		        {
		            EEPROMConfiguration.DefaultInterval = tid;
		            status = Accepted;

		            UpdateOtherConfiguration();
		            PlayBuzzer(2);

		            printf("<---- Status Notification Interval = %lu ---->\n",
		                   EEPROMConfiguration.DefaultInterval);
		        }
		    }
		}
		/*--------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "CurrentLimit"))
		{
		    pstr = strstr(jsonstr, "value");
		    if (pstr)
		    {
		        pstr += 8;

		        if (sscanf(pstr, "%lu", &tid) == 1)
		        {
		            if ((tid <= MAXXCURRENTLIM) && (tid <= ChargerCurrentLim))
		            {
		                EEPROMConfiguration.CH1CurrentLimit = tid;
		                CurrentAllocation_Lim = tid;
		                status = Accepted;

		                UpdateOtherConfiguration();
		                PlayBuzzer(2);
		            }
		            else
		            {
		                status = Rejected;
		            }
		        }
		        else
		        {
		            status = Rejected;
		        }
		    }
		}
		/*--------------------------------------------------------------------------*/
		else if (strstr(jsonstr, "GSMRebootTimeOut"))
		{
		    pstr = strstr(jsonstr, "value");
		    if (pstr)
		    {
		        pstr += 8;

		        if (sscanf(pstr, "%lu", &tid) == 1)
		        {
		            ChrgConfig.GsmResetTimeOut = tid;
		            status = Accepted;
		            PlayBuzzer(2);
		        }
		        else
		        {
		            status = Rejected;
		        }
		    }
		}
		/*---------------------------------------------------------------------------------------------------------*/
		else if(strstr(jsonstr,"ClockAlignedDataInterval"))	{ status = Rejected;  /*SendResponse(wsPack,NotSupported);*/ }
		else if(strstr(jsonstr,"MeterValuesAlignedData"))   { status = Rejected;  /*SendResponse(wsPack,NotSupported);*/ }
		else if(strstr(jsonstr,"StopTxnAlignedData"))       { status = Rejected;  /*SendResponse(wsPack,NotSupported);*/ }
		else if(strstr(jsonstr,"StopTxnSampledData"))       { status = Rejected;  /*SendResponse(wsPack,NotSupported);*/ }
		else if(strstr(jsonstr,"LocalPreAuthorize"))        { status = Accepted;  /*SendResponse(wsPack,NotSupported);*/ }  // Not in use

		else if(strstr(jsonstr,"StopTxnAlignedDataMaxLength"))	     { status = Rejected;  /*SendResponse(wsPack,NotSupported);*/ }  // Not in use
		else if(strstr(jsonstr,"StopTxnSampledDataMaxLength"))       { status = Rejected;  /*SendResponse(wsPack,NotSupported);*/ }  // Not in use
		else if(strstr(jsonstr,"UnlockConnectorOnEVSideDisconnect")) { status = Rejected;  /*SendResponse(wsPack,NotSupported);*/ }  // Not in use
		else if(strstr(jsonstr,"AuthorizeRemoteTxRequests"))         { status = Rejected;  /*SendResponse(wsPack,NotSupported);*/ }  // Not in use
		else if(strstr(jsonstr,"MinimumStatusDuration"))             { status = Rejected;  /*SendResponse(wsPack,NotSupported);*/ }  // Not in use
		else if(strstr(jsonstr,"WebSocketPingInterval"))             { status = Rejected;  /*SendResponse(wsPack,NotSupported);*/ }  // Not in use
		/*---------------------------------------------------------------------------------------------------------*/
		if (status == Accepted) {
			SendResponse(wsPack,Accepted);
			SaveConfiguration();
		}
		else if (status == RebootRequired) {
			SendResponse(wsPack,RebootRequired);
			SaveConfiguration();
		}
		else if (status == NotSupported) {
			SendResponse(wsPack,NotSupported);
		}
		else { SendResponse(wsPack,Rejected); return FALSE; }
		/*---------------------------------------------------------------------------------------------------------*/
	}
	return 0;
}


/****************************************************************************************************************************************/
/************************************************* Parse ChangeAvailability *************************************************************/
/****************************************************************************************************************************************/
//<--- Server Msg : '[2,"a14b8218-acca-45d7-a6bc-96457debae23","ChangeAvailability",{"connectorId":1,"type":"Inoperative"}]' --->
uint8_t ParseChangeAvailability(char *jsonstr, WebSock * wsPack)
{
	switch(wsPack->OcppPrt)	{
	case ocpp1_6:
		char * pstr = strstr(jsonstr,"connectorId");

			if(pstr)
			{
				pstr+=11;
				uint8_t status = RESET;
				/*---------------------------------------------------------------------------------------------------------*/
				if(strstr(pstr,":0,")){
					/*-----------------------------------------------------------------------------------*/
					if (strstr(jsonstr,"Inoperative"))
					{
						if ((Chrg1State.chargerstate == Charging)||(Chrg2State.chargerstate == Charging))
						{
							SendResponse(wsPack,Scheduled);
							ScheduledChangeAvailabilityFlag_0 = SET;
							return FALSE;
						}
						else
						{
							ChrgConfig.Conn0Availability = RESET;
							ChrgConfig.Conn1Availability = RESET;
							//ChrgNState.chargerstate = Unavailable;
					    	Connector1.chargerstate = Unavailable;
					    	ChrgNState.chargerstate = Unavailable;
					    	Chrg1State.chargerstate = Unavailable;
							ChrgNState.LastStatus = 0; /* Send notification only */
							PilotState = Unavailable;
							status = SET;
						}
					}
					else if (strstr(jsonstr,"Operative"))
					{
						ChrgConfig.Conn0Availability = SET;
						ChrgConfig.Conn1Availability = SET;
				    	Connector1.chargerstate = Available;
				    	ChrgNState.chargerstate = Available;
				    	Chrg1State.chargerstate = Available;
						ChrgNState.LastStatus = 0; /* Send notification only */
						ChrgNStateSecSer.chargerstate = Available;
						PilotState = Available;
						status = SET;
						if (ScheduledChangeAvailabilityFlag_0) { ScheduledChangeAvailabilityFlag_0 = 0; }
					}
				}
				/*---------------------------------------------------------------------------------------------------------*/
				else if(strstr(pstr,":1,")){

					/*-----------------------------------------------------------------------------------*/
					if (Chrg1State.chargerstate == Charging)
					{
						SendResponse(wsPack,Scheduled);
						ScheduledChangeAvailabilityFlag_1 = SET;
						return FALSE;
					}
					/*-----------------------------------------------------------------------------------*/
					if ((strstr(jsonstr,"Inoperative")) && (ChrgConfig.Conn1Availability == SET)) {
						ChrgConfig.Conn1Availability = RESET;
						PilotState = Unavailable;
						status = SET;
					}
					/*-----------------------------------------------------------------------------------*/
					else if ((strstr(jsonstr,"Operative")) && (ChrgConfig.Conn1Availability == RESET)) {
						ChrgConfig.Conn1Availability = SET;
						PilotState = Available;
						status = SET;
					}
					/*-----------------------------------------------------------------------------------*/
				}
				/*---------------------------------------------------------------------------------------------------------*/
				if(status == SET) { SendResponse(wsPack,Accepted); SaveConfiguration(); return FALSE; }
				else{ SendResponse(wsPack,Rejected);   return FALSE; }
				/*---------------------------------------------------------------------------------------------------------*/
			}
			return FALSE;

	case ocpp2_0_1:
		char *pos;
		int id = 0, connectorId = 0;				// default values

		pos = strstr(jsonstr,"\"id\": ");			// store id
		if (pos != NULL)	{
			pos += 6;
			sscanf(pos, "%d", &id);
		}

		pos = strstr(jsonstr,"\"connectorId\": ");	// store conn id
		if (pos != NULL)	{
			pos += 15;
			sscanf(pos, "%d", &connectorId);
		}

		if (strstr(jsonstr, "Inoperative"))	{
			// if operationalStatus == Inoperative
		}
		else if (strstr(jsonstr, "Operative"))	{
			// if operationalStatus == Operative
		}
	}
	return 0;
}
/****************************************************************************************************************************************/
/************************************************* Parse SetChargingProfile *************************************************************/
/****************************************************************************************************************************************/

uint8_t ParseSetChargingProfile(char *jsonstr, WebSock * wsPack)              /*Set Charging Profile*/
{
	char * pstr = strstr(jsonstr,"chargingProfilePurpose");
	if(pstr)
	{
		/*---------------------------------------------------------------------------------------------------------*/
		pstr = strstr(jsonstr,"chargingProfilePurpose");
		if(pstr)
		{
		  /*---------------------------------------------------------------------------------------------------------*/
          if(strstr(jsonstr,"ChargePointMaxProfile"))  {                       /*Get Charge Point Max Profile*/

        	  pstr = strstr(jsonstr,"connectorId");
        	  if(strstr(pstr,"connectorId\":0"))
        	  {
              	if (GetChargePointMaxProfile(jsonstr))  {
              		SendResponse(wsPack,Accepted); return TRUE;                /*Accepted response*/
              	}
              	else {  SendResponse(wsPack,Rejected); return FALSE;   }       /*Rejected response*/
        	  }
        	  else {  SendResponse(wsPack,NotSupported); return FALSE;   }     /*Not supported response*/
          }
          /*---------------------------------------------------------------------------------------------------------*/
          else if(strstr(jsonstr,"TxDefaultProfile"))                          /*Get TxDefault Profile*/
          {
        	  pstr = strstr(jsonstr,"connectorId");
        	  if(strstr(pstr,"connectorId\":0"))
        	  {
              	if (GetConn0TxDefaultProfile(jsonstr)) {                        /*Get Connector zero Txdefault profile*/
               		SendResponse(wsPack,Accepted);                              /*Accepted response*/
              		return TRUE;
              	}
              	else { SendResponse(wsPack,Rejected); return FALSE; }           /*Rejected response*/
        	  }
        	  if(strstr(pstr,"connectorId\":1,"))                               /*Get Connector one Txdefault profile*/
        	  {
              	if (GetConn1TxDefProfile(jsonstr)) {
              		SendResponse(wsPack,Accepted);
              		return TRUE;                /*Accepted response*/
              	}
              	else { SendResponse(wsPack,Rejected);  return FALSE; }
        	  }
        	}
        	  else {   SendResponse(wsPack,NotSupported); return FALSE;   }     /*Not Supported response*/
          }
          /*---------------------------------------------------------------------------------------------------------*/
          else if(strstr(jsonstr,"TxProfile"))                                  /*Get TxProfile*/
          {
           	  pstr = strstr(jsonstr,"connectorId");
			  if ((strstr(pstr,"connectorId\":1")) && (Chrg1State.chargerstate == Charging))
			  {
				if (GetConn1TxProfile(jsonstr)) { SendResponse(wsPack,Accepted); return TRUE;	}
				else {   SendResponse(wsPack,Rejected); return FALSE;   }
			  }
			  else {  SendResponse(wsPack,Rejected);  return FALSE;	  }
		  }
          /*---------------------------------------------------------------------------------------------------------*/
          else {  SendResponse(wsPack,NotSupported); return FALSE;    }
          /*---------------------------------------------------------------------------------------------------------*/
		}
	else {  SendResponse(wsPack,Rejected); }

	return FALSE;
}

/****************************************************************************************************************************************/
/**************************************************** Parse TriggerMessage **************************************************************/
/****************************************************************************************************************************************/
uint8_t ParseTriggerMessage(char *jsonstr, WebSock * wsPack)
{
	if ((PrimServer.Status ==  Pending)||(PrimServer.Status ==  Rejected)) { PrimServer.ResponseTout = 0; }
	if(strstr(jsonstr,"Heartbeat")) {
		SendResponse(wsPack,Accepted);
		SendHeartBeat(&PrimWebSock);
		MsgResponseId = HEARTBEAT;
	}
	/*---------------------------------------------------------------------------------------------------------*/
	else if (strstr(jsonstr,"FirmwareStatusNotification"))
	{
		SendResponse(wsPack,Accepted);
		TriggerMsg |= Trig_FirmStatus;
	}
	/*---------------------------------------------------------------------------------------------------------*/
	else if (strstr(jsonstr,"DiagnosticsStatusNotification"))
	{
		SendResponse(wsPack,Accepted);
		TriggerMsg |= Trig_DiagonStatus;
	}
	/*---------------------------------------------------------------------------------------------------------*/
	else if (strstr(jsonstr,"Heartbeat"))
	{
		SendResponse(wsPack,Accepted);
		TriggerMsg |= TrigHeartBeat;
	}
	/*---------------------------------------------------------------------------------------------------------*/
	else if(strstr(jsonstr,"StatusNotification"))
	{
		if(strstr(jsonstr,"connectorId\":0")) {
			SendResponse(wsPack,Accepted);
			ChrgNState.LastStatus = RESET;
		}
		else if(strstr(jsonstr,"connectorId\":1")) {
			SendResponse(wsPack,Accepted);
			Chrg1State.LastStatus = RESET;
			TriggerMsg |= TrigConn1Status;
		}
		else {
			SendResponse(wsPack,Accepted);
			ChrgNState.LastStatus = RESET;
			Chrg1State.LastStatus = RESET;

			TriggerMsg |= TrigConn1Status;
		}
	}
	/*---------------------------------------------------------------------------------------------------------*/
	else if(strstr(jsonstr,"BootNotification"))	{
		SendResponse(wsPack,Accepted);
		PrimServer.ServerState = BootNotif;
	}
	/*---------------------------------------------------------------------------------------------------------*/
	else if(strstr(jsonstr,"MeterValues"))
	{
		if(strstr(jsonstr,"connectorId\":1")) {
			TriggerMsg |= TrigM1_Value;
			SendResponse(wsPack,Accepted);
		}
		else {
			SendResponse(wsPack,Accepted);
			TriggerMsg |= TrigM1_Value;
		}
	}
	/*---------------------------------------------------------------------------------------------------------*/
	else {	SendResponse(wsPack,NotSupported);	}
	return FALSE;
}
/****************************************************************************************************************************************/
/*************************************************** Parse UpdateFirmware ***************************************************************/
/****************************************************************************************************************************************/
//"UpdateFirmware\",{\"location\":\"ftp://ftpuser:EVG123!#UsReGvE@share.evgateway.com:21/Diagnosticsfile/BTC POWER/ZMTHV20MSTFV101.hex\",
//"retrieveDate\":\"2023-03-15T18:30:00Z\"}]  [2,\"000000351FI1A000000JVUJ8C8\0,\"UpdateFirmware\",{\"
//location\":\"https://evse-firmwares.s3.us-west-2.amazonaws.com/dev/4a4d0c58af3b4c8daf8b1f653bea5b90/firmware\",\"retries\":0,\"retrieveDate\":\"1970-01-01T00
uint8_t ParseUpdateFirmware(char *jsonstr, WebSock * wsPack)
{
	time_t realtime,exptime;  struct tm R_time,extime;
	/*---------------------------------------------------------------------------------------------------------*/
	RTC_DateTypeDef Date; RTC_TimeTypeDef Time;                                                 /*Get Date And Time*/
	HAL_RTC_GetTime(&hrtc, &Time, RTC_FORMAT_BIN);
	HAL_RTC_GetDate(&hrtc, &Date, RTC_FORMAT_BIN);
	R_time.tm_hour = Time.Hours; R_time.tm_min = Time.Minutes; R_time.tm_sec = Time.Seconds;
	R_time.tm_mday = Date.Date; R_time.tm_mon = Date.Month; R_time.tm_year = Date.Year;
	/*---------------------------------------------------------------------------------------------------------*/
	R_time.tm_year = R_time.tm_year+100;
	R_time.tm_mon = R_time.tm_mon-1;

	realtime = mktime(&R_time);
	/*---------------------------------------------------------------------------------------------------------*/
	char * unixtime = ctime(&realtime);
	char strtime[25] = {0};
	sprintf(strtime,"%s",unixtime);
	printf("<--- Current Date And Time = %s --->\n",strtime);
	/*---------------------------------------------------------------------------------------------------------*/

	uint8_t keycount = 0;
	char * pstr = strstr(jsonstr,"location");
	if ((pstr) && (FirmwareInfo.FirmUpdateFlag == RESET))
	{
		 char * surl = strstr(pstr,"http");

		 memset(FirmwareInfo.Location,0,sizeof(FirmwareInfo.Location));
		 FirmwareInfo.RetryInterval = 0;
		 FirmwareInfo.Retries = 0;
		 FirmwareInfo.StartTime = 0;

		 if(surl)
		 {
			 /*---------------------------------------------------------------------*/
			 char * eurl = strstr(pstr,"http");

			 for (uint16_t i =  0;i <= 1690;i++)
			 {
				 FirmwareInfo.Location[i] = *eurl++;
				 if(FirmwareInfo.Location[i] == '\"') { FirmwareInfo.Location[i] = 0; keycount++; break; }
			 }
			 printf("FOTA Command from server ='%.1690s'\r\n",FirmwareInfo.Location);
			 //sprintf(FirmwareInfo.Location,"%.256s",eurl);
			 FirmwareInfo.AccessType = HTTPS;
			 /*---------------------------------------------------------------------*/
			 if(pstr) { char * filen = strstr(pstr,"ZMT"); if(filen){  } }
			 /*---------------------------------------------------------------------*/
		 }
		 surl = strstr(pstr,"ftp");
		 if(surl)
		 {
			 /*---------------------------------------------------------------------*/
			char * eurl = strstr(pstr,"ftp");
		    for (uint16_t i =  0;i <= 1690;i++)
		    {
		    	FirmwareInfo.Location[i] = *eurl++;
		    	if(FirmwareInfo.Location[i] == '\"') { FirmwareInfo.Location[i] = 0; keycount++; break; }
		    }
			printf("FOTA Command from server ='%.1690s'\r\n",FirmwareInfo.Location);
			//sprintf(FirmwareInfo.Location,"%.256s",eurl);
			FirmwareInfo.AccessType = FTP;
			/*---------------------------------------------------------------------*/
			if(pstr) { char * filen = strstr(pstr,"ZMT"); if(filen) {  } }
			/*---------------------------------------------------------------------*/
		 }
		 /*---------------------------------------------------------------------*/
		 pstr = strstr(jsonstr,"retrieveDate");
		 if(pstr)  {
			 pstr += 17;

			 if (sscanf(pstr,"%2d-%2d-%2dT%2d:%2d:%2d",&extime.tm_year,&extime.tm_mon,&extime.tm_mday,&extime.tm_hour,&extime.tm_min,&extime.tm_sec) == 6)
			 {
				 if(extime.tm_year == 70)
				 {
					 FirmwareInfo.StartTime = realtime;
					 char * unixtime = ctime(&exptime);
					 printf("<--- Start date = %s --->\n",unixtime);
				 }
				 else if ((extime.tm_year > 1) && (extime.tm_year < 50))
				 {
					 extime.tm_year = extime.tm_year+100;
					 extime.tm_mon = extime.tm_mon-1;

					 exptime = mktime(&extime);
					 FirmwareInfo.StartTime = exptime;
					 char * unixtime = ctime(&exptime);
					 printf("<--- Start date = %s --->\n",unixtime);
				}
			 }
			 else {  return 0; }
			 keycount++;
		 }
		 else {  }
		 /*---------------------------------------------------------------------*/
		 char * ret = strstr(jsonstr,"retries");
		 if(ret) {
			 ret+=9; unsigned int tid = 0;
			 if(sscanf(ret,"%d",&tid) == 1) { FirmwareInfo.Retries = tid; }
			 printf("Firmware Retries = '%d'\r\n",FirmwareInfo.Retries);
			 keycount++;
		 }
		 if (FirmwareInfo.Retries == 0) { FirmwareInfo.Retries = 1; }
		 if (FirmwareInfo.Retries > 10) { FirmwareInfo.Retries = 2; }

		 /*---------------------------------------------------------------------*/
		 ret = strstr(jsonstr,"retryInterval");
		 if(ret) {
			 ret+=15; unsigned int tid = 0;
			 if(sscanf(ret,"%d",&tid) == 1) { FirmwareInfo.RetryInterval = tid; }
			 printf("Firmware RetryInterval = '%d'\r\n",FirmwareInfo.RetryInterval);
			 keycount++;
		 }
		 if ((FirmwareInfo.RetryInterval > 3200) || (FirmwareInfo.RetryInterval == 0)) { FirmwareInfo.RetryInterval = 20;  }
		 /*---------------------------------------------------------------------*/
	}
	if(keycount >= 2 )
	{
		FirmwareInfo.FirmUpdateFlag = SET;    // Set Firmware Flag
		SendFirmwareResponse(wsPack,Accepted);
//		if(WsOverWiFi){
//
//			_Bool CanDoOTA = (PilotState == Available || PilotState == Faulted || PilotState == Unavailable);
//
//			if(FirmwareInfo.AccessType == HTTPS && CanDoOTA){
//				SendFirmwareURL_ToWiFi((char*)FirmwareInfo.Location,FirmwareUpdateThHttps);
//			}
//			else if(FirmwareInfo.AccessType == FTP && CanDoOTA){
//				SendFirmwareURL_ToWiFi((char*)FirmwareInfo.Location,FirmwareUpdateThHttps);
//			}
//	        /*SaveConfiguration();*/
//			return TRUE;
//
//		}
//		else{
		EEPROMConfiguration.OtaFlag = SET;
		UpdateOtherConfiguration();
        SaveConfiguration();
		return TRUE;
//		}
	}
	/*---------------------------------------------------------------------------------------------------------*/
	else {  SendResponse(wsPack,Rejected);  }

	return FALSE;
}
/****************************************************************************************************************************************/
/*********************************************************** Response  ******************************************************************/
/****************************************************************************************************************************************/
void SendFirmwareResponse(WebSock * wsPack,uint8_t res)
{
	uint32_t rmask = 0; HAL_RNG_GenerateRandomNumber(&hrng, &rmask);
	wsPack->wsopcode = TEXT1;
	wsPack->maskKey = rmask;
	wsPack->pmask = MASK_SET;
	sprintf((char *)wsPack->payload, "[3,\"%s\",{}]", wsPack->Servmsgid);

	wsPack->plength = strlen((char *)wsPack->payload); if(Ocppdebug){ printf("<--- %s --->\r\n",(char *)wsPack->payload); }
	/*---------------------------------------------------------------------------------------------------------*/
	if(QsendToWebSocket(wsPack)){ printf("<--- %s Response Sent --->\r\n",GetStr(res)); }
	/*---------------------------------------------------------------------------------------------------------*/
}
/****************************************************************************************************************************************/
/*********************************************** Get Configuration Response *************************************************************/
/****************************************************************************************************************************************/
uint8_t GetConfigResponse(WebSock * wsPack)
{
	uint32_t rmask = 0; HAL_RNG_GenerateRandomNumber(&hrng, &rmask);
	wsPack->wsopcode = TEXT1;
	wsPack->maskKey = rmask;
	wsPack->pmask = MASK_SET;
	uint8_t ConfigKeyCount = 0;
	char *jsonstr = (char *)wsPack->payload;

	sprintf(jsonstr,"[3,\"%s\",{\"configurationKey\":[",wsPack->Servmsgid);
	/*------------------------------------------------------------------------------------------------------------------------------------*/
	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"AllowOfflineTxForUnknownId\",\"readonly\":false,\"value\":\"%s\"},",
			ChrgConfig.AllowOfflineTxForUnknownId ? "true":"false");  ConfigKeyCount++;     	                                      /*****optional*****/

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"AuthorizationCacheEnabled\",\"readonly\":false,\"value\":\"%s\"},",
			ChrgConfig.AuthorizationCacheEnabled ? "true":"false");  ConfigKeyCount++;                                                /*****optional*****/

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"StopTransactionOnEVSideDisconnect\",\"readonly\":false,\"value\":\"%s\"},",
			ChrgConfig.StopTransactionOnEVSideDisconnect ? "true":"false"); ConfigKeyCount++;

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"LocalAuthorizeOffline\",\"readonly\":false,\"value\":\"%s\"},",
			ChrgConfig.LocalAuthorizeOffline ? "true":"false"); ConfigKeyCount++;

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"StopTransactionOnInvalidId\",\"readonly\":false,\"value\":\"%s\"},",
			ChrgConfig.StopTransactionOnInvalidId ? "true":"false"); ConfigKeyCount++;

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"LocalAuthListEnabled\",\"readonly\":false,\"value\":\"%s\"},",
			ChrgConfig.LocalAuthListEnabled ? "true":"false"); ConfigKeyCount++;

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"ClockAlignedDataInterval\",\"readonly\":false,\"value\":\"%u\"},",
			ChrgConfig.ClockAlignedDataInterval); ConfigKeyCount++;

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"ConnectionTimeOut\",\"readonly\":false,\"value\":\"%u\"},",
			ChrgConfig.ConnectionTimeOut); ConfigKeyCount++;

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"HeartbeatInterval\",\"readonly\":false,\"value\":\"%u\"},",
			ChrgConfig.HeartbeatInterval); ConfigKeyCount++;

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"LoadBalancing\",\"readonly\":false,\"value\":\"%s\"},",              // Load Balancing Key // In testing
			ChrgConfig.LoadBalancing ? "true":"false"); ConfigKeyCount++;

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"AuthorizeRemoteTxRequests\",\"readonly\":false,\"value\":\"%s\"},",
			ChrgConfig.AuthorizeRemoteTxRequests ? "true":"false"); ConfigKeyCount++;

//	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"LocalPreAuthorize\",\"readonly\":false,\"value\":\"%s\"},",
//			ChrgConfig.LocalPreAuthorize ? "true":"false"); ConfigKeyCount++;

//	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"MaxEnergyOnInvalidId\",\"readonly\":false,\"value\":\"%d\"},",
//			ChrgConfig.MaxEnergyOnInvalidId);  ConfigKeyCount++;     /*****optional*****/

	//sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"MeterValuesAlignedDataMaxLength\",\"readonly\":true,\"value\":\"%d\"},",
			//ChrgConfig.MeterValuesAlignedDataMaxLength);  ConfigKeyCount++;   /*****optional*****/

//	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"MeterValuesAlignedData\",\"readonly\":false,\"value\":\"%s\"},",
//						"Null");/* ChrgConfig.MeterValuesAlignedData); */  ConfigKeyCount++;

	//sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"MeterValuesSampledDataMaxLength\",\"readonly\":true,\"value\":\"%u\"},",
			//ChrgConfig.MeterValuesSampledDataMaxLength);  ConfigKeyCount++; /*****optional*****/

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"MeterValuesSampledData\",\"readonly\":true,\"value\":\"%s\"},",
			"Energy.Active.Import.Register,Voltage,Temperature,Current.Import");/* ChrgConfig.MeterValuesSampledData); */  ConfigKeyCount++;

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"MeterValueSampleInterval\",\"readonly\":false,\"value\":\"%u\"},",
			ChrgConfig.MeterValueSampleInterval); ConfigKeyCount++;

//	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"NumberOfConnectors\",\"readonly\":true,\"value\":\"%u\"},",	2); ConfigKeyCount++;

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"ResetRetries\",\"readonly\":false,\"value\":\"%u\"},",
			ChrgConfig.ResetRetries);   ConfigKeyCount++;

//	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"ConnectorPhaseRotation\",\"readonly\":true,\"value\":\"%s\"},",
//			"NotApplicable");/*ChrgConfig.ConnectorPhaseRotation);*/ ConfigKeyCount++;

//	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"MinimumStatusDuration\",\"readonly\":false,\"value\":\"%d\"},",
//			ChrgConfig.MinimumStatusDuration);   ConfigKeyCount++;    /*****optional*****/

//	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"ConnectorPhaseRotationMaxLength\",\"readonly\":true,\"value\":\"%s\"},",
//			ChrgConfig.ConnectorPhaseRotationMaxLength); ConfigKeyCount++; /*****optional*****/

//	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"StopTxnAlignedDataMaxLength\",\"readonly\":true,\"value\":\"%d\"},",
//			ChrgConfig.StopTxnAlignedDataMaxLength); ConfigKeyCount++;  /*****optional*****/

//	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"StopTxnAlignedData\",\"readonly\":false,\"value\":\"%s\"},",
//			"idTag,meterStop,timestamp,transactionId,reason"); /* ChrgConfig.StopTxnAlignedData); */ ConfigKeyCount++;

//	//sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"StopTxnSampledDataMaxLength\",\"readonly\":true,\"value\":\"%d\"},",
//			//ChrgConfig.StopTxnSampledDataMaxLength); ConfigKeyCount++;  /*****optional*****/

	//	//sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"WebSocketPingInterval\",\"readonly\":false,\"value\":\"%d\"},",
	//			//ChrgConfig.WebSocketPingInterval);   ConfigKeyCount++;  /*****optional*****/

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"StopTxnSampledData\",\"readonly\":true,\"value\":\"%s\"},",
			"meterStop,timestamp,transactionId,reason,idTag,transactionData,");/* ChrgConfig.StopTxnSampledData); */   ConfigKeyCount++;

	ChrgConfig.SupportedFeatureProfilesMaxLength = TDPCountGun1;    // Profiles Max Length
	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"SupportedFeatureProfilesMaxLength\",\"readonly\":true,\"value\":\"%u\"},",
			ChrgConfig.SupportedFeatureProfilesMaxLength); ConfigKeyCount++; /*****optional*****/

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"SupportedFeatureProfiles\",\"readonly\":true,\"value\":\"%s\"},",
			"Core,FirmwareManagement,SmartCharging,RemoteTrigger,LocalAuthListManagement");/* ChrgConfig.SupportedFeatureProfiles); */ ConfigKeyCount++;

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"TransactionMessageAttempts\",\"readonly\":false,\"value\":\"%u\"},",
			ChrgConfig.TransactionMessageAttempts); ConfigKeyCount++;

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"TransactionMessageRetryInterval\",\"readonly\":false,\"value\":\"%u\"},",
			ChrgConfig.TransactionMessageRetryInterval); ConfigKeyCount++;

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"LocalAuthListMaxLength\",\"readonly\":true,\"value\":\"%u\"},",
			LOCAL_LIST_COUNT); ConfigKeyCount++;  //ChrgConfig.LocalAuthListMaxLength

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"SendLocalListMaxLength\",\"readonly\":true,\"value\":\"%u\"},",
			SEND_LOCAL_LIST_COUNT ); ConfigKeyCount++;   //ChrgConfig.SendLocalListMaxLength

	ChrgConfig.ChargeProfileMaxStackLevel = TDPCountGun1;
	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"ChargeProfileMaxStackLevel\",\"readonly\":true,\"value\":\"%u\"},",
			ChrgConfig.ChargeProfileMaxStackLevel); ConfigKeyCount++;

	ChrgConfig.ChargingScheduleMaxPeriods = SSPCount;
	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"ChargingScheduleMaxPeriods\",\"readonly\":true,\"value\":\"%lu\"},",
			(unsigned long)ChrgConfig.ChargingScheduleMaxPeriods); ConfigKeyCount++;

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"ChargingScheduleAllowedChargingRateUnit\",\"readonly\":true,\"value\":\"%s\"},",
			"current"); /* ChrgConfig.ChargingScheduleAllowedChargingRateUnit); */   ConfigKeyCount++;  //,power

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"MaxChargingProfilesInstalled\",\"readonly\":true,\"value\":\"%u\"},",
			ChrgConfig.MaxChargingProfilesInstalled); ConfigKeyCount++;

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"FreeVendMode\",\"readonly\":false,\"value\":\"%s\"},",
			ChrgConfig.FreeVendMode ? "true":"false"); ConfigKeyCount++;

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"WireFault\",\"readonly\":false,\"value\":\"%s\"},",
			EEPROMConfiguration.WireFault ? "true":"false"); ConfigKeyCount++;

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"DoorFault\",\"readonly\":false,\"value\":\"%s\"},",
			EEPROMConfiguration.DoorFault ? "true":"false"); ConfigKeyCount++;

//	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"ZP\",\"readonly\":true,\"value\":\"%s\"},",
//			ChrgConfig.ZP ? "true":"false"); ConfigKeyCount++;

//	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"FUFT\",\"readonly\":false,\"value\":\"%s\"},",
//			FirmTest ? "true":"false"); ConfigKeyCount++;

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"InfoPage\",\"readonly\":false,\"value\":\"%u\"},",
			Chrg1State.InfopageSet); ConfigKeyCount++;

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"PlugInTimeout\",\"readonly\":false,\"value\":\"%u\"},",
			ChrgConfig.PluginTimeout); ConfigKeyCount++;

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"WireChkPeriod\",\"readonly\":false,\"value\":\"%u\"},",
			ChrgConfig.WireChkPeriod); ConfigKeyCount++;


	sprintf(jsonstr + strlen(jsonstr),
	        "{\"key\":\"HelplineNo\",\"readonly\":false,\"value\":\"%s\"},",
			ChrgConfig.HelplineNo); ConfigKeyCount++;


	/*=====================================================================================================*/
	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"ParkingPaid\",\"readonly\":false,\"value\":\"%s\"},",
			ChrgConfig.ParkingPaid ? "true":"false"); ConfigKeyCount++;
	/*=====================================================================================================*/
	/*------------------------------------------------------------------------------------------------------------------------------------*/
	// Meter value Calibration Count Key
/*
	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"CalibrationKeyDetectionCount\",\"readonly\":true,\"value\":\"%u\"},",
			EEPROMConfiguration.CalibrationKeyDetectionCount); ConfigKeyCount++;

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"MeterCalibrationCount\",\"readonly\":true,\"value\":\"%u\"},",
			EEPROMConfiguration.Meter_CalibrationCount); ConfigKeyCount++;
*/

	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"TotalMeterValue\",\"readonly\":true,\"value\":\"%.1f\"},",
			EEPROMConfiguration.TotalMeterValue); ConfigKeyCount++;

	/*------------------------------------------------------------------------------------------------------------------------------------*/
	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"GSMAcknowledgeTimeout\",\"readonly\":false,\"value\":\"%u\"},",
			EEPROMConfiguration.GSMAcknowledgeTimeout); ConfigKeyCount++;

	/*------------------------------------------------------------------------------------------------------------------------------------*/
	/*Default messages Interval*/
	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"DefaultMessagesInterval\",\"readonly\":false,\"value\":\"%u\"},",
			EEPROMConfiguration.DefaultInterval); ConfigKeyCount++;

	/*------------------------------------------------------------------------------------------------------------------------------------*/
	/*GSM Module Reboot TimeOut*/
	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"GSMRebootTimeOut\",\"readonly\":false,\"value\":\"%u\"},",
			ChrgConfig.GsmResetTimeOut); ConfigKeyCount++;

	/*------------------------------------------------------------------------------------------------------------------------------------*/
	/*OCPP Protocol select flag*/
	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"OCPPProtocol\",\"readonly\":false,\"value\":\"%s\"},",
			EEPROMConfiguration.P_OCPP_Ver ? "OCPP2.0.1":"OCPP1.6"); ConfigKeyCount++;
	/*------------------------------------------------------------------------------------------------------------------------------------*/
	/*Default messages Interval*/
	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"CurrentLimit\",\"readonly\":false,\"value\":\"%u\"},",
			EEPROMConfiguration.CH1CurrentLimit); ConfigKeyCount++;

	/*Default messages Interval*/
	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"FirmKey\",\"readonly\":false,\"value\":\"%u\"},",
			ChrgConfig.FirmwareKey); ConfigKeyCount++;

//	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"ESP32Enable\",\"readonly\":false,\"value\":\"%s\"},",
//			(!ChrgConfig.Config) ? "true":"false"); ConfigKeyCount++;

	ChrgConfig.GetConfigurationMaxKeys = ++ConfigKeyCount;
	sprintf(jsonstr+strlen(jsonstr),"{\"key\":\"GetConfigurationMaxKeys\",\"readonly\":true,\"value\":\"%u\"}",
			ChrgConfig.GetConfigurationMaxKeys );
	sprintf(jsonstr+strlen(jsonstr),"]}]");
	/*printf("%s\r\n", jsonstr);*/
	/*-----------------------------------------------------------------------------------------------------------------------------------*/
	wsPack->plength = strlen((char *)wsPack->payload); if(Ocppdebug){ printf("<--- %s --->\r\n",(char *)wsPack->payload); }
	/*---------------------------------------------------------------------------------------------------------*/
	if(QsendToWebSocket(wsPack)){ printf("<--- GetConfig Response Sent --->\r\n");	return 1; }
	return 0;
}

/****************************************************************************************************************************************/
/***************************************************** Send HeartBeat *******************************************************************/
/****************************************************************************************************************************************/
void SendHeartBeat(WebSock * wsPack)
{
	uint32_t rmask = 0;
	HAL_RNG_GenerateRandomNumber(&hrng, &rmask);
	wsPack->wsopcode = TEXT1;
	wsPack->maskKey = rmask;
	wsPack->pmask = MASK_SET;
	char *jsonstr = (char *)wsPack->payload;
	HAL_RNG_GenerateRandomNumber(&hrng, &wsPack->Ocppmsgid);
	sprintf(jsonstr,"[2,\"%lu\",\"Heartbeat\",{}]",(unsigned long)wsPack->Ocppmsgid);

	/*---------------------------------------------------------------------------------------------------------*/
	wsPack->plength = strlen(jsonstr);
	if(Ocppdebug)
	{
		RTC_DateTypeDef Date; RTC_TimeTypeDef Time;
		HAL_RTC_GetTime(&hrtc, &Time, RTC_FORMAT_BIN);
		HAL_RTC_GetDate(&hrtc, &Date, RTC_FORMAT_BIN);
		printf("<-- 20%02d-%02d-%02dT%02d:%02d:%02d.%04luZ -->\r\n<--- %s --->\r\n",
				Date.Year,Date.Month,Date.Date, Time.Hours, Time.Minutes, Time.Seconds, Time.SubSeconds,jsonstr);
	}
	/*---------------------------------------------------------------------------------------------------------*/
	if(QsendToWebSocket(wsPack)){ printf("<--- HearBeat Sent --->\r\n"); UpdateLogInSDCard((char *)jsonstr); }
	/*---------------------------------------------------------------------------------------------------------*/
}


/****************************************************************************************************************************************/
/**************************************************** Authorize Request *****************************************************************/
/****************************************************************************************************************************************/
void AuthorizeRequest(ChrgState *chst, WebSock * wsPack)
{
	uint32_t rmask = 0; HAL_RNG_GenerateRandomNumber(&hrng, &rmask);
	wsPack->wsopcode = TEXT1;
	wsPack->maskKey = rmask;
	wsPack->pmask = MASK_SET;
	char *jsonstr = (char *)wsPack->payload;
	HAL_RNG_GenerateRandomNumber(&hrng, &wsPack->Ocppmsgid);
	/*---------------------------------------------------------------------------------------------------------*/
	sprintf(jsonstr,"[2,\"%lu\",",(unsigned long)wsPack->Ocppmsgid);
	sprintf(jsonstr+strlen(jsonstr),"\"Authorize\",{\"idTag\":\"%s\"",chst->RfidTag);                    /* string 20 byte*/
	sprintf(jsonstr+strlen(jsonstr),"}]");

	sprintf(RFID_Gbuf, "%s", chst->RfidTag);
	/*---------------------------------------------------------------------------------------------------------*/
	wsPack->plength = strlen(jsonstr); if(Ocppdebug){ printf("<--- %s --->\r\n",jsonstr); }
	/*---------------------------------------------------------------------------------------------------------*/
	if(QsendToWebSocket(wsPack)){ printf("<--- Authorize Sent --->\r\n"); UpdateLogInSDCard((char *)jsonstr); }
	/*---------------------------------------------------------------------------------------------------------*/
}

/****************************************************************************************************************************************/
/**************************************************** Send Meter value ******************************************************************/
/****************************************************************************************************************************************/
void SendMetervaluePacket(OcppSession *ocs, ChrgState *chst, WebSock * wsPack, uint8_t contexttype)
{
	uint32_t rmask = 0; HAL_RNG_GenerateRandomNumber(&hrng, &rmask);
	wsPack->wsopcode = TEXT1;
	wsPack->maskKey = rmask;
	wsPack->pmask = MASK_SET;
	char *jsonstr = (char *)wsPack->payload;
	HAL_RNG_GenerateRandomNumber(&hrng, &wsPack->Ocppmsgid);
	RTC_DateTypeDef Date; RTC_TimeTypeDef Time;
	HAL_RTC_GetTime(&hrtc, &Time, RTC_FORMAT_BIN);
	HAL_RTC_GetDate(&hrtc, &Date, RTC_FORMAT_BIN);
//
//	float acV = chst->ACvoltage;
//	float acI = chst->ACcurrent;
//	float nTmp = chst->ntctemperature;

	float acV = EvStatus.MeterVoltage;
	float acI = EvStatus.MeterCurrent;
	float nTmp = EvStatus.Temperature;
	float nPwr = EvStatus.SessionTkwh * 1000;
	uint8_t Ofc = CurrentAllocation_Lim;

	if((nTmp > 999)||(nTmp < -999)){ nTmp = 0; }    // todo
	if((acV > 440)||(acV < 0)){ acV = 0; }
	if((acI > 200)||(acI < 0)){ acI = 0; }

	chst->connectorid = 1;
	sprintf(jsonstr,"[2,\"%lu\",",(unsigned long)wsPack->Ocppmsgid);
	sprintf(jsonstr+strlen(jsonstr),"\"MeterValues\",{\"connectorId\":%u,",chst->connectorid);
	if (contexttype != Trigger)//((TriggerMsg != TrigM1_Value) && (TriggerMsg != TrigM2_Value))
	{
		sprintf(jsonstr+strlen(jsonstr),"\"transactionId\": %lu,",(unsigned long)ocs->transactionId);
	}
	sprintf(jsonstr+strlen(jsonstr),"\"meterValue\":[{\"timestamp\":\"20%02d-%02d-%02dT%02d:%02d:%02d.%04luZ\",",
				Date.Year,Date.Month,Date.Date, Time.Hours, Time.Minutes, Time.Seconds, Time.SubSeconds);
	sprintf(jsonstr+strlen(jsonstr),"\"sampledValue\":[{\"value\":\"%lu\",",EvStatus.TotalPowerConsumeWh);

	sprintf(jsonstr+strlen(jsonstr),"\"context\":\"Sample.%s\",\"format\":\"Raw\",\"measurand\":\"Energy.Active.Import.Register\","
									 "\"location\":\"Outlet\",\"unit\": \"Wh\"},",GetConextStr(contexttype));

	sprintf(jsonstr+strlen(jsonstr),"{\"value\":\"%0.2f\",",acV);
	sprintf(jsonstr+strlen(jsonstr),"\"context\":\"Sample.%s\",\"measurand\":\"Voltage\",\"phase\":\"L1\",\"unit\":\"V\"},",GetConextStr(contexttype));

	sprintf(jsonstr+strlen(jsonstr),"{\"value\":\"%0.1f\",",nPwr);
	sprintf(jsonstr+strlen(jsonstr),"\"context\":\"Sample.%s\",\"measurand\":\"Power.Active.Import\",\"location\":\"Outlet\",\"unit\":\"Wh\"},",GetConextStr(contexttype));

	sprintf(jsonstr+strlen(jsonstr),"{\"value\":\"%0.1f\",",nTmp);
	sprintf(jsonstr+strlen(jsonstr),"\"context\":\"Sample.%s\",\"measurand\":\"Temperature\",\"location\":\"Body\",\"unit\":\"Celsius\"},",GetConextStr(contexttype));

	sprintf(jsonstr+strlen(jsonstr),"{\"value\":\"%0.1f\",",acI);
	sprintf(jsonstr+strlen(jsonstr),"\"context\":\"Sample.%s\",\"measurand\":\"Current.Import\",\"location\":\"Outlet\",\"unit\":\"A\"},",GetConextStr(contexttype));

	sprintf(jsonstr+strlen(jsonstr),"{\"value\":\"%lu\",",Ofc);
	sprintf(jsonstr+strlen(jsonstr),"\"context\":\"Sample.%s\",\"measurand\":\"Current.Offered\",\"location\":\"Outlet\",\"unit\":\"A\"}]}]}]",GetConextStr(contexttype));



	/*---------------------------------------------------------------------------------------------------------*/
	wsPack->plength = strlen(jsonstr); if(Ocppdebug){ printf("<--- %s --->\r\n",jsonstr); }
	/*---------------------------------------------------------------------------------------------------------*/
	if(QsendToWebSocket(wsPack)){ printf("<--- Connector %d Meter Value Sent --->\r\n",chst->connectorid); UpdateLogInSDCard((char *)jsonstr);}
	/*---------------------------------------------------------------------------------------------------------*/
}

/****************************************************************************************************************************************/
/**************************************************** Send Meter value ******************************************************************/
/****************************************************************************************************************************************/
void SendTriggerMetervaluePacket(OcppSession *ocs, ChrgState *chst, WebSock * wsPack, uint8_t contexttype)
{
	uint32_t rmask = 0; HAL_RNG_GenerateRandomNumber(&hrng, &rmask);
	wsPack->wsopcode = TEXT1;
	wsPack->maskKey = rmask;
	wsPack->pmask = MASK_SET;
	char *jsonstr = (char *)wsPack->payload;
	HAL_RNG_GenerateRandomNumber(&hrng, &wsPack->Ocppmsgid);
	RTC_DateTypeDef Date; RTC_TimeTypeDef Time;
	HAL_RTC_GetTime(&hrtc, &Time, RTC_FORMAT_BIN);
	HAL_RTC_GetDate(&hrtc, &Date, RTC_FORMAT_BIN);

//	float acV = chst->ACvoltage;
//	float acI = chst->ACcurrent;
//	float nTmp = chst->ntctemperature;
//	float nPwr = EvStatus.MeterCurrent*EvStatus.MeterVoltage;

	float acV = EvStatus.MeterVoltage;
	float acI = EvStatus.MeterCurrent;
	float nTmp = EvStatus.Temperature;
	float nPwr = EvStatus.SessionTkwh * 1000;
	uint8_t Ofc = CurrentAllocation_Lim;


	if((nTmp > 999)||(nTmp < -999)){ nTmp = 0; }    // todo
	if((acV > 440)||(acV < 0)){ acV = 0; }
	if((acI > 200)||(acI < 0)){ acI = 0; }

	sprintf(jsonstr,"[2,\"%lu\",",(unsigned long)wsPack->Ocppmsgid);
	sprintf(jsonstr+strlen(jsonstr),"\"MeterValues\",{\"connectorId\":%u,",chst->connectorid);

	sprintf(jsonstr+strlen(jsonstr),"\"meterValue\":[{\"timestamp\":\"20%02d-%02d-%02dT%02d:%02d:%02d.%04luZ\",",
				Date.Year,Date.Month,Date.Date, Time.Hours, Time.Minutes, Time.Seconds, Time.SubSeconds);
	sprintf(jsonstr+strlen(jsonstr),"\"sampledValue\":[{\"value\":\"%lu\",",EvStatus.TotalPowerConsumeWh);

	sprintf(jsonstr+strlen(jsonstr),"\"context\":\"Sample.%s\",\"format\":\"Raw\",\"measurand\":\"Energy.Active.Import.Register\","
									 "\"location\":\"Outlet\",\"unit\": \"Wh\"},",GetConextStr(contexttype));

	sprintf(jsonstr+strlen(jsonstr),"{\"value\":\"%0.2f\",",acV);
	sprintf(jsonstr+strlen(jsonstr),"\"context\":\"Sample.%s\",\"measurand\":\"Voltage\",\"phase\":\"L1\",\"unit\":\"V\"},",GetConextStr(contexttype));

	sprintf(jsonstr+strlen(jsonstr),"{\"value\":\"%0.1f\",",nPwr);
	sprintf(jsonstr+strlen(jsonstr),"\"context\":\"Sample.%s\",\"measurand\":\"Power.Active.Import\",\"location\":\"Outlet\",\"unit\":\"Wh\"},",GetConextStr(contexttype));

	sprintf(jsonstr+strlen(jsonstr),"{\"value\":\"%0.1f\",",nTmp);
	sprintf(jsonstr+strlen(jsonstr),"\"context\":\"Sample.%s\",\"measurand\":\"Temperature\",\"location\":\"Body\",\"unit\":\"Celsius\"},",GetConextStr(contexttype));

	sprintf(jsonstr+strlen(jsonstr),"{\"value\":\"%0.1f\",",acI);
	sprintf(jsonstr+strlen(jsonstr),"\"context\":\"Sample.%s\",\"measurand\":\"Current.Import\",\"location\":\"Outlet\",\"unit\":\"A\"},",GetConextStr(contexttype));

	sprintf(jsonstr+strlen(jsonstr),"{\"value\":\"%lu\",",Ofc);
	sprintf(jsonstr+strlen(jsonstr),"\"context\":\"Sample.%s\",\"measurand\":\"Current.Offered\",\"location\":\"Body\",\"unit\":\"A\"}]}]}]",GetConextStr(contexttype));
	/*---------------------------------------------------------------------------------------------------------*/
	wsPack->plength = strlen(jsonstr); if(Ocppdebug){ printf("<--- %s --->\r\n",jsonstr); }
	/*---------------------------------------------------------------------------------------------------------*/
	if(QsendToWebSocket(wsPack)){ printf("<--- Connector %d Meter Value Sent --->\r\n",chst->connectorid); UpdateLogInSDCard((char *)jsonstr);}
	/*---------------------------------------------------------------------------------------------------------*/
}

/****************************************************************************************************************************************/
/***************************************************** Parse ResetMessage ***************************************************************/
/****************************************************************************************************************************************/
void ParseResetMessage(char *jsonstr, WebSock * wsPack)
{
	switch(wsPack->OcppPrt)	{
	case ocpp1_6:
		if(strstr(jsonstr,"Soft"))
		{
			/*---------------------------------------------------------------------------------------------------------*/
			if (Chrg1State.chargerstate == Charging)
			{
				Conn1OcppSes.StopReason = SoftReset;
				Chrg1State.StateFlags |= STOPCHARGE;
				Preparing_Flag = 0; // Stop Trans
			}
			if (Chrg2State.chargerstate == Charging)
			{
				Conn2OcppSes.StopReason = SoftReset;
				Chrg2State.StateFlags |= STOPCHARGE;
				Preparing_Flag = 0; // Stop Trans
			}
			if (PrimServer.Status ==  Pending) { PrimServer.ResponseTout = 0; }
				ChrgNState.StateFlags |= SOFTRESET;
			/*---------------------------------------------------------------------------------------------------------*/
			ChrgNStateSecSer.LastStatus = RESET;
			Chrg1StateSecSer.LastStatus = RESET;
			Chrg2StateSecSer.LastStatus = RESET;
			SecServer.ServerState = BootNotif;
			/*---------------------------------------------------------------------------------------------------------*/
			SecServer.HartbeatTimer = 0;
			PrimServer.HartbeatTimer = 0;
			/*---------------------------------------------------------------------------------------------------------*/
		}
		else if(strstr(jsonstr,"Hard"))
		{
			/*---------------------------------------------------------------------------------------------------------*/
			if (Chrg1State.chargerstate == Charging)
			{
				Conn1OcppSes.StopReason = HardReset;
				Chrg1State.StateFlags |= STOPCHARGE;
				Preparing_Flag = 0; // Stop Trans
			}
			if (Chrg2State.chargerstate == Charging)
			{
				Conn2OcppSes.StopReason = HardReset;
				Chrg2State.StateFlags |= STOPCHARGE;
				Preparing_Flag = 0; // Stop Trans
			}
			else if ((Chrg2State.chargerstate != Charging) && (Chrg1State.chargerstate != Charging))
			{
				ChrgNState.falutcode = NoError;
			}
			/*---------------------------------------------------------------------------------------------------------*/
			ChrgNState.StateFlags |= HARDRESET;
			/*---------------------------------------------------------------------------------------------------------*/
			SecServer.HartbeatTimer = 0;
			PrimServer.HartbeatTimer = 0;
			/*---------------------------------------------------------------------------------------------------------*/
		}
		SendResponse(wsPack,Accepted);
		break;

	case ocpp2_0_1:
		int evseId = 0;			// default value
		char *pos = strstr(jsonstr, "evseId\": ");
		sscanf(pos, "%d", &evseId);

		if (strstr(jsonstr, "Immediate"))	{
			if (evseId == 0)	{
				// full system immediate reset
			} else {
				// specific evse immediate reset
			}
		}
		else if (strstr(jsonstr, "OnIdle"))	{
			if (evseId == 0)	{
				// full system on idle reset
			} else {
				// specific evse on idle reset
			}
		}

	default:
		printf("ERROR - Wrong OCPP Protocol Version Selected\n");
	}
}

/****************************************************************************************************************************************/
/*************************************************** Get Diagnostics Response  **********************************************************/
/****************************************************************************************************************************************/
void DiagnosticsResponse(WebSock * wsPack,char *filename)
{
	uint32_t rmask = 0; HAL_RNG_GenerateRandomNumber(&hrng, &rmask);
	wsPack->wsopcode = TEXT1;
	wsPack->maskKey = rmask;
	wsPack->pmask = MASK_SET;

	if(strstr(filename,"ZD")) {	sprintf((char *)wsPack->payload, "[3,\"%s\",{\"fileName\":\"%s\"}]", wsPack->Servmsgid, filename);  }
	else	{  sprintf((char *)wsPack->payload, "[3,\"%s\",{}]", wsPack->Servmsgid);  }
	wsPack->plength = strlen((char *)wsPack->payload); if(Ocppdebug){ printf("<--- %s --->\r\n",(char *)wsPack->payload); }
	/*---------------------------------------------------------------------------------------------------------*/
	if(QsendToWebSocket(wsPack)){ printf("<--- Diagnostics Response Sent --->\r\n"); }
	/*---------------------------------------------------------------------------------------------------------*/
}

/****************************************************************************************************************************************/
/****************************************************** Parse Data Transfer *************************************************************/
/****************************************************************************************************************************************/
//[2,\"154311693213553022:GD\0,\"GetDiagnostics\",{\"location\":\"ftp://ftpuser:EVG123!#UsReGvE@share.evgateway.com:21/Diagnosticsfile/zmtrc002/\",\"retries\":3,\"retryInterval\":20,\"startTime\":\"2023-08-22T18:30:00Z\",\"stopTime\":\"2023-08-27T18:30:00Z\"}]

void ParseGetDiagnosticsMessage(char *jsonstr, WebSock * wsPack)
{
	char * pstr = strstr(jsonstr,"location");
	uint16_t filelen = ReadDiagFileLength();
	if((pstr) && (filelen > 10))
	{
		/*---------------------------------------------------------------------------------------------------------*/
		if(strstr(jsonstr,"ftp") != 0)
		{
			char * eurl = strstr(pstr,"ftp");
		    for (uint16_t i =  0;i <= sizeof(GetDiagnostics.location);i++)
		    {
		    	GetDiagnostics.location[i] = *eurl++;
		    	if(GetDiagnostics.location[i] == '\"') { GetDiagnostics.location[i] = 0;  break; }
		    }
		    GetDiagnostics.urltype = FTP;
		}
		/*---------------------------------------------------------------------------------------------------------*/

		else if(strstr(pstr,"https") != 0)
		{
			char * eurl = strstr(pstr,"http");
		    for (uint16_t i =  0;i <= 1690;i++)
		    {
		    	GetDiagnostics.location[i] = *eurl++;
		    	if(GetDiagnostics.location[i] == '\"') { GetDiagnostics.location[i] = 0;  break; }
		    }
		    GetDiagnostics.urltype = HTTPS;
		}
		/*---------------------------------------------------------------------------------------------------------*/

		pstr = strstr(jsonstr,"retries");
		if(strstr(pstr,"retries"))
		{
			unsigned int du = 0;
	  		sscanf(pstr+9,"%u",&du);
	  		GetDiagnostics.retries = du;
		}
		else { GetDiagnostics.retries = 2; }
		/*---------------------------------------------------------------------------------------------------------*/

		pstr = strstr(jsonstr,"retryInterval");
		if(strstr(pstr,"retryInterval"))
		{
			unsigned int du = 0;
	  		sscanf(pstr+15,"%u",&du);
	  		GetDiagnostics.retryInterval = du;
		}
		else { GetDiagnostics.retryInterval = 10; }
		/*---------------------------------------------------------------------------------------------------------*/

		if(strstr(pstr,"startTime"))
		{
			// write code here
			pstr = strstr(jsonstr,"startTime");
		}
		/*---------------------------------------------------------------------------------------------------------*/

		if(strstr(pstr,"stopTime"))
		{
			// write code here
			pstr = strstr(jsonstr,"stopTime");
		}
		/*---------------------------------------------------------------------------------------------------------*/

		if(GetDiagnostics.urltype == HTTPS)      /*remove after https implementation*/
		{
			//SendResponse(wsPack,NotSupported);
			RTC_DateTypeDef Date; RTC_TimeTypeDef Time;                               /*Get Date And Time*/
			HAL_RTC_GetTime(&hrtc, &Time, RTC_FORMAT_BIN); HAL_RTC_GetDate(&hrtc, &Date, RTC_FORMAT_BIN);
			sprintf(GetDiagnostics.fileName,"ZD%u%u%u%u.txt",Date.Date,Date.Month,Time.Hours,Time.Minutes);
			ChrgNState.DiagnosState = D_Uploading;
			ChrgNStateSecSer.DiagnosState = D_Uploading;
		}
		else if (( filelen > 10) && (GetDiagnostics.urltype != 0))
		{
			RTC_DateTypeDef Date; RTC_TimeTypeDef Time;                               /*Get Date And Time*/
			HAL_RTC_GetTime(&hrtc, &Time, RTC_FORMAT_BIN); HAL_RTC_GetDate(&hrtc, &Date, RTC_FORMAT_BIN);
			sprintf(GetDiagnostics.fileName,"ZD%u%u%u%u.txt",Date.Date,Date.Month,Time.Hours,Time.Minutes);
			ChrgNState.DiagnosState = D_Uploading;
			ChrgNStateSecSer.DiagnosState = D_Uploading;
		}
		/*---------------------------------------------------------------------------------------------------------*/

		if (ChrgNState.DiagnosState == D_Uploading){
			DiagnosticsResponse(wsPack,(char *)GetDiagnostics.fileName);
		}
		else {
			memset(GetDiagnostics.fileName,0,sizeof(GetDiagnostics.fileName));   /*Empty diagnostic file name*/
			DiagnosticsResponse(wsPack,(char *)GetDiagnostics.fileName);
		}
	}
	else
	{
		memset(GetDiagnostics.fileName,0,sizeof(GetDiagnostics.fileName));   /*Empty diagnostic file name*/
		DiagnosticsResponse(wsPack,(char *)GetDiagnostics.fileName);
	}
}
/****************************************************************************************************************************************/
/****************************************************** Parse Clear Cache ***************************************************************/
/****************************************************************************************************************************************/
void ParseClearCacheMessage(char *jsonstr, WebSock * wsPack)
{
	char * pstr = strstr(jsonstr,"ClearCache");
	if(pstr)	{
		ClearCache();
		SendResponse(wsPack,Accepted);
	}
	else  { SendResponse(wsPack,Rejected);  }
}
/****************************************************************************************************************************************/
/******************************************** Parse GetLocalListVersionMessage **********************************************************/
/****************************************************************************************************************************************/
/*
* [2,\"645dd1d22e570515ce765d5e\0,\"GetLocalListVersion\",{}]
*
* */
void ParseGetLocalListVersionMessage(char *jsonstr, WebSock * wsPack)
{
	if(LocalIDTagListInfo.listVersion != 0) 	{	ResponseLocalListVersion(wsPack);	}
	else	{  SendResponse(wsPack,Rejected);	}
}
/****************************************************************************************************************************************/
/*********************************************** Response Local List Version ************************************************************/
/****************************************************************************************************************************************/
void ResponseLocalListVersion(WebSock * wsPack)
{
	uint32_t rmask = 0; HAL_RNG_GenerateRandomNumber(&hrng, &rmask);
	wsPack->wsopcode = TEXT1;
	wsPack->maskKey = rmask;
	wsPack->pmask = MASK_SET;
	sprintf((char *)wsPack->payload, "[3,\"%s\",{\"listVersion\":%lu}]", wsPack->Servmsgid, ChrgConfig.LocalAuthListVersion);
	wsPack->plength = strlen((char *)wsPack->payload); if(Ocppdebug){ printf("<--- %s --->\r\n",(char *)wsPack->payload); }
	/*---------------------------------------------------------------------------------------------------------*/
	if(QsendToWebSocket(wsPack)){ printf("<--- Local List Version Response Sent --->\r\n"); }
	/*---------------------------------------------------------------------------------------------------------*/
}
/****************************************************************************************************************************************/
/****************************************************** Parse Local list ***************************************************************/
/****************************************************************************************************************************************/
void ParseSendLocalListMessage(char *jsonstr, WebSock * wsPack)
{
	uint8_t keycount = 255;
	uint8_t UpdateType = 0;
	/*---------------------------------------------------------------------------------------------------------*/
	if(strstr(jsonstr,"SendLocalList") != 0)
	{
	    char * pstr = strstr(jsonstr,"SendLocalList");
	    /*---------------------------------------------------------------------------------------------------------*/
		if(strstr(jsonstr,"updateType") != 0)
		{
			char * pstr = strstr(jsonstr,"updateType");
			if(strstr(pstr,"Differential") != 0){ UpdateType = Differential; }
			else if(strstr(pstr,"Full") != 0){ UpdateType = Full; }
			keycount++;
		}
		if(strstr(jsonstr,"listVersion") != 0)
		{
			char * pstr = strstr(jsonstr,"listVersion");
			float du = 0;
			sscanf(pstr+13,"%f",&du);
			LocalIDTagListInfo.listVersion = du;
			keycount++;
		}
		/*---------------------------------------------------------------------------------------------------------*/
		if (UpdateType == Differential)
		{
			ChrgConfig.LocalAuthListVersion = LocalIDTagListInfo.listVersion;
		    if(UpdateIDTag((char *)pstr))   {  keycount++; }
		}
		else if (UpdateType == Full)
		{
			ChrgConfig.LocalAuthListVersion = LocalIDTagListInfo.listVersion;
		    if(UpdateIDTag((char *)pstr))   {  keycount++; }
		}
//		if(ChrgConfig.LocalAuthListVersion != LocalIDTagListInfo.listVersion)
//		{
//			ChrgConfig.LocalAuthListVersion = LocalIDTagListInfo.listVersion;
//		    if(UpdateIDTag((char *)pstr))   {  keycount++; }
//		}
//		else { keycount = 0; printf("<---- Rejected Due to Same Local List Version ---> \r\n");}
	}
	/*---------------------------------------------------------------------------------------------------------*/
	if ((keycount >= 1)&&(keycount <= 10)) { SendResponse(wsPack,Accepted);   SaveAuthList(); SaveConfiguration(); }     /*Save local list in flash*/
	else if(keycount == 0) {	SendResponse(wsPack,Rejected);  }
	else if(keycount == 255) { SendResponse(wsPack,NotSupported); }
	/*---------------------------------------------------------------------------------------------------------*/
}


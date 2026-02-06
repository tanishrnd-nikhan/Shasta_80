/*
 * ChatgState.c
 *
 *  Created on: Dec 5, 2024
 *      Author: Ankit
 */

#include"main.h"
#include"Variable.h"
#include"Dwin.h"
#include"Wifi_Handler.h"


/*---------------------------------------------------------------------------------------------------------*/
#define 	Chrgdebug 	1 // Chrgdebug print enable / disable
/*---------------------------------------------------------------------------------------------------------*/
ChrgState ChrgNState = {0}, ChrgNStateSecSer = {0};
ChrgState Chrg1State = {0}, Chrg1StateSecSer = {0};
ChrgState Chrg2State = {0}, Chrg2StateSecSer = {0};
Metervalue MeterStatus = {0};

TypedefTimer Timers;
CReqest Ch1Req;

/*<---------------------------------------------------------------------------------------------------------->*/
/*<---------------------------------------------------------------------------------------------------------->*/
uint8_t PlugIn_Ch1_TimeOutFlag = RESET;
uint16_t PlugIn_Ch1_TimeOut = 0;
uint8_t ConnectCH1LastTime = 0;
uint8_t TriggerMsg = 0,SecServerTriggerMsg = 0;
uint8_t FreeVendRemoteStop1Flag = SET;
uint8_t FirmwareTimer = 0,FirmwareLastTime = 0;




/****************************************************************************************************************************************/
/********************************************* Initialize Charger State ****************************************************************/
/****************************************************************************************************************************************/
void InitilizeChargerState(void)
{
	if (ChrgConfig.TransactionMessageRetryInterval <= 60)
	{
		ChrgConfig.TransactionMessageRetryInterval = 60;
	}
	PrimServer.interval = ChrgConfig.TransactionMessageRetryInterval;
	SecServer.interval = ChrgConfig.TransactionMessageRetryInterval;

	if (ChrgConfig.Conn0Availability == SET){ChrgNState.chargerstate = Available;}
	else { ChrgNState.chargerstate = Unavailable; }

	ChrgNState.chargerstate = Available;
	ChrgNState.LastStatus = 255;

	ChrgNStateSecSer.chargerstate = Available;
	ChrgNStateSecSer.LastStatus = 255;

	Chrg1State.LastStatus = 255;
	//Chrg1State.chargerstate = 255;

	ChrgNState.FirmwareLastState = Idle;
//	ChrgNState.FirmwareState  = Idle;

	ChrgNStateSecSer.FirmwareLastState = Idle;

	ChrgNState.DiagnosLastState = D_Idle;
	ChrgNState.DiagnosState = D_Idle;

	ChrgNState.VendorErrorCode = noError;
	Chrg1State.VendorErrorCode = noError;

	Chrg1State.falutcode = noError;

	Connector1.connectorid = 1;

//	Idtag_list[0] = 0x11222222;  /* For Free vend Mode */
//	Idtag_list[1] = 0x22111111;  /* For Free vend Mode */
//
//	RS485_Data.Ch0AvailabilityLastStatus = 255;
//	RS485_Data.Ch1AvailabilityLastStatus = 255;
//
//	Connector1.fv[0] = 0;    // Default Null
//
//	if (EEPROMConfiguration.GSMAcknowledgeTimeout < 2) { EEPROMConfiguration.GSMAcknowledgeTimeout = 2; }
}

/*<------------------------------------->*/
//# Command For Set The Charger State
void CH1Request(uint8_t cmd)
{
	Ch1Req.Command = cmd;
}
/*<------------------------------------>*/
uint8_t CH1Request_new(uint8_t cmd , uint8_t * bufrstr)
{
	if(Ch1Req.Command == 0)
	{
		Ch1Req.Command = cmd;
		if(cmd == Disp1Msg)
		{
			sprintf((char *)Ch1Req.DataBuffer,"%s",(char *)bufrstr);
		}
		return 1;
	}
	return 0;
}
/*<------------------------------------->*/
/****************************************************************************************************************************************/
/********************************************* System Reset ****************************************************************/
/****************************************************************************************************************************************/
void SystemReset(void)
{
	NVIC_SystemReset(); NVIC_SystemReset();       /*Reset the unit*/
}

/*<------------------------------------------------------------------------------------------------------------------------------------>*/
/*<----------------------------------------------- Charger Status Check Task ---------------------------------------------------------->*/
/*<------------------------------------------------------------------------------------------------------------------------------------>*/
time_t Check_realtime;
void ChargerStatusCheckTask(void)
{
	time_t realtime;  struct tm R_time;
	/*---------------------------------------------------------------------------------------------------------*/
	/*Get Date And Time*/
	RTC_DateTypeDef Date; RTC_TimeTypeDef Time;
	HAL_RTC_GetTime(&hrtc, &Time, RTC_FORMAT_BIN);
	HAL_RTC_GetTime(&hrtc, &Check_realtime, RTC_FORMAT_BIN);


	HAL_RTC_GetDate(&hrtc, &Date, RTC_FORMAT_BIN);
	R_time.tm_hour = Time.Hours; R_time.tm_min = Time.Minutes; R_time.tm_sec = Time.Seconds;
	R_time.tm_mday = Date.Date; R_time.tm_mon = Date.Month; R_time.tm_year = Date.Year;

//	sprintf((char *)PrimServer.TimeStamp,"20%02d-%02d-%02dT%02d:%02d:%02d.%04luZ",
//					Date.Year,Date.Month,Date.Date, Time.Hours, Time.Minutes, Time.Seconds, Time.SubSeconds);
	/*---------------------------------------------------------------------------------------------------------*/
	R_time.tm_year = R_time.tm_year+100;
	R_time.tm_mon = R_time.tm_mon-1;

	realtime = mktime(&R_time);
	/*---------------------------------------------------------------------------------------------------------*/
	char * unixtime = ctime(&realtime);
	char strtime[25] = {0};
	sprintf(strtime,"%s",unixtime);
//	printf("<--- Current Date And Time = %s --->\n",strtime);

	/*State Machine*/
    State_Machine_Plug_1();
    MainChargerHandler();
    WatchDogRefresh();
    FirmwareStatusUpdateAndReset(realtime);         /*Firmware Status Update And Reset*/
    HardSoftResetFlagCheckFunction();
}

/****************************************************************************************************************************************/
/************************************************ Main Charger Handler ******************************************************************/
/****************************************************************************************************************************************/
/*Main Charger State based State Machine*/
uint8_t MainChargerHandler(void){

	time_t realtime;  struct tm R_time;
	/*---------------------------------------------------------------------------------------------------------*/
	/*Get Date And Time*/
	RTC_DateTypeDef Date; RTC_TimeTypeDef Time;
	HAL_RTC_GetTime(&hrtc, &Time, RTC_FORMAT_BIN);
	HAL_RTC_GetDate(&hrtc, &Date, RTC_FORMAT_BIN);
	R_time.tm_hour = Time.Hours; R_time.tm_min = Time.Minutes; R_time.tm_sec = Time.Seconds;
	R_time.tm_mday = Date.Date; R_time.tm_mon = Date.Month; R_time.tm_year = Date.Year;

//	sprintf((char *)PrimServer.TimeStamp,"20%02d-%02d-%02dT%02d:%02d:%02d.%04luZ",
//					Date.Year,Date.Month,Date.Date, Time.Hours, Time.Minutes, Time.Seconds, Time.SubSeconds);
	/*---------------------------------------------------------------------------------------------------------*/
	R_time.tm_year = R_time.tm_year+100;
	R_time.tm_mon = R_time.tm_mon-1;

	realtime = mktime(&R_time);
	/*---------------------------------------------------------------------------------------------------------*/
	char * unixtime = ctime(&realtime);
	char strtime[25] = {0};
	sprintf(strtime,"%s",unixtime);
//	printf("<--- Current Date And Time = %s --->\n",strtime);

	/*---------------------------------------------------------------------------------------------------------*/
	HardSoftResetFlagCheckFunction();               /*Reset Status Update And Unit Reset*/
//	FirmwareStatusUpdateAndReset(realtime);         /*Firmware Status Update And Reset*/
//    ESP32EnableDisable();                           /*Check ESP32 Enable Disable Function*/
    /*---------------------------------------------------------------------------------------------------------*/
                                         /*Check Free Vend Mode Flag And Update Flash */
    /*---------------------------------------------------------------------------------------------------------*/
//    if (ChrgConfig.FreeVendMode != HardFreeVendMode) //(ChrgConfig.FreeVendMode != HardFreeVend)
//	{
//    	ChrgConfig.FreeVendMode = HardFreeVendMode;    SaveConfiguration();
//	}
//    else if (ChrgConfig.FreeVendMode == HardFreeVendMode) {
//    	ChrgConfig.FreeVendMode = RESET; SaveConfiguration();
//    }
	/*---------------------------------------------------------------------------------------------------------*/
//    Scheduled_Change_Availability();

    /*---------------------------------------------------------------------------------------------------------*/
    /*---------------------------------------------------------------------------------------------------------*/
//    if (LocalEEPROMConfiguration.M1_TMV != EEPROMConfiguration.M1_TMV)
//    {
//    	EEPROMConfiguration.M1_TMV = LocalEEPROMConfiguration.M1_TMV;
//    	UpdateOtherConfiguration(); //printf("\r\n<---- M1 Meter Value Update ---->\r\n");
//    	ReadEEPROMConfiguration(); //printf("\r\n<---- M1 Meter Value Read ---->\r\n");
//
//		meter_vals.mt_1 = EEPROMConfiguration.M1_TMV;
//    }
    /*---------------------------------------------------------------------------------------------------------*/
//    if (LocalEEPROMConfiguration.M2_TMV != EEPROMConfiguration.M2_TMV)
//    {
//    	EEPROMConfiguration.M2_TMV = LocalEEPROMConfiguration.M2_TMV;
//    	UpdateOtherConfiguration(); //printf("\r\n<---- M2 Meter Value Update ---->\r\n");
//    	ReadEEPROMConfiguration(); //printf("\r\n<---- M2 Meter Value Read ---->\r\n");
//
//		meter_vals.mt_2 = EEPROMConfiguration.M2_TMV;
//    }
    /*---------------------------------------------------------------------------------------------------------*/
    /*---------------------------------------------------------------------------------------------------------*/
	return 0;
}


/*<------------------------------------------------------------------------------------------------------------------------------------>*/
/*<---------------------------------------------------- State Machine Plug 1----------------------------------------------------------->*/
/*<------------------------------------------------------------------------------------------------------------------------------------>*/

uint8_t State_Machine_Plug_1(void)
{

	//#----------------------------------------------------------
	if ((Chrg1State.StateFlags & DATAREADY)&&(PrimServer.ResponseTout == 0))
	{
		if ((Connector1.chargerstate < 0)||(Connector1.chargerstate > 9))
		{
			Chrg1State.StateFlags &= ~DATAREADY;
			return 0;
		}

		Chrg1State.connectorid = Connector1.connectorid;
		Chrg1State.chargerstate = Connector1.chargerstate;
		Chrg1State.ACvoltage = Connector1.ACvoltage;
		Chrg1State.ACcurrent = Connector1.ACcurrent;
		Chrg1State.meterdata = Connector1.meterdata;
		Chrg1State.ntctemperature = Connector1.ntctemperature;
		Chrg1State.boardtemperature = Connector1.boardtemperature;
		Chrg1State.metertemperature = Connector1.metertemperature;

		if(Connector1.falutcode) {
			Chrg1State.falutcode = Connector1.falutcode;
		}

		Chrg1StateSecSer.connectorid = Connector1.connectorid;
		Chrg1StateSecSer.chargerstate = Connector1.chargerstate;
		Chrg1StateSecSer.ACvoltage = Connector1.ACvoltage;
		Chrg1StateSecSer.ACcurrent = Connector1.ACcurrent;
		Chrg1StateSecSer.meterdata = Connector1.meterdata;
		Chrg1StateSecSer.ntctemperature = Connector1.ntctemperature;
		Chrg1StateSecSer.boardtemperature = Connector1.boardtemperature;
		Chrg1StateSecSer.metertemperature = Connector1.metertemperature;
		Chrg1StateSecSer.falutcode = Connector1.falutcode;

		Chrg1State.StateFlags &= ~DATAREADY;
	}
	//#--------------------------------------------------------
	if ((Chrg1State.meterdata)&&((Chrg1State.chargerstate == Charging)||(Chrg1State.chargerstate == SuspendedEV)||(Chrg1State.chargerstate == Finishing)))
	{
		LocalEEPROMConfiguration.TotalMeterValue = EEPROMConfiguration.TotalMeterValue + Chrg1State.meterdata;
		meter_vals.mt_1 = LocalEEPROMConfiguration.TotalMeterValue;

		//printf("<---- A: LocalEEPROMConfiguration.M1_TMV = %f ---->\r\n",LocalEEPROMConfiguration.M1_TMV);
		//printf("<---- B: Total Meter 1 Value wh  = %f ---->\r\n",EEPROMConfiguration.M1_TMV);
	}
	else if (Chrg1State.chargerstate != Charging)
	{

	    if (LocalEEPROMConfiguration.TotalMeterValue != EEPROMConfiguration.TotalMeterValue)
	    {
	    	EEPROMConfiguration.TotalMeterValue = LocalEEPROMConfiguration.TotalMeterValue;
	    	UpdateOtherConfiguration(); //printf("\r\n<---- M1 Meter Value Update ---->\r\n");
	    	ReadEEPROMConfiguration(); //printf("\r\n<---- M1 Meter Value Read ---->\r\n");

			meter_vals.mt_1 = EEPROMConfiguration.TotalMeterValue;
	    }
	}
	//#--------------------------------------------------------
	if (Chrg1State.StateFlags & STARTCHARGE)
	{
		/*---------------------------------------------------------------------------------------------------------*/
		if (Chrg1State.chargerstate == Charging)
		{
			Chrg1State.StateFlags &= ~STARTCHARGE;        /*Clear charger state flag*/
			Conn1OcppSes.OcppFlags |= StartTransFlag;     /*Set OCPP message flag*/

			PlugIn_Ch1_TimeOutFlag = RESET;
			FreeVendRemoteStop1Flag = SET;
		}
		/*---------------------------------------------------------------------------------------------------------*/
		else if (PlugIn_Ch1_TimeOut >= ChrgConfig.PluginTimeout) //(PlugIn_Ch1_TimeOut >= ChrgConfig.ConnectionTimeOut)               // Plug in timeout
		{
			if (Chrg1State.chargerstate == Available)
			{
					Chrg1State.StateFlags &= ~STARTCHARGE;             /*Clear start charging flag*/
					CH1Request(StopChargCon1);
					printf("<---- CH1 TimeOut.... Please PlugIn And Try Again ---->\r\n");
					//UpdateLogFile("Connector 1 TimeOut\n");            /*Update SD card log file*/
					PlugIn_Ch1_TimeOutFlag = RESET;
					FreeVendRemoteStop1Flag = SET;
					Authpagetimeout = 5;
					authpass = 0;

			}
		}
		/*---------------------------------------------------------------------------------------------------------*/
		else if (Chrg1State.chargerstate == Preparing) { CH1Request(StartChrgCon1); }
		/*---------------------------------------------------------------------------------------------------------*/
		else if ((ConnectCH1LastTime != PlugIn_Ch1_TimeOut)&&(Chrg1State.chargerstate == Available)) {
			ConnectCH1LastTime = PlugIn_Ch1_TimeOut;
			printf("<--- CH1 Waiting For PlugIn, TimeOut = '%u' --->\n",PlugIn_Ch1_TimeOut);
		}
		/*---------------------------------------------------------------------------------------------------------*/
	}

    /*<------------------------------------------------------------------------------------------------------------------>*/
	else if (Chrg1State.StateFlags & STOPCHARGE)
		{
			if (Chrg1State.chargerstate == Charging) {
				CH1Request(StopChargCon1);
			}
			else {
				if (Conn1OcppSes.transactionId > 0) {
					Conn1OcppSes.OcppFlags |= StopTransFlag;
				}
				Chrg1State.StateFlags &= ~STOPCHARGE;
			}

		}

	/*<------------------------------------------------------------------------------------>*/
	                                     /* While Charger OffLine */
	/*<------------------------------------------------------------------------------------>*/
	if (!(GsmliveStatus.WsState & Socket1))     /*CH1 While Charger is OffLine*/
	{
		if (Chrg1State.RfidTag[0])
		{
			if ((Chrg1State.chargerstate == Charging)|| (Chrg1State.chargerstate == SuspendedEV))
			{
				/*---------------------------------------------------------------------------------------------------------*/
				if (strstr(Conn1OcppSes.LocalRfid,Chrg1State.RfidTag))
				{
					printf("<--- RFID TAG Matched --->\r\n");
					memset(Chrg1State.RfidTag,0,sizeof(Chrg1State.RfidTag));
					Chrg1State.StateFlags |= STOPCHARGE;
					Preparing_Flag = 0; // Stop Trans
					Conn1OcppSes.StopReason = Local;
                    return 0;
				}
				/*---------------------------------------------------------------------------------------------------------*/
				else  {
					printf("<--- RFID TAG Not Matched --->\r\n");
					// TODO UpdateLogFile("RFID TAG Not Matched\n");                   /*Update SD card log file*/
					memset(Chrg1State.RfidTag,0,sizeof(Chrg1State.RfidTag));
					PlayBuzzer(3);
					return 0;
				}
				/*---------------------------------------------------------------------------------------------------------*/
			}
//			/*---------------------------------------------------------------------------------------------------------*/
////			else  if ((ChrgConfig.LocalAuthorizeOffline == FALSE) || (ChrgConfig.Conn0Availability == FALSE)) {
////				PlayBuzzer(3);
////				Chrg1State.RfidTag[0] = 0;
////				return 0;
////			}
			/*---------------------------------------------------------------------------------------------------------*/
			else if ((ChrgConfig.Conn0Availability == SET) && (ChrgConfig.Conn1Availability == SET))
			{
				/*---------------------------------------------------------------------------------------------------------*/
				if ((ChrgConfig.LocalAuthListEnabled == SET)&&(CheckLocalList((char *)Chrg1State.RfidTag)))
				{
					sprintf(Conn1OcppSes.LocalRfid,"%s",Chrg1State.RfidTag);   /*Store RFID in local buffer*/
					Chrg1State.StateFlags |= STARTCHARGE;                      /*Set start transaction flag for Ch1*/
					Preparing_Flag = 1; // Start Trans

					memset(Chrg1State.RfidTag,0,sizeof(Chrg1State.RfidTag));

					PlugIn_Ch1_TimeOutFlag = SET;
					PlugIn_Ch1_TimeOut = ChrgConfig.ConnectionTimeOut + PlugInTimeAddUp;
					PlayBuzzer(2);                                             /*Play buzzer*/
					printf("<---- Id Tag Found In Local List ---->\n");
					return 1;
				}
				/*---------------------------------------------------------------------------------------------------------*/
				if (ChrgConfig.AuthorizationCacheEnabled == SET)
				{
					if (CheckCashe((char *)Chrg1State.RfidTag))
					{
						sprintf(Conn1OcppSes.LocalRfid,"%s",Chrg1State.RfidTag);    /*Store RFID in local buffer*/
						Chrg1State.StateFlags |= STARTCHARGE;                       /*Set start transaction flag for CH1*/
						Preparing_Flag = 1; // Start Trans

						memset(Chrg1State.RfidTag,0,sizeof(Chrg1State.RfidTag));

						PlugIn_Ch1_TimeOut = ChrgConfig.ConnectionTimeOut + PlugInTimeAddUp;
						PlugIn_Ch1_TimeOutFlag = SET;                               /*Start Connector timeout*/
						PlayBuzzer(2);                                              /*Play buzzer*/
						printf("<---- Id Tag Found In Cache List ---->\n");
						return 1;
					}
				}
				/*---------------------------------------------------------------------------------------------------------*/
				if ((ChrgConfig.LocalAuthorizeOffline == SET)&&(CheckLocalList((char *)Chrg1State.RfidTag)))
				{
					sprintf(Conn1OcppSes.LocalRfid,"%s",Chrg1State.RfidTag);   /*Store RFID in local buffer*/
					Chrg1State.StateFlags |= STARTCHARGE;                      /*Set start transaction flag for Ch1*/
					Preparing_Flag = 1; // Start Trans

					memset(Chrg1State.RfidTag,0,sizeof(Chrg1State.RfidTag));

					PlugIn_Ch1_TimeOutFlag = SET;
					PlugIn_Ch1_TimeOut = ChrgConfig.ConnectionTimeOut + PlugInTimeAddUp;
					PlayBuzzer(2);                                             /*Play buzzer*/
					printf("<---- Id Tag Found In Local List ---->\n");
					return 1;
				}
				/*---------------------------------------------------------------------------------------------------------*/
				if (ChrgConfig.AllowOfflineTxForUnknownId == SET)
				{
					sprintf(Conn1OcppSes.LocalRfid,"%s",Chrg1State.RfidTag);        /*Store RFID in local buffer*/
					Chrg1State.StateFlags |= STARTCHARGE;                           /*Set start transaction flag for CH1*/
					Preparing_Flag = 1; // Start Trans

					memset(Chrg1State.RfidTag,0,sizeof(Chrg1State.RfidTag));        /*Clear RFID buffer*/

					PlugIn_Ch1_TimeOut = ChrgConfig.ConnectionTimeOut + PlugInTimeAddUp;
					PlugIn_Ch1_TimeOutFlag = SET;                                   /*Start Connector timeout*/
					PlayBuzzer(2);                                                  /*Play buzzer*/
					printf("<---- Off-line Transaction With Unknown Id Tag CH1 ---->\n");
					printf("<---- CH2 PlufIn Time Start = '%u; ---->\n",PlugIn_Ch1_TimeOut);
					return 1;
				}
				/*---------------------------------------------------------------------------------------------------------*/
				else
				{
					PlayBuzzer(3);
					memset(Chrg1State.RfidTag,0,sizeof(Chrg1State.RfidTag));
					printf("<---- Unauthorized RFID ---->\n");
				}
				/*---------------------------------------------------------------------------------------------------------*/
			}
			/*---------------------------------------------------------------------------------------------------------*/
			else
			{
				PlayBuzzer(3);
				memset(Chrg1State.RfidTag,0,sizeof(Chrg1State.RfidTag));
				printf("<---- Check Connector Availability ---->\n");
			}
			/*---------------------------------------------------------------------------------------------------------*/
		}
		/*---------------------------------------------------------------------------------------------------------*/
		if (ChrgConfig.FreeVendMode == SoftFreeVendMode)
		{
			if ((Chrg1State.chargerstate == Preparing)&& (FreeVendRemoteStop1Flag == RESET))  { Chrg1State.StateFlags |= STARTCHARGE; PlugIn_Ch1_TimeOut = ChrgConfig.ConnectionTimeOut + PlugInTimeAddUp;Preparing_Flag = 1;}
			if (Chrg1State.chargerstate == Finishing)  { Chrg1State.StateFlags |= STOPCHARGE;Preparing_Flag = 0;  }
			else if (Chrg1State.chargerstate == Available)  { FreeVendRemoteStop1Flag = RESET; }
		}
		else if (ChrgConfig.FreeVendMode) //(ChrgConfig.FreeVendMode == SET)
		{
			//if ((Chrg1State.chargerstate == Preparing)&& (FreeVendRemoteStop1Flag == RESET))  { Chrg1State.StateFlags |= STARTCHARGE;  PlugIn_Ch1_TimeOutFlag = SET; /*PlugIn_Ch1_TimeOut = HAL_GetTick();*/ }
			if (Chrg1State.chargerstate == Finishing)  { Chrg1State.StateFlags |= STOPCHARGE; Preparing_Flag = 0;   }
			else if (Chrg1State.chargerstate == Available)  { FreeVendRemoteStop1Flag = RESET; }
		}
//		if (Chrg1State.chargerstate != Chrg1State.LastStatus)
//		{
//			printf("<--- Connector 1 Status Change %s --->\n",GetStatusStr(Chrg1State.chargerstate));
//			Chrg1State.LastStatus = Chrg1State.chargerstate;
//		}
	}
	/*---------------------------------------------------------------------------------------------------------*/
	/*---------------------------------------------------------------------------------------------------------*/
	return 0;
}

/****************************************************************************************************************************************/
/**************************************************** Hard And Soft Reset ***************************************************************/
/****************************************************************************************************************************************/
uint8_t HardSoftResetFlagCheckFunction(void)
{
	/*Hard Reset After unavailable status update to the server*/
	/*---------------------------------------------------------------------------------------------------------*/
	if ((ChrgNState.StateFlags & HARDRESET) && (FirmwareInfo.FirmUpdateFlag == RESET))
	{
		if ((Chrg1State.LastStatus == Unavailable)||(Chrg1State.LastStatus == Faulted))  //  && (ChrgNState.LastStatus == Unavailable)
		{
			/*---------------------------------------------------------------------------------------------------------*/
			GSMCloseWebSocConnection();
			UpdateHardResetCounter();
			GSMHardReset();       // GSM Reset
			SystemReset();      // Reset the unit
			/*---------------------------------------------------------------------------------------------------------*/
    		ChrgConfig.ResetRetries--;
    		if ((ChrgConfig.ResetRetries < 1) && (ChrgNState.falutcode == NoError))
    		{
    			ChrgNState.chargerstate = Faulted;
    			ChrgNState.falutcode = ResetFailure;
    			ChrgNState.VendorErrorCode = resetFailuer;
    			ChrgConfig.ResetRetries = 2;
    		}
    		/*---------------------------------------------------------------------------------------------------------*/
		}
		else if (Chrg1State.LastStatus != Charging)
		{
			/*---------------------------------------------------------------------------------------------------------*/
			ChrgNState.chargerstate = Unavailable;
			Chrg1State.chargerstate = Unavailable;
			if (Chrg1State.LastStatus == Faulted)
					{
						GSMCloseWebSocConnection();
						UpdateHardResetCounter();
						GSMHardReset();       // GSM Reset
						SystemReset();      // Reset the unit
			    		ChrgConfig.ResetRetries--;
			    		if ((ChrgConfig.ResetRetries < 1) && (ChrgNState.falutcode == NoError))
			    		{
			    			ChrgNState.chargerstate = Faulted;
			    			ChrgNState.falutcode = ResetFailure;
			    			ChrgNState.VendorErrorCode = resetFailuer;
			    			ChrgConfig.ResetRetries = 2;
			    		}
					}
//			/*---------------------------------------------------------------------------------------------------------*/
		}
	}
	/*---------------------------------------------------------------------------------------------------------*/
	/*Soft Reset */
	/*---------------------------------------------------------------------------------------------------------*/
	else if (ChrgNState.StateFlags & SOFTRESET)
	{
		if (Chrg1State.LastStatus != Charging)
		{
			/*---------------------------------------------------------------------------------------------------------*/
			PrimServer.ServerState = BootNotif;
			ChrgNState.LastStatus = RESET;
			Chrg1State.LastStatus = RESET;
			ChrgNState.StateFlags &= ~SOFTRESET;
			/*---------------------------------------------------------------------------------------------------------*/
		}
	}
	/*---------------------------------------------------------------------------------------------------------*/
	return 0;
}





/****************************************************************************************************************************************/
/*************************************************** Status Response ********************************************************************/
/****************************************************************************************************************************************/
void CheckStatusResponse(uint8_t num)
{
	/*---------------------------------------------------------------------------------------------------------*/
	switch(num)
	{
	case StatusNRsp:
		/*---------------------------------------------------------------------------------------------------------*/
		if(ChrgNState.chargerstate != ChrgNState.LastStatus)
		{
			ChrgNState.LastStatus = ChrgNState.chargerstate;
		}
		/*---------------------------------------------------------------------------------------------------------*/
		break;
	case Status1Rsp:
		/*---------------------------------------------------------------------------------------------------------*/
		if(Chrg1State.chargerstate != Chrg1State.LastStatus)
		{
			Chrg1State.LastStatus = Chrg1State.chargerstate;
		}
		/*---------------------------------------------------------------------------------------------------------*/
		break;
	case Status2Rsp:
		/*---------------------------------------------------------------------------------------------------------*/
		if(Chrg2State.chargerstate != Chrg2State.LastStatus)
		{
			Chrg2State.LastStatus = Chrg2State.chargerstate;
		}
		/*---------------------------------------------------------------------------------------------------------*/
		break;
	case FirmStatusRsp:
		/*---------------------------------------------------------------------------------------------------------*/
		if(ChrgNState.FirmwareState != ChrgNState.FirmwareLastState)
		{
			/*---------------------------------------------------------------------------------------------------------*/
			ChrgNState.FirmwareLastState = ChrgNState.FirmwareState;
			/*---------------------------------------------------------------------------------------------------------*/
			if (ChrgNState.FirmwareLastState == Installed)  {  ChrgNState.FirmwareState = Idle; }
			else if (ChrgNState.FirmwareLastState == InstallationFailed)  {  ChrgNState.FirmwareState = Idle;  }
			/*---------------------------------------------------------------------------------------------------------*/
		}
		/*---------------------------------------------------------------------------------------------------------*/
		break;
	case DiagnosStatusRsp:
		/*---------------------------------------------------------------------------------------------------------*/
		if(ChrgNState.DiagnosState != ChrgNState.DiagnosLastState)
		{
			ChrgNState.DiagnosLastState = ChrgNState.DiagnosState;
		}
	case NotifiEventRsp_1:
		/*---------------------------------------------------------------------------------------------------------*/
		Conn1OcppSes.OcppFlags &= ~NotifyEventCH_1Flag;
	case NotifiEventRsp_2:
		/*---------------------------------------------------------------------------------------------------------*/
		Conn2OcppSes.OcppFlags &= ~NotifyEventCH_2Flag;
		/*---------------------------------------------------------------------------------------------------------*/
		break;
	default : printf("<-- default CheckStatusResponse = %u -->\n",num); break;
	}
	/*---------------------------------------------------------------------------------------------------------*/
}

/****************************************************************************************************************************************/
/*********************************************** Status Response for 2nd server *********************************************************/
/****************************************************************************************************************************************/
void StatusResponseSecServer(uint8_t num)
{
	/*---------------------------------------------------------------------------------------------------------*/
	switch(num)
	{
	case StatusNRsp:
		/*---------------------------------------------------------------------------------------------------------*/
		if(ChrgNStateSecSer.chargerstate != ChrgNStateSecSer.LastStatus)
		{
			ChrgNStateSecSer.LastStatus = ChrgNStateSecSer.chargerstate;
		}
		/*---------------------------------------------------------------------------------------------------------*/
		break;
	case Status1Rsp:
		/*---------------------------------------------------------------------------------------------------------*/
		if(Chrg1StateSecSer.chargerstate != Chrg1StateSecSer.LastStatus)
		{
			Chrg1StateSecSer.LastStatus = Chrg1StateSecSer.chargerstate;
		}
		/*---------------------------------------------------------------------------------------------------------*/
		break;
	case Status2Rsp:
		/*---------------------------------------------------------------------------------------------------------*/
		if(Chrg2StateSecSer.chargerstate != Chrg2StateSecSer.LastStatus)
		{
			Chrg2StateSecSer.LastStatus = Chrg2StateSecSer.chargerstate;
		}
		/*---------------------------------------------------------------------------------------------------------*/
		break;
	case FirmStatusRsp:
		/*---------------------------------------------------------------------------------------------------------*/
		if(ChrgNStateSecSer.FirmwareState != ChrgNStateSecSer.FirmwareLastState)
		{
			/*---------------------------------------------------------------------------------------------------------*/
			ChrgNStateSecSer.FirmwareLastState = ChrgNStateSecSer.FirmwareState;
			/*---------------------------------------------------------------------------------------------------------*/
			if (ChrgNStateSecSer.FirmwareLastState == Installed)  {  ChrgNStateSecSer.FirmwareState = Idle; }
			else if (ChrgNStateSecSer.FirmwareLastState == InstallationFailed)  {  ChrgNStateSecSer.FirmwareState = Idle;  }
			/*---------------------------------------------------------------------------------------------------------*/
		}
		/*---------------------------------------------------------------------------------------------------------*/
		break;
	case DiagnosStatusRsp:
		/*---------------------------------------------------------------------------------------------------------*/
		if(ChrgNStateSecSer.DiagnosState != ChrgNStateSecSer.DiagnosLastState)
		{
			ChrgNStateSecSer.DiagnosLastState = ChrgNStateSecSer.DiagnosState;
		}
		/*---------------------------------------------------------------------------------------------------------*/
		break;
	default :
		printf("<-- default CheckStatusResponse = %u -->\n",num);
		break;
	}
	/*---------------------------------------------------------------------------------------------------------*/
	/*---------------------------------------------------------------------------------------------------------*/
}


/****************************************************************************************************************************************/
/******************************************************* StatusCheck ********************************************************************/
/****************************************************************************************************************************************/
uint8_t StatusCheck(void)
{
	/*---------------------------------------------------------------------------------------------------------*/
	                                       /*Firmware Status Update*/
	/*---------------------------------------------------------------------------------------------------------*/
	if ((ChrgNState.FirmwareState != ChrgNState.FirmwareLastState) || (TriggerMsg & Trig_FirmStatus))
	{   TriggerMsg &= ~Trig_FirmStatus;   return FirmwareStatusUpdate;   }
	/*---------------------------------------------------------------------------------------------------------*/
	                                      /*Diangnostics Status Update*/
	/*---------------------------------------------------------------------------------------------------------*/
	if ((ChrgNState.DiagnosState != ChrgNState.DiagnosLastState) || (TriggerMsg & Trig_DiagonStatus))
	{  TriggerMsg &= ~Trig_DiagonStatus;  return DiagnosStatusUpdate;  }
	/*---------------------------------------------------------------------------------------------------------*/

	/*---------------------------------------------------------------------------------------------------------*/
	if (ChrgNState.chargerstate != ChrgNState.LastStatus)
	{
		return BoardStateChange;
	}
	/*---------------------------------------------------------------------------------------------------------*/
	else if (ChrgConfig.FreeVendMode) //(HardFreeVend == SET) //|| (ChrgConfig.SoftFreeVendMode == SET))      /*Online with free vend mode*/
	{
		return FreeVendModeHandler();
	}
	/*---------------------------------------------------------------------------------------------------------*/
	else
	{
		/*---------------------------------------------------------------------------------------------------------*/
		if (Chrg1State.chargerstate != Chrg1State.LastStatus)
		{
			/*---------------------------------------------------------------------------------------------------------*/
			if (TriggerMsg & TrigConn1Status) { TriggerMsg &= ~TrigConn1Status; return Conn1StateChange; }
			/*---------------------------------------------------------------------------------------------------------*/
			if (Chrg1State.LastStatus == Charging || Chrg1State.LastStatus == SuspendedEV)
			{
	            if (Chrg1State.chargerstate == Faulted) { Chrg1State.StateFlags |= STOPCHARGE;Preparing_Flag = 0;   }
	            else if (Chrg1State.chargerstate == Finishing || PilotState == Finishing) { Chrg1State.StateFlags |= STOPCHARGE;Preparing_Flag = 0;}
	            else if (Chrg1State.chargerstate == Unavailable) { Conn1OcppSes.OcppFlags |= StopTransFlag; Conn1OcppSes.StopReason = Other; }
	            else if (Chrg1State.chargerstate == SuspendedEV) {
	            	if (ChrgConfig.StopTransactionOnEVSideDisconnect == SET)
	            	{
	            		/*Send Stop Transaction */
	            	  /*When a Charge Point is configured with StopTransactionOnEVSideDisconnect set to true, a transaction is
	            		running and the EV becomes disconnected on EV side, then a StatusNotification.req with the state:
	            		'Finishing' SHOULD be send to the Central System, with the 'errorCode' field set to: 'NoError'. The
	            		Charge Point SHOULD add additional information in the 'info' field, Notifying the Central System with
	            		the reason of stopping: 'EV side disconnected'. The current transaction is stopped.*/

	            		printf("<---- StopTransactionOnEVSideDisconnect SET ---->\n");
	    				if ((Chrg1State.StateFlags & StatusUpdateFlag))
	    				{ Chrg1State.StateFlags &= ~StatusUpdateFlag; Chrg1State.chargerstate = Finishing; return Conn1StateChange;	}
	    				else
	    				{
		            		Conn1OcppSes.StopReason = EVDisconnected;
		            		Conn1OcppSes.OcppFlags |= StopTransFlag;
		            		Chrg1State.StateFlags  |= StatusUpdateFlag;
		            		return 255;
	    				}
	            	}
	            	else
	            	{
	            		/*Do not Send Stop Transaction */
	            		/*When a Charge Point is configured with StopTransactionOnEVSideDisconnect set to false, a transaction is
	            		running and the EV becomes disconnected on EV side, then a StatusNotification.req with the state:
	            		SuspendedEV SHOULD be send to the Central System, with the 'errorCode' field set to: 'NoError'. The
	            		Charge Point SHOULD add additional information in the 'info' field, Notifying the Central System with
	            		the reason of suspension: 'EV side disconnected'. The current transaction is not stopped.*/

	            		printf("<---- StopTransactionOnEVSideDisconnect FALSE ---->\n");
	            		Chrg1State.chargerstate = SuspendedEV;
	            		Conn1OcppSes.StopReason = EVDisconnected;
//	            		Conn1OcppSes.LocalRfid[0] = 0;
//	            		Conn1OcppSes.transactionId = 0;
	            		return Conn1StateChange;
	            	}
	            }
			}
			/*---------------------------------------------------------------------------------------------------------*/
			else if (Chrg1State.chargerstate == SuspendedEV) {return 255;}
			/*---------------------------------------------------------------------------------------------------------*/
			if (Chrg1State.chargerstate == Charging) //First update
			{
				if ((Chrg1State.StateFlags & StatusUpdateFlag))
				{ Chrg1State.StateFlags &= ~StatusUpdateFlag; return Conn1StateChange;	}
				 return 255;
			}
			return Conn1StateChange;
		}
		/*---------------------------------------------------------------------------------------------------------*/
	}
	/*----------------------------------------------------------------------------------*/
	return 255;
	/*---------------------------------------------------------------------------------------------------------*/
}
/****************************************************************************************************************************************/
/************************************************** FreeVendModeHandler ******************************************************************/
/****************************************************************************************************************************************/
uint8_t FreeVendCH_1State = 0, FreeVendCH_2State = 0;
uint8_t FreeVendModeHandler(void)
{
	/*---------------------------------------------------------------------------------------------------------*/
	switch(ChrgConfig.FreeVendMode)
	{
	case HardFreeVendMode:
		/*---------------------------------------------------------------------------------------------------------*/
		/*CH_1 HardFreeVendMode */
		/*---------------------------------------------------------------------------------------------------------*/
		FreeVendCH_1State ++;
		switch(FreeVendCH_1State)
		{
		case 0:
			/*---------------------------------------------------------------------------------------------------------*/
			if (Chrg1State.chargerstate == Charging)
			{
				if (Chrg1State.chargerstate != Chrg1State.LastStatus)
				{
					printf("<************** Free Vend: CH_1 Start Transaction ---->\n");
					Conn1OcppSes.OcppFlags |= StartTransFlag;
					FreeVendCH_1State++;
					return Conn1StateChange;
				}
				else {	}
			}
			else if (Chrg1State.chargerstate != Chrg1State.LastStatus) { return Conn1StateChange; }

			break;
			/*---------------------------------------------------------------------------------------------------------*/
		case 1:
			/*---------------------------------------------------------------------------------------------------------*/
			if (Chrg1State.chargerstate != Charging)
			{
				printf("<************** Free Vend: CH_1 Stop Transaction ---->\n");
				Conn1OcppSes.OcppFlags |= StopTransFlag;
				FreeVendCH_1State++;
				return Conn1StateChange;
			}
			else if (Chrg1State.chargerstate != Chrg1State.LastStatus) { return Conn1StateChange; }

			break;
			/*---------------------------------------------------------------------------------------------------------*/
		case 2:
			/*---------------------------------------------------------------------------------------------------------*/
			if (Chrg1State.LastStatus != Charging)  { FreeVendCH_1State = 0; }
			else if (Chrg1State.chargerstate != Chrg1State.LastStatus)	{ return Conn1StateChange;	}
			break;
			/*---------------------------------------------------------------------------------------------------------*/
		case 3:
			/*---------------------------------------------------------------------------------------------------------*/
			if (Chrg1State.chargerstate != Chrg1State.LastStatus)	{ return Conn1StateChange;	}
			break;
			/*---------------------------------------------------------------------------------------------------------*/
		default :
			FreeVendCH_1State = 0;
			break;
			/*---------------------------------------------------------------------------------------------------------*/
		}
		/*---------------------------------------------------------------------------------------------------------*/
		/*---------------------------------------------------------------------------------------------------------*/

		break;
	case SoftFreeVendMode:
		/*---------------------------------------------------------------------------------------------------------*/
		/*CH_1 SoftFreeVendMode */
		FreeVendCH_1State++;
		/*---------------------------------------------------------------------------------------------------------*/
		switch(FreeVendCH_1State)
		{
		case 0:
			/*---------------------------------------------------------------------------------------------------------*/
			if (Chrg1State.chargerstate != Chrg1State.LastStatus) { return Conn1StateChange; }

			else if ((Chrg1State.chargerstate == Preparing)&&(FreeVendRemoteStop1Flag == RESET))
			{
				Chrg1State.StateFlags |= STARTCHARGE;
				Preparing_Flag = 1;
				PlugIn_Ch1_TimeOutFlag = SET;
				Timers.T_PlugIn_Ch1_TimeOut = ChrgConfig.ConnectionTimeOut + PlugInTimeAddUp;
			}
			else if (Chrg1State.chargerstate == Charging) { FreeVendCH_1State++; }
			else if (Chrg1State.chargerstate == Available)  { FreeVendRemoteStop1Flag = RESET; }
			break;
			/*---------------------------------------------------------------------------------------------------------*/
		case 1:
			/*---------------------------------------------------------------------------------------------------------*/
			if (Chrg1State.chargerstate == Finishing)
			{
				Conn1OcppSes.OcppFlags |= StopTransFlag;
				FreeVendCH_1State++;
				return Conn1StateChange;
			}
			/*---------------------------------------------------------------------------------------------------------*/
			else if (Chrg1State.chargerstate == SuspendedEV)
			{
				if(ChrgConfig.StopTransactionOnEVSideDisconnect){
					Conn1OcppSes.OcppFlags |= StopTransFlag;
				    FreeVendCH_1State++;
				    return Conn1StateChange;}

				else if(!ChrgConfig.StopTransactionOnEVSideDisconnect){
				    FreeVendCH_1State++;
				    return Conn1StateChange;
				}
			}
			/*---------------------------------------------------------------------------------------------------------*/
			else if (Chrg1State.chargerstate == Faulted)
			{
				Conn1OcppSes.OcppFlags |= StopTransFlag;
				FreeVendCH_1State++;
				return Conn1StateChange;
			}
			/*---------------------------------------------------------------------------------------------------------*/
			else if (Chrg1State.chargerstate != Chrg1State.LastStatus) { return Conn1StateChange; }
			/*---------------------------------------------------------------------------------------------------------*/
			break;
			/*---------------------------------------------------------------------------------------------------------*/
		case 2:
			/*---------------------------------------------------------------------------------------------------------*/
			if (Chrg1State.chargerstate != Chrg1State.LastStatus)
			{
				FreeVendCH_1State = 0;
				return Conn1StateChange;
			}
			break;
			/*---------------------------------------------------------------------------------------------------------*/
		default:
			FreeVendCH_1State = 0;
			break;

		}
		/*---------------------------------------------------------------------------------------------------------*/
	default :  break;
	/*---------------------------------------------------------------------------------------------------------*/
	}
	/*---------------------------------------------------------------------------------------------------------*/
	return NoStateChange;
}
/****************************************************************************************************************************************/
/************************************************* FirmwareStatusUpdateAndReset *********************************************************/
/****************************************************************************************************************************************/
uint8_t FirmwareStatusUpdateAndReset(time_t realtime)
{
	/*Firmware Update Reset*/
	if ((FirmwareInfo.StartTime <= realtime) && (FirmwareInfo.FirmUpdateFlag == SET))
	{
		/*---------------------------------------------------------------------------------------------------------*/
		switch(ChrgNState.FirmwareState)
		{
		case Idle:
			/*---------------------------------------------------------------------------------------------------------*/
			if (Chrg1State.chargerstate == Faulted)
			{   ChrgNState.FirmwareState = Downloading; ChrgNStateSecSer.FirmwareState = Downloading;  }        // Start firmware downloading
			else if (Chrg1State.chargerstate == Unavailable)
			{	ChrgNState.FirmwareState = Downloading;  ChrgNStateSecSer.FirmwareState = Downloading;   }      // Start firmware downloading
			else if (Chrg1State.chargerstate == Available)
			{	ChrgNState.FirmwareState = Downloading;  ChrgNStateSecSer.FirmwareState = Downloading;   }      // Start firmware downloading
			else if (StateCheck())
			{	ChrgNState.FirmwareState = Downloading;  ChrgNStateSecSer.FirmwareState = Downloading;   }      // Start firmware downloading
			/*---------------------------------------------------------------------------------------------------------*/
			break;
		case Downloading:
			/*---------------------------------------------------------------------------------------------------------*/
			if (ChrgNState.FirmwareLastState == Downloading) //&& (Chrg1State.LastStatus == Available))
			{
				switch(FirmwareInfo.AccessType)
				{
				case FTP:
				if(WsOverWiFi){
					ChrgNState.chargerstate = Unavailable;
					ChrgNState.FirmwareState = Downloaded;
					SendFirmStatusNotification(&ChrgNState,&PrimWebSock);/* MsgResponseId = FirmStatusRsp;*/
					SendFirmwareURL_ToWiFi((char*)FirmwareInfo.Location,FirmwareUpdateThHttps);
				}
				else if(WsOverGSM){
					if(GetNewFirmwareFTP((char *)FirmwareInfo.Location)) {
						ChrgNState.FirmwareState = Downloaded;
						ChrgNState.chargerstate = Unavailable;
					}     /* Get new firmware */
					else {
						ChrgNState.FirmwareState = DownloadFailed;
						ChrgNState.chargerstate = Unavailable;
					    /*FirmwareInfo.Retries--;*/ }
				}
				break;

				case HTTPS:
					if(WsOverWiFi){
						SendFirmwareURL_ToWiFi((char*)FirmwareInfo.Location,FirmwareUpdateThHttps);
						ChrgNState.FirmwareState = Downloaded;
						ChrgNState.chargerstate = Unavailable;
					}
					else if(WsOverGSM){
						if(GetNewFirmware(FirmwareInfo.Location)) {
							ChrgNState.FirmwareState = Downloaded;
						    ChrgNStateSecSer.FirmwareState = Downloaded;
						    ChrgNState.chargerstate = Unavailable;
						}                /* Get new firmware */
						else {
							ChrgNState.FirmwareState = DownloadFailed;
							ChrgNStateSecSer.FirmwareState = DownloadFailed;
						}
					}
					break;

					default :
						break;
				}
			}
			/*---------------------------------------------------------------------------------------------------------*/
			else if ((ChrgNState.FirmwareLastState == Downloading) && (Chrg1State.LastStatus == Faulted))
			{
				switch(FirmwareInfo.AccessType)
				{
				case FTP:
				if(WsOverWiFi){
					SendFirmwareURL_ToWiFi((char*)FirmwareInfo.Location,FirmwareUpdateThHttps);
					ChrgNState.FirmwareState = Downloaded;
					ChrgNState.chargerstate = Unavailable;
				}
				else if(WsOverGSM){
					if(GetNewFirmwareFTP((char *)FirmwareInfo.Location)) {
						ChrgNState.FirmwareState = Downloaded;
						ChrgNState.chargerstate = Unavailable;
					}     /* Get new firmware */
					else {
						ChrgNState.FirmwareState = DownloadFailed;
						ChrgNStateSecSer.FirmwareState = DownloadFailed;
					    /*FirmwareInfo.Retries--;*/ }
				}
				break;

				case HTTPS:
					if(WsOverWiFi){
						SendFirmwareURL_ToWiFi((char*)FirmwareInfo.Location,FirmwareUpdateThHttps);
						ChrgNState.FirmwareState = Downloaded;
					}
					else if(WsOverGSM){
						if(GetNewFirmware(FirmwareInfo.Location)) {
							ChrgNState.FirmwareState = Downloaded;
							ChrgNState.chargerstate = Unavailable;
						}                /* Get new firmware */
						else {
							ChrgNState.FirmwareState = DownloadFailed;
							ChrgNStateSecSer.FirmwareState = DownloadFailed;
						}
					}
					break;

				default:
					break;
				}
			}
			/*---------------------------------------------------------------------------------------------------------*/
			else if ((ChrgNState.FirmwareLastState == Downloading) && (CheckConnectorState()))
			{
				switch(FirmwareInfo.AccessType)
				{
				case FTP:
				if(WsOverWiFi){
					SendFirmwareURL_ToWiFi((char*)FirmwareInfo.Location,FirmwareUpdateThHttps);
					ChrgNState.FirmwareState = Downloaded;
					ChrgNState.chargerstate = Unavailable;
				}
				else if(WsOverGSM){
					if(GetNewFirmwareFTP((char *)FirmwareInfo.Location)) {
						ChrgNState.FirmwareState = Downloaded;
						ChrgNState.chargerstate = Unavailable;
					}     /* Get new firmware */
					else {
						ChrgNState.FirmwareState = DownloadFailed;
						ChrgNStateSecSer.FirmwareState = DownloadFailed;
					    /*FirmwareInfo.Retries--;*/ }
				}
				break;

				case HTTPS:
					if(WsOverWiFi){
						SendFirmwareURL_ToWiFi((char*)FirmwareInfo.Location,FirmwareUpdateThHttps);
						ChrgNState.FirmwareState = Downloaded;
						ChrgNState.chargerstate = Unavailable;
					}
					else if(WsOverGSM){
						if(GetNewFirmware(FirmwareInfo.Location)) {
							ChrgNState.FirmwareState = Downloaded;
							ChrgNState.chargerstate = Unavailable;
						}                /* Get new firmware */
						else {
							ChrgNState.FirmwareState = DownloadFailed;
							ChrgNStateSecSer.FirmwareState = DownloadFailed;
						}
					}
					break;

				default:
					break;
				}
			}
			/*---------------------------------------------------------------------------------------------------------*/
			break;
		case Downloaded:
			/*---------------------------------------------------------------------------------------------------------*/
			 if (ChrgNState.FirmwareLastState == Downloaded && WsOverGSM)  {
				 ChrgNState.FirmwareState = Installing;
				 ChrgNStateSecSer.FirmwareState = Installing;
			 }
			 else if (ChrgNState.FirmwareLastState == Downloaded && WsOverWiFi && ota_in_progress)  {
				 ChrgNState.FirmwareState = Installing;
				 ChrgNStateSecSer.FirmwareState = Installing;
			 }

			 /*---------------------------------------------------------------------------------------------------------*/
			break;
		case DownloadFailed:
			/*---------------------------------------------------------------------------------------------------------*/
			if (FirmwareInfo.Retries != 0)
			{
				if(FirmwareTimer >= FirmwareInfo.RetryInterval)   {  ChrgNState.FirmwareState = Downloading;  ChrgNStateSecSer.FirmwareState = Downloading;  FirmwareInfo.Retries--; FirmwareTimer = 0; }
				if (FirmwareLastTime != FirmwareTimer) {
					FirmwareLastTime = FirmwareTimer;
					printf("<*** Firmware Retire Count = '%u', RetryInterval = '%u', Next Retry in Seconds = '%u' ***>\n",FirmwareInfo.Retries,FirmwareInfo.RetryInterval,FirmwareTimer);
				}
			}
			else
			{
				if (FirmwareInfo.Retries == 0 &&  !WsOverWiFi)
				{
					FirmwareInfo.FirmUpdateFlag = RESET;  ChrgNState.FirmwareLastState = RESET; ChrgNState.FirmwareState = Idle;
					ChrgNState.chargerstate = Available; Chrg1State.chargerstate = Available;
					printf("<******** Firmware DownloadFailed ********>\n");
				}
			}
			/*---------------------------------------------------------------------------------------------------------*/
			break;
		case Installing:
			/*---------------------------------------------------------------------------------------------------------*/
			if ((FirmwareInfo.FirmUpdateFlag == SET) && (ChrgNState.FirmwareLastState == Installing))
			{
				if (ChrgNState.chargerstate != Unavailable) { ChrgNState.chargerstate = Unavailable; }
				else if (Chrg1State.chargerstate != Unavailable) { Chrg1State.chargerstate = Unavailable; }
				else if (ChrgNStateSecSer.FirmwareState != Installing) { ChrgNStateSecSer.FirmwareState = Installing; }
				else if (ChrgNState.LastStatus == Unavailable)    {
					GSMCloseWebSocConnection();
					//UpdateFirmwareUpdateCounter();  // todo
					SystemReset();           // Reset the unit
				}
			}
			/*---------------------------------------------------------------------------------------------------------*/
			break;
		case InstallationFailed:
			/*---------------------------------------------------------------------------------------------------------*/
			/*Firmware State changed in firmware status notification response */
			//if (ChrgNState.FirmwareLastState == InstallationFailed)  {  ChrgNState.FirmwareState = Idle;  }
			/*---------------------------------------------------------------------------------------------------------*/
			break;
		case Installed:
			/*---------------------------------------------------------------------------------------------------------*/
			/*Firmware State changed in firmware status notification response */
			/*---------------------------------------------------------------------------------------------------------*/
			break;
		default:	break;
		}
		/*---------------------------------------------------------------------------------------------------------*/
	}
	/*Firmware Update Via Configuration*/
//	if(FirmTest){
//
//		FirmwareInfo.FirmUpdateFlag = SET;
//		FirmwareInfo.RetryInterval = 20;
//		FirmwareInfo.AccessType = HTTPS;
//		FirmwareInfo.Retries = 3;
//		FirmTest = RESET;
////		ChrgNState.FirmwareState = Downloading;
////		sprintf(FirmwareInfo.Location,"https://zemetric-firmware-files.s3.amazonaws.com/EC211025V2010%u.zem",FirmTest);
//	}
	return 0;
}

//uint8_t FirmwareStatusUpdateAndReset(time_t realtime)
//{
//	/*Firmware Update Reset*/
//	if ((FirmwareInfo.StartTime <= realtime) && (FirmwareInfo.FirmUpdateFlag == SET))
//	{
//		/*---------------------------------------------------------------------------------------------------------*/
//		switch(ChrgNState.FirmwareState)
//		{
//		case Idle:
//			/*---------------------------------------------------------------------------------------------------------*/
//			if (Chrg1State.chargerstate == Faulted)
//			{   ChrgNState.FirmwareState = Downloading; ChrgNStateSecSer.FirmwareState = Downloading;  }        // Start firmware downloading
//			else if (Chrg1State.chargerstate == Unavailable)
//			{	ChrgNState.FirmwareState = Downloading;  ChrgNStateSecSer.FirmwareState = Downloading;   }      // Start firmware downloading
//			else if (Chrg1State.chargerstate == Available)
//			{	ChrgNState.FirmwareState = Downloading;  ChrgNStateSecSer.FirmwareState = Downloading;   }      // Start firmware downloading
//			else if (StateCheck())
//			{	ChrgNState.FirmwareState = Downloading;  ChrgNStateSecSer.FirmwareState = Downloading;   }      // Start firmware downloading
//			/*---------------------------------------------------------------------------------------------------------*/
//			break;
//		case Downloading:
//			/*---------------------------------------------------------------------------------------------------------*/
//			if (ChrgNState.FirmwareLastState == Downloading) //&& (Chrg1State.LastStatus == Available))
//			{
//				/*=================================================================================================================*/
//
//				if(WsOverWiFi){
//					switch(FirmwareInfo.AccessType)
//					{
//					case FTP:
//					    SendFirmwareURL_ToWiFi((char*)FirmwareInfo.Location,
//					    		FirmwareUpdateThftp);
//					    ChrgNState.FirmwareState = Downloaded;
//
////						if(GetNewFirmwareFTP((char *)FirmwareInfo.Location)) {  ChrgNState.FirmwareState = Downloaded; }     /* Get new firmware */
////					    else {  ChrgNState.FirmwareState = DownloadFailed;   /*FirmwareInfo.Retries--;*/ }
//				    break;
//				    case HTTPS:
//					    SendFirmwareURL_ToWiFi((char*)FirmwareInfo.Location,
//					    		FirmwareUpdateThHttps);
//					    ChrgNState.FirmwareState = Downloaded;
//
////					    if (GetNewFirmware(FirmwareInfo.Location)) {  ChrgNState.FirmwareState = Downloaded; ChrgNStateSecSer.FirmwareState = Downloaded; }                 /* Get new firmware */
////					else {  ChrgNState.FirmwareState = DownloadFailed;  ChrgNStateSecSer.FirmwareState = DownloadFailed; /* FirmwareInfo.Retries--;*/ }
//					break;
//				default :
//					break;
//				}
//				}
//
//				/*=================================================================================================================*/
//				else if(WsOverGSM){
//					switch(FirmwareInfo.AccessType)
//				{
//				case FTP:
//					if(GetNewFirmwareFTP((char *)FirmwareInfo.Location)) {  ChrgNState.FirmwareState = Downloaded; }     /* Get new firmware */
//					else {  ChrgNState.FirmwareState = DownloadFailed;   /*FirmwareInfo.Retries--;*/ }
//				break;
//				case HTTPS:
//					if (GetNewFirmware(FirmwareInfo.Location)) {  ChrgNState.FirmwareState = Downloaded; ChrgNStateSecSer.FirmwareState = Downloaded; }                 /* Get new firmware */
//					else {  ChrgNState.FirmwareState = DownloadFailed;  ChrgNStateSecSer.FirmwareState = DownloadFailed; /* FirmwareInfo.Retries--;*/ }
//					break;
//				default :
//					break;
//				}
//				}
//			}
//			/*---------------------------------------------------------------------------------------------------------*/
//			else if ((ChrgNState.FirmwareLastState == Downloading) && (Chrg1State.LastStatus == Faulted))
//			{
//				if(WsOverWiFi){
//					switch(FirmwareInfo.AccessType)
//					{
//					case FTP:
//					    SendFirmwareURL_ToWiFi((char*)FirmwareInfo.Location,
//					    		FirmwareUpdateThftp);
//					    ChrgNState.FirmwareState = Downloaded;
//
////						if(GetNewFirmwareFTP((char *)FirmwareInfo.Location)) {  ChrgNState.FirmwareState = Downloaded; }     /* Get new firmware */
////					    else {  ChrgNState.FirmwareState = DownloadFailed;   /*FirmwareInfo.Retries--;*/ }
//				    break;
//				    case HTTPS:
//					    SendFirmwareURL_ToWiFi((char*)FirmwareInfo.Location,
//					    		FirmwareUpdateThHttps);
//					    ChrgNState.FirmwareState = Downloaded;
//
////					    if (GetNewFirmware(FirmwareInfo.Location)) {  ChrgNState.FirmwareState = Downloaded; ChrgNStateSecSer.FirmwareState = Downloaded; }                 /* Get new firmware */
////					else {  ChrgNState.FirmwareState = DownloadFailed;  ChrgNStateSecSer.FirmwareState = DownloadFailed; /* FirmwareInfo.Retries--;*/ }
//					break;
//				default :
//					break;
//				}
//				}
//
//				/*=================================================================================================================*/
//				else if(WsOverGSM){
//					switch(FirmwareInfo.AccessType)
//				{
//				case FTP:
//					if(GetNewFirmwareFTP((char *)FirmwareInfo.Location)) {  ChrgNState.FirmwareState = Downloaded; }     /* Get new firmware */
//					else {  ChrgNState.FirmwareState = DownloadFailed;   /*FirmwareInfo.Retries--;*/ }
//				break;
//				case HTTPS:
//					if (GetNewFirmware(FirmwareInfo.Location)) {  ChrgNState.FirmwareState = Downloaded; ChrgNStateSecSer.FirmwareState = Downloaded; }                 /* Get new firmware */
//					else {  ChrgNState.FirmwareState = DownloadFailed;  ChrgNStateSecSer.FirmwareState = DownloadFailed; /* FirmwareInfo.Retries--;*/ }
//					break;
//				default :
//					break;
//				}
//				}
//			}
//			/*---------------------------------------------------------------------------------------------------------*/
//			else if ((ChrgNState.FirmwareLastState == Downloading) && (CheckConnectorState()))
//			{
//				if(WsOverWiFi){
//					switch(FirmwareInfo.AccessType)
//					{
//					case FTP:
//					    SendFirmwareURL_ToWiFi((char*)FirmwareInfo.Location,
//					    		FirmwareUpdateThftp);
//					    ChrgNState.FirmwareState = Downloaded;
//
////						if(GetNewFirmwareFTP((char *)FirmwareInfo.Location)) {  ChrgNState.FirmwareState = Downloaded; }     /* Get new firmware */
////					    else {  ChrgNState.FirmwareState = DownloadFailed;   /*FirmwareInfo.Retries--;*/ }
//				    break;
//				    case HTTPS:
//					    SendFirmwareURL_ToWiFi((char*)FirmwareInfo.Location,
//					    		FirmwareUpdateThHttps);
//					    ChrgNState.FirmwareState = Downloaded;
//
////					    if (GetNewFirmware(FirmwareInfo.Location)) {  ChrgNState.FirmwareState = Downloaded; ChrgNStateSecSer.FirmwareState = Downloaded; }                 /* Get new firmware */
////					else {  ChrgNState.FirmwareState = DownloadFailed;  ChrgNStateSecSer.FirmwareState = DownloadFailed; /* FirmwareInfo.Retries--;*/ }
//					break;
//				default :
//					break;
//				}
//				}
//
//				/*=================================================================================================================*/
//				else if(WsOverGSM){
//					switch(FirmwareInfo.AccessType)
//				{
//				case FTP:
//					if(GetNewFirmwareFTP((char *)FirmwareInfo.Location)) {  ChrgNState.FirmwareState = Downloaded; }     /* Get new firmware */
//					else {  ChrgNState.FirmwareState = DownloadFailed;   /*FirmwareInfo.Retries--;*/ }
//				break;
//				case HTTPS:
//					if (GetNewFirmware(FirmwareInfo.Location)) {  ChrgNState.FirmwareState = Downloaded; ChrgNStateSecSer.FirmwareState = Downloaded; }                 /* Get new firmware */
//					else {  ChrgNState.FirmwareState = DownloadFailed;  ChrgNStateSecSer.FirmwareState = DownloadFailed; /* FirmwareInfo.Retries--;*/ }
//					break;
//				default :
//					break;
//				}
//				}
//			}
//			/*---------------------------------------------------------------------------------------------------------*/
//			break;
//		case Downloaded:
//			/*---------------------------------------------------------------------------------------------------------*/
//			 if (ChrgNState.FirmwareLastState == Downloaded)  {  ChrgNState.FirmwareState = Installing; ChrgNStateSecSer.FirmwareState = Installing;  }
//			 /*---------------------------------------------------------------------------------------------------------*/
//			break;
//		case DownloadFailed:
//			/*---------------------------------------------------------------------------------------------------------*/
//			if (FirmwareInfo.Retries != 0)
//			{
//				if(FirmwareTimer >= FirmwareInfo.RetryInterval)   {  ChrgNState.FirmwareState = Downloading;  ChrgNStateSecSer.FirmwareState = Downloading;  FirmwareInfo.Retries--; FirmwareTimer = 0; }
//				if (FirmwareLastTime != FirmwareTimer) {
//					FirmwareLastTime = FirmwareTimer;
//					printf("<*** Firmware Retire Count = '%u', RetryInterval = '%u', Next Retry in Seconds = '%u' ***>\n",FirmwareInfo.Retries,FirmwareInfo.RetryInterval,FirmwareTimer);
//				}
//			}
//			else
//			{
//				if (FirmwareInfo.Retries == 0)
//				{
//					FirmwareInfo.FirmUpdateFlag = RESET;  ChrgNState.FirmwareLastState = RESET; ChrgNState.FirmwareState = Idle;
//					ChrgNState.chargerstate = Available; Chrg1State.chargerstate = Available;
//					printf("<******** Firmware DownloadFailed ********>\n");
//				}
//			}
//			/*---------------------------------------------------------------------------------------------------------*/
//			break;
//		case Installing:
//			/*---------------------------------------------------------------------------------------------------------*/
//			if ((FirmwareInfo.FirmUpdateFlag == SET) && (ChrgNState.FirmwareLastState == Installing))
//			{
//				if (ChrgNState.chargerstate != Unavailable) { ChrgNState.chargerstate = Unavailable; }
//				else if (Chrg1State.chargerstate != Unavailable) { Chrg1State.chargerstate = Unavailable; }
//				else if (ChrgNStateSecSer.FirmwareState != Installing) { ChrgNStateSecSer.FirmwareState = Installing; }
//				else if (ChrgNState.LastStatus == Unavailable)    {
//					GSMCloseWebSocConnection();
//					//UpdateFirmwareUpdateCounter();  // todo
//					SystemReset();           // Reset the unit
//				}
//			}
//			/*---------------------------------------------------------------------------------------------------------*/
//			break;
//		case InstallationFailed:
//			/*---------------------------------------------------------------------------------------------------------*/
//			/*Firmware State changed in firmware status notification response */
//			//if (ChrgNState.FirmwareLastState == InstallationFailed)  {  ChrgNState.FirmwareState = Idle;  }
//			/*---------------------------------------------------------------------------------------------------------*/
//			break;
//		case Installed:
//			/*---------------------------------------------------------------------------------------------------------*/
//			/*Firmware State changed in firmware status notification response */
//			/*---------------------------------------------------------------------------------------------------------*/
//			break;
//		default:	break;
//		}
//		/*---------------------------------------------------------------------------------------------------------*/
//	}
//	/*Firmware Update Via Configuration*/
////	if(FirmTest){
////
////		FirmwareInfo.FirmUpdateFlag = SET;
////		FirmwareInfo.RetryInterval = 20;
////		FirmwareInfo.AccessType = HTTPS;
////		FirmwareInfo.Retries = 3;
////		FirmTest = RESET;
//////		ChrgNState.FirmwareState = Downloading;
//////		sprintf(FirmwareInfo.Location,"https://zemetric-firmware-files.s3.amazonaws.com/EC211025V2010%u.zem",FirmTest);
////	}
//	return 0;
//}
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
uint8_t CheckConnectorState(void)
{
	uint8_t status = 0;
	if (Chrg1State.LastStatus == Faulted) { status++; }
	else if (Chrg1State.LastStatus == Unavailable) { status++; }
//	else if (Chrg1State.LastStatus == SuspendedEV) { return 0;}
//	else if (Chrg1State.LastStatus == SuspendedEVSE) { return 0;}
//	else if (Chrg1State.LastStatus == Finishing) { return 0;}
//	else if (Chrg1State.LastStatus == Reserved) { return 0;}
//	else if (Chrg1State.LastStatus == Occupied) { return 0;}
	if (status == 1) {return 1;}
	return 0;
}
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
char * GetStatusStr(uint8_t StsCode, uint8_t OcppPrt)
{
	switch(OcppPrt)
	{
	case Ocpp16:
		switch(StsCode)
		{
		case Available:     return "Available";
		case Preparing:     return "Preparing";
		case Charging:      return "Charging";
		case SuspendedEV:   return "SuspendedEV";
		case SuspendedEVSE: return "SuspendedEVSE";
		case Finishing:     return "Finishing";
		case Reserved:      return "Reserved";
		case Unavailable:   return "Unavailable";
		case Faulted:       return "Faulted";
		default : return "Unavailable";;
		}

	case Ocpp201:
		switch(StsCode)
		{
		case Available:     return "Available";
		case Preparing:     return "Occupied";
		case Charging:      return "Occupied";
		case SuspendedEV:   return "Occupied";
		case SuspendedEVSE: return "Occupied";
		case Finishing:     return "Occupied";
		case Reserved:      return "Reserved";
		case Unavailable:   return "Unavailable";
		case Faulted:       return "Faulted";
		default : return "Unavailable";;
		}

	default:
		printf("Get STR: ERROR - Wrong OCPP Protocol Version\n");
		return "Unavailable";
	}
	return "Unavailable";
}

/****************************************************************************************************************************************/
/************************************************** Get Error Code Str ******************************************************************/
/****************************************************************************************************************************************/
char * GetErrorCodeStr(uint8_t ErrorCode)
{
	switch(ErrorCode)
	{
	  case ConnectorLockFailure: return "ConnectorLockFailure";
	  case EVCommunicationError: return "EVCommunicationError";
	  case GroundFailure:        return "GroundFailure";
	  case HighTemperature:      return "HighTemperature";
	  case InternalError:        return "InternalError";
	  case LocalListConflict:    return "LocalListConflict";
	  case NoError:              return "NoError";
	  case OtherError:           return "OtherError";
	  case OverCurrentFailure:   return "OverCurrentFailure";
	  case OverVoltage:          return "OverVoltage";
	  case PowerMeterFailure:    return "PowerMeterFailure";
	  case PowerSwitchFailure:   return "PowerSwitchFailure";
	  case ReaderFailure:        return "ReaderFailure";
	  case ResetFailure:         return "ResetFailure";
	  case UnderVoltage:         return "UnderVoltage";
	  case WeakSignal:           return "WeakSignal";
	  case CABLE_TAMPER_ALERT:   return /*"CABLE_TAMPER_ALERT"*/"OtherError";
//	  case CCID: return "CCID";
	}
	return "OtherError";
}

/****************************************************************************************************************************************/
/*************************************************** Get Vendor Error Code Str *****************************************************************/
/****************************************************************************************************************************************/
char * GetVendorErrorCodeStr(uint16_t ErrorCode)
{
	printf("<---- Vendor Error Code = '%d' ---->\n",ErrorCode);

	switch(ErrorCode)
	{
	  case ConnectorLockFailure:    return "ConnectorLockFailure";
	  case EVCommunicationError:    return "EVCommunicationError";
	  case GroundFailure:           return "GroundFailure";
	  case HighTemperature:         return "HighTemperature";
	  case InternalError:           return "InternalError";
	  case LocalListConflict:       return "LocalListConflict";
	  case NoError:                 return "NoError";
	  case OtherError:              return "OtherError";
	  case OverCurrentFailure:      return "OverCurrentFailure";
	  case OverVoltage:             return "OverVoltage";
	  case PowerMeterFailure:       return "PowerMeterFailure";
	  case PowerSwitchFailure:      return "PowerSwitchFailure";
	  case ReaderFailure:           return "ReaderFailure";
	  case ResetFailure:            return "ResetFailure";
	  case UnderVoltage:            return "UnderVoltage";
	  case WeakSignal:              return "WeakSignal";
	  case SDcardNotFound:          return "SDCardNotFound";
	  case GSMWeakSignalStrength:   return "WeakSignalStrength";
	  case RS485CommError:          return "RS485CommError";
	  case RFID1ReaderFailure:      return "ReaderFailure";
	  case RFID2ReaderFailure:      return "ReaderFailure";
	  case CABLE_TAMPER_ALERT:      return "CABLE_TAMPER_ALERT";
	  case DOOR_OPEN_ALERT:         return "DOOR OPEN ALERT";
//	  case CCID:   return "CCID";
	}
	return "OtherError";
}



/****************************************************************************************************************************************/
/**************************************************** Get Reason Str ********************************************************************/
/****************************************************************************************************************************************/
char * GetReasonStr(uint8_t Reason)
{
	switch(Reason)
	{
	case EmergencyStop:   return"EmergencyStop";
	case EVDisconnected:  return"EVDisconnected";
	case HardReset:       return"HardReset";
	case Local:           return"Local";
	case Other:           return"Other";
	case PowerLoss:       return"PowerLoss";
	case Reboot:          return"Reboot";
	case Remote:          return"Remote";
	case SoftReset:       return"SoftReset";
	case UnlockCommand:   return"UnlockCommand";
	case DeAuthorized:    return"DeAuthorized";
	}
	return "Other";
}

/****************************************************************************************************************************************/
/************************************************* Get Firm Status Str ******************************************************************/
/****************************************************************************************************************************************/
char * GetFirmStatusStr(uint8_t Status)
{
	switch(Status)
	{
	case Downloading:         return"Downloading";
	case DownloadFailed:      return"DownloadFailed";
	case Downloaded:          return"Downloaded";
	case Idle:                return"Idle";
	case Installing:          return"Installing";
	case InstallationFailed:  return"InstallationFailed";
	case Installed:           return"Installed";
	}
	return "Idle";
}


/****************************************************************************************************************************************/
/**************************************************** Get ContextType Str ********************************************************************/
/****************************************************************************************************************************************/
char * GetStr(uint8_t ResType)
{
	switch(ResType)
	{
	case Accepted:       return"Accepted";
	case Rejected:       return"Rejected";
	case NotSupported:   return"NotSupported";
	case RebootRequired: return"RebootRequired";
	case Unknown:        return"Unknown";
	case Scheduled:      return"Scheduled";
	}
	return "Unknown";
}
/****************************************************************************************************************************************/
/**************************************************** Get ContextType Str ********************************************************************/
/****************************************************************************************************************************************/
char * GetConextStr(uint8_t ContextType)
{
	switch(ContextType)
	{
	case Clock:    return"Clock";
	case Periodic: return"Periodic";
	case Trigger:  return"Trigger";
	}
	return "Other";
}
uint8_t StateCheck(void)
{
	if (Chrg1State.chargerstate == Preparing) { return 0;}
	else if (Chrg1State.chargerstate == Charging) { return 0;}
	else if (Chrg1State.chargerstate == SuspendedEV) { return 0;}
	else if (Chrg1State.chargerstate == SuspendedEVSE) { return 0;}
	else if (Chrg1State.chargerstate == Finishing) { return 0;}
	else if (Chrg1State.chargerstate == Reserved) { return 0;}
	else if (Chrg1State.chargerstate == Occupied) { return 0;}
	else if (Chrg1State.chargerstate == 0) { return 0;}

	if (Chrg2State.chargerstate == Preparing) { return 0;}
	else if (Chrg2State.chargerstate == Charging) { return 0;}
	else if (Chrg2State.chargerstate == SuspendedEV) { return 0;}
	else if (Chrg2State.chargerstate == SuspendedEVSE) { return 0;}
	else if (Chrg2State.chargerstate == Finishing) { return 0;}
	else if (Chrg2State.chargerstate == Reserved) { return 0;}
	else if (Chrg2State.chargerstate == Occupied) { return 0;}
	else if (Chrg2State.chargerstate == 0) { return 0;}

	return 1;
}

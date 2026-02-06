/*
 * ExtFlash&Config.c
 *
 *  Created on: Nov 25, 2024
 *      Author: Ankit
 */


#include"main.h"
#include"LocalAuthList.h"
#include "Variable.h"
#include "ExtFlash.h"
#include"Gsm.h"
#include"ChargState.h"
#include"SdCard.h"
#include"OcppApi.h"
#include "ChargingProfile.h"


ChargeConfig ChrgConfig = {0} ;  // Charger Configuration
FirmInfo FirmwareInfo = {0};     // Firmware information
TypedefProfileInfo CP_MaxProfile[CPMPCount];
TypedefProfileInfo TxDefaultProfileCon0[CPMPCount], TxDefaultProfileCon1[TDPCountGun1];
TypedefProfileInfo TxProfileConn1;
TypedefProfileInfo DefTxDefaultProfileCon0, DefTxDefaultProfileCon1;
TypedefGetCompositeStruct GetCompositeGun0, GetCompositeGun1;
uint32_t Idtag_list[10];

/*---------------------------------------------------------------------------------------------------------*/
void CsLow(void){ HAL_GPIO_WritePin(FCS_GPIO_Port, FCS_Pin, 0); __NOP(); __NOP();__NOP(); __NOP(); __NOP(); __NOP(); }
void CsHi(void){ HAL_GPIO_WritePin(FCS_GPIO_Port, FCS_Pin, 1); __NOP(); __NOP();__NOP(); __NOP(); __NOP(); __NOP(); }

/*---------------------------------------------------------------------------------------------------------*/
uint32_t Idtag_list[10];
/*---------------------------------------------------------------------------------------------------------*/
uint8_t DownloadPercent = 0 , ChangePercent = 0;
uint8_t Wpage[258] = {0},ChkBuff[258] ; uint16_t pindx = 0;
uint32_t NWritAdrs = 0 , FirmwareSize = 0 , Pages = 0;
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/

void InitSaveHexFile(void)
{
	uint32_t i = 0;	for(i = 0; i < 1048576; i += 4096){	ExtfErase(Sec4Kb,i); }
	memset(Wpage,0xff,256);
	NWritAdrs = 0; FirmwareSize = 0; Pages = 0; DownloadPercent = 0;
}
/*---------------------------------------------------------------------------------------------------------*/
uint8_t ParseZemFile(char * hstr)
{
	if(hstr[0] == 'Z') // Data
	{
		uint32_t Fadrs = 0;
		unsigned int i ,  hb , cs = 0 ;
		sscanf(hstr+2,"%06lx",&Fadrs);
		for(i = 0; i < 514; i+=2)
		{
			sscanf(&hstr[i+9],"%02x",&hb); cs = cs+hb;
			Wpage[i/2] = hb;
		}
		WatchDogRefresh();
		cs++; cs&=255;
		if(!cs)
		{
			if(NWritAdrs == Fadrs)
			{
				ExtfWrite(Wpage,NWritAdrs,256);
				ExtfRead(ChkBuff,NWritAdrs,256);
				for(i = 0; i < 256; i++)
				{
					if(Wpage[i] != ChkBuff[i]){
						PlayBuzzer(3);
						printf("<---- Flash Error ---->\r\n");
						return 0;
					}
				}
				Fadrs/=256;
				Fadrs = Fadrs*100/Pages;
				if((NWritAdrs == 0)||(Fadrs != DownloadPercent))
				{
					DownloadPercent = Fadrs; if(DownloadPercent >= 100){DownloadPercent = 100;}
					printf("<---- Firmware Downloading %u%c ---->\r\n",DownloadPercent,'%');
					//RS485Update();
				}
				NWritAdrs+=256; memset(Wpage,0xff,256);
				return 1;
			}
			else{
				printf("<---- Firmware File Error ---->\r\n");
				return 0;
			}
		}
		return 1;
	}
	else if(hstr[0] == 'L') // Length
	{
		InitSaveHexFile();
		sscanf(hstr+2,"%08lx:%08lx",&Pages,&FirmwareSize); Pages/=256;
		printf("<---- Firmware Size = %lu Bytes ---->\r\n",FirmwareSize);
		return 1;
	}
	else if(hstr[0] == 'E') // File End
	{
		ExtfWrite((uint8_t *)&NWritAdrs,0,4);
		return 2;
	}
	return 0;
}
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
uint32_t FlashSpiCom(uint32_t txdata , uint8_t dwth)
{
	uint32_t RxData = 0;
	uint8_t txBuf[4] = {0} , RxBuf[4] = {0} , i = 0 , ws = dwth - 8;
	if(ws > 24){ return 0; }
	for(i = 0; i < dwth; i+=8){ txBuf[i/8] = (uint8_t)(txdata >> ws); ws -= 8; }
	HAL_SPI_TransmitReceive(&hspi4, (uint8_t*)txBuf, (uint8_t *)RxBuf, dwth/8, 100);
	for(i = 0; i < dwth; i+=8){ RxData<<=8; RxData |= RxBuf[i/8];  }
	return RxData;
}
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
uint32_t FlashSpiCom_o(uint32_t txdata , uint8_t dwth)
{
	uint32_t RxData = 0 , tout = 0;
	uint8_t txByt , i = 0 , ws = dwth - 8;
	if(ws > 24){ return 0; }
	for(i = 0; i < dwth; i+=8)
	{
		txByt = (uint8_t)(txdata >> ws); ws -= 8; RxData<<=8;
		*((__IO uint8_t *)&hspi4.Instance->TXDR) = txByt;
		tout = HAL_GetTick();
		while(!__HAL_SPI_GET_FLAG(&hspi4, SPI_FLAG_TXP)){
			if((HAL_GetTick() - tout) > 200){ return 0; }
		}
		tout = HAL_GetTick();
		//while(!__HAL_SPI_GET_FLAG(&hspi4, SPI_FLAG_RXP)){
			//if((HAL_GetTick() - tout) > 200){ return 0; }
		//}
		txByt = *((__IO uint8_t *)&hspi4.Instance->RXDR);
		RxData |= txByt;
	}
	return RxData;
}

/*---------------------------------------------------------------------------------------------------------*/
uint8_t ExtfState(void)
{
	uint32_t FStatus = 0;
	CsLow(); FStatus = FlashSpiCom(0x0500,w16bit); CsHi();
	return FStatus;
}

/*---------------------------------------------------------------------------------------------------------*/
uint8_t ExtfEnWrite(void)
{
	CsLow(); FlashSpiCom(0x06,w8bit); CsHi();
	if(ExtfState() & 2){ return TRUE; }
	return FALSE;
}

/*---------------------------------------------------------------------------------------------------------*/
uint8_t ExtfBusy(void)
{
   uint32_t itk = HAL_GetTick();
   while(ExtfState() & 1){ if((HAL_GetTick() - itk) > 5000){ return FALSE; } }
   return TRUE;
}

/* -------------------------------------------------------------------------------------------------------------------------*/
uint32_t FlashMakeID(void)
{
   uint32_t Fid = 0;
   CsLow(); Fid = FlashSpiCom(0x9f,w8bit); Fid = FlashSpiCom(0,w24bit); CsHi();
   return Fid;
}

/* -------------------------------------------------------------------------------------------------------------------------*/
uint8_t ExtfErase(uint8_t inst, uint32_t SecAdr)
{
	if(ExtfEnWrite())
	{
		CsLow();FlashSpiCom(inst,w8bit); FlashSpiCom(SecAdr,w24bit); CsHi();
		ExtfBusy();  return 1;
	}
	else{  printf("Flash Erase error\r\n"); }
	return 0;
}
/* -------------------------------------------------------------------------------------------------------------------------*/

void ExtfByteWrite(uint8_t *udbuff, uint32_t WrtAddress, uint16_t size)
{
	uint16_t p = 0;
	for(p = 0; p < size; p++)
	{
		if(ExtfEnWrite())
		{
			CsLow(); FlashSpiCom(0x02000000 | (WrtAddress +p), w32bit);
			FlashSpiCom(udbuff[p],w8bit);
			CsHi(); ExtfBusy();
		}
	}
}

/*---------------------------------------------------------------------------------------------------------*/
void ExtfWrite(uint8_t *udbuff, uint32_t WrtAddress, uint16_t size)
{
	uint16_t p = 0; //if(WrtAddress == 0){ printf("error:%lu\r\n",NWritAdrs); }
	if(ExtfEnWrite())
	{
		CsLow();  FlashSpiCom(0x02000000 | WrtAddress , w32bit);
		for(p = 0; p < size; p++){ FlashSpiCom(udbuff[p],w8bit); }
		CsHi(); ExtfBusy();
	}
}

/*---------------------------------------------------------------------------------------------------------*/
void ExtfRead(uint8_t *udbuff, uint32_t ReadAddress, uint16_t size)
{
	uint16_t p = 0;
	CsLow();  FlashSpiCom(0x03000000 | ReadAddress ,w32bit);
	for(p = 0; p < size; p++){ udbuff[p] = FlashSpiCom(0,w8bit); }
	CsHi();
}

/* -------------------------------------------------------------------------------------------------------------------------*/
void UpdateCacheList(void)
{
	ExtfErase(Sec4Kb,Cache_List_Adrs); HAL_Delay(50);
	ExtfByteWrite((uint8_t *)&CacheList,Cache_List_Adrs,sizeof(CacheList));
	HAL_Delay(10);
}
/*--------------------------------------------------------------------------------------------------------------------------------*/
void ClearFlashProfileList(void)
{
	ExFlashErase(Sec4Kb,PROFILE_ADRS);
	printf("\n<---- All Profile Cleared ---->\r\n");
}
/* -------------------------------------------------------------------------------------------------------------------------*/


// # Initlize Flash & Configure

void InitlizeFlash(void)
{
	uint32_t fid = FlashMakeID();
	if((fid == FlashId)||(fid == WinbondFlash) || (fid == WinbondFlash2) || (fid == WinbondFlash3))
	{
		if(ExtfEnWrite()){
			CsLow(); FlashSpiCom(0x010000,w24bit); CsHi(); ExtfBusy();
			printf("External FLASH OK\r\n");
		}
		else{ printf("External FLASH Error\r\n"); return; }
	}
	else{ printf("External FLASH Error\r\n"); }
}

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
uint16_t GetCRC(uint8_t * MsgStr, uint16_t mlen)
{
	int16_t i = 0 , j = 0;	uint16_t CRCFull = 0xFFFF , CRCLSB;
	for (i = 0; i < mlen; i++)
	{
		CRCFull = (CRCFull ^ MsgStr[i]);
		for (j = 0; j < 8; j++)
		{
			CRCLSB = (CRCFull & 0x0001); CRCFull = ((CRCFull >> 1) & 0x7FFF);
			if(CRCLSB == 1){CRCFull = (CRCFull ^ 0xA001);}
		}
	}
	return CRCFull;
}

/*<-------------------------------------------------------------------------------------------------------------------------->*/

void ReadFlashData(void)
{

	ReadMeterData();                //
	ReadChargerConfiguration();     // Read Configuration
	ReadCacheList();                // Read Cache List
	ReadAuthList();                 // Read Auth List
	ReadProfile();                  // Read Profile
	ReadOnGoingTransaction();       // Read Transaction Id

	//ReadPowerUpCount();             // Read PowerUp count
}

/* -------------------------------------------------------------------------------------------------------------------------*/
/* -------------------------------------------------------------------------------------------------------------------------*/
void ReadOnGoingTransaction(void)
{

	if((ChrgConfig.Conn1_State == Charging)&&(ChrgConfig.Transaction_1 != 0))
	{
		Conn1OcppSes.StopReason = PowerLoss;
		Conn1OcppSes.OcppFlags |= StopTransFlag;
		Conn1OcppSes.transactionId = ChrgConfig.Transaction_1;
		printf("<******************* Stop Transaction Connector One -----\r\n");
	}
}



/* -------------------------------------------------------------------------------------------------------------------------*/
void ReadChargerConfiguration(void)
{
	char *data = {0};
    static _Bool LastStateChargerMode = 0;

	sprintf(ChrgConfig.SerialNumber,"Z%08lX%08lX",
				(uint32_t)(READ_REG(*((uint32_t *)UID_BASE))),
				(uint32_t)(READ_REG(*((uint32_t *)UID_BASE+8U))));

	sprintf(ChrgConfig.ChargePointID,"%s",ChrgConfig.SerialNumber);


	strcpy(Chrg1State.SupportMailId, "blinksupport@charging.com");
	strcpy(Chrg1State.Supportcontact, "        +91 1234567890");



	ExtfRead((uint8_t *)&ChrgConfig,COFIG_ADRS,sizeof(ChrgConfig));
	printf("<-- Configuration Version             : '%lX'-->\r\n",ChrgConfig.ConfigVer);
	/*--------------------------------------------------------------------------------------*/
	if(ChrgConfig.ConfigVer != ConfigVersion)
	{
		sprintf(ChrgConfig.SimNumber,"NA");
		printf("<--No configuration found-->\r\n");
		ClearFlash();
		SettodefaultConfig();
	}
	else
	{
		if(!strstr(ChrgConfig.FirmVersion,FirmwareVersion))// new firmware updated
		{
			printf("<--New firmware installed -->\r\n");
			sprintf(ChrgConfig.FirmVersion,FirmwareVersion);
		    SaveConfiguration();
			ChrgNState.FirmwareState = Installed;
			ChrgNStateSecSer.FirmwareState = Installed;
			ChrgConfig.FirmwareKey = 0;
		}
		else {
			ChrgNState.FirmwareState = Idle;
			ChrgNStateSecSer.FirmwareState = Idle;
		}
	}

	if(LastStateChargerMode){ ChrgConfig.FreeVendMode = 1; }

	LocalIDTagListInfo.listVersion = ChrgConfig.LocalAuthListVersion;  // Update local List Version

	printf("<-- Charger Model                     : '%s'-->\r\n",ChrgConfig.Model);
	printf("<-- Charger SerialNumber              : '%s'-->\r\n",ChrgConfig.SerialNumber);
	printf("<-- ChargePointID                     : '%s'-->\r\n",ChrgConfig.ChargePointID);
	printf("<-- Primary URL                       : '%s'-->\r\n",ChrgConfig.PrimeWsUrl);
//	printf("<-- Secondary URL                     : '%s'-->\r\n",ChrgConfig.SecWsUrl);
	printf("<-- Operator APN                      : '%s'-->\r\n",ChrgConfig.OperatorAPN);
//	printf("<-- HeartbeatInterval                 : '%d'-->\r\n",ChrgConfig.HeartbeatInterval);
	printf("<-- MeterValueSampleInterval          : '%d'-->\r\n",ChrgConfig.MeterValueSampleInterval);
	printf("<-- ConnectionTimeOut                 : '%d'-->\r\n",ChrgConfig.ConnectionTimeOut);
	printf("<-- TransactionMessageRetryInterval   : '%d'-->\r\n",ChrgConfig.TransactionMessageRetryInterval);
	printf("<-- GetConfigurationMaxKeys           : '%d'-->\r\n",ChrgConfig.GetConfigurationMaxKeys);
	printf("<-- LocalAuthListMaxLength            : '%d'-->\r\n",ChrgConfig.LocalAuthListMaxLength);
	printf("<-- ClockAlignedDataInterval          : '%d'-->\r\n",ChrgConfig.ClockAlignedDataInterval);

	printf("<-- Conn0Availability                 : '%d'-->\r\n",ChrgConfig.Conn0Availability);
	printf("<-- Conn1Availability                 : '%d'-->\r\n",ChrgConfig.Conn1Availability);
//	printf("<-- ChrgConfig.FreeVendMode           : '%d'-->\r\n",ChrgConfig.FreeVendMode);
	printf("<-- ChrgConfig.WifiSSID          : '%s'-->\r\n",ChrgConfig.WifiSSID);                                        UpdateLogFile(data);
	printf("<-- ChrgConfig.WifiPass          : '%s'-->\r\n",ChrgConfig.WifiPass);

	sprintf(data,"<-- Charger Model                     : '%s'-->\r\n",ChrgConfig.Model);                           UpdateLogFile(data);
//	sprintf(data,"<-- Charger SerialNumber              : '%s'-->\r\n",ChrgConfig.SerialNumber);                    UpdateLogFile(data);
//	sprintf(data,"<-- ChargePointID                     : '%s'-->\r\n",ChrgConfig.ChargePointID);                   UpdateLogFile(data);
//	sprintf(data,"<-- Primary URL                       : '%s'-->\r\n",ChrgConfig.PrimeWsUrl);                      UpdateLogFile(data);
//	sprintf(data,"<-- Secondary URL                     : '%s'-->\r\n",ChrgConfig.SecWsUrl);                        UpdateLogFile(data);
//	sprintf(data,"<-- Operator APN                      : '%s'-->\r\n",ChrgConfig.OperatorAPN);                     UpdateLogFile(data);
//	sprintf(data,"<-- HeartbeatInterval                 : '%d'-->\r\n",ChrgConfig.HeartbeatInterval);               UpdateLogFile(data);
//	sprintf(data,"<-- MeterValueSampleInterval          : '%d'-->\r\n",ChrgConfig.MeterValueSampleInterval);        UpdateLogFile(data);
//	sprintf(data,"<-- ConnectionTimeOut                 : '%d'-->\r\n",ChrgConfig.ConnectionTimeOut);               UpdateLogFile(data);
//	sprintf(data,"<-- TransactionMessageRetryInterval   : '%d'-->\r\n",ChrgConfig.TransactionMessageRetryInterval); UpdateLogFile(data);
//	sprintf(data,"<-- GetConfigurationMaxKeys           : '%d'-->\r\n",ChrgConfig.GetConfigurationMaxKeys);         UpdateLogFile(data);
//	sprintf(data,"<-- LocalAuthListMaxLength            : '%d'-->\r\n",ChrgConfig.LocalAuthListMaxLength);          UpdateLogFile(data);
//	sprintf(data,"<-- ClockAlignedDataInterval          : '%d'-->\r\n",ChrgConfig.ClockAlignedDataInterval);        UpdateLogFile(data);
//	sprintf(data,"<-- GsmResetTimeOut                   : '%d'-->\r\n",ChrgConfig.GsmResetTimeOut);                 UpdateLogFile(data);

	if (ChrgConfig.GsmResetTimeOut == 0) {ChrgConfig.GsmResetTimeOut = GSM_RESET_TIMEOUT;  }  // Used for GSM Reboot Time Out

//	printf("<--AllowOfflineTxForUnknownId        : '%s'-->\r\n",ChrgConfig.AllowOfflineTxForUnknownId ? "true":"false");
//	printf("<--AuthorizationCacheEnabled         : '%s'-->\r\n",ChrgConfig.AuthorizationCacheEnabled ? "true":"false");
//	printf("<--AuthorizeRemoteTxRequests         : '%s'-->\r\n",ChrgConfig.AuthorizeRemoteTxRequests ? "true":"false");
//	printf("<--LocalAuthorizeOffline             : '%s'-->\r\n",ChrgConfig.LocalAuthorizeOffline ? "true":"false");
//	printf("<--LocalAuthListEnabled              : '%s'-->\r\n",ChrgConfig.LocalAuthListEnabled ? "true":"false");

	if(strstr(ChrgConfig.PrimeWsUrl,"zemetric") != 0) { ChrgConfig.ZP = SET; }     // Check Zemetic Priority And Set Flag
	else { ChrgConfig.ZP = RESET; }
}

/*---------------------------------------------------------------------------------------------------------*/
void SettodefaultConfig(void)
{


	sprintf(ChrgConfig.SerialNumber,"Z%08lX%08lX",
				(uint32_t)(READ_REG(*((uint32_t *)UID_BASE))),
				(uint32_t)(READ_REG(*((uint32_t *)UID_BASE+8U))));

	/*sprintf(ChrgConfig.SerialNumber,"Z004C003500003021");*/

	sprintf(ChrgConfig.ChargePointID,"%s",ChrgConfig.SerialNumber);
	printf("<--- Charger Serial Number = '%s'--->\r\n",ChrgConfig.SerialNumber);

	ChrgConfig.ConfigVer = ConfigVersion;
	sprintf(ChrgConfig.FirmVersion,FirmwareVersion);
	sprintf(ChrgConfig.Model,"ZM10048");
	sprintf(ChrgConfig.OperatorAPN,"Null");
	for(uint8_t i = 0;i<sizeof(ChrgConfig.PrimeWsUrl);i++) { ChrgConfig.PrimeWsUrl[i] = 0; }


	/*sprintf(ChrgConfig.PrimeWsUrl,"wss://chargers.qa1.depotco.siemens.cloud/ChargingStations/ocpp/testzemetric ");*/
	/*sprintf(ChrgConfig.PrimeWsUrl,"wss://dm.uat.incharge.network:443/ocpp");*/
/*	sprintf(ChrgConfig.PrimeWsUrl,"wss://csms-uat.blinknetwork.com/ocpp16");*/
	/*sprintf(ChrgConfig.SecWsUrl,"wss://dm.dev.incharge.network:443/ocpp");*/
	sprintf(ChrgConfig.PrimeWsUrl,"wss://csms.blinknetwork.com/ocpp16");
	/*sprintf(ChrgConfig.PrimeWsUrl,"wss://csms-uat.blinknetwork.com/ocpp16");*/
	/*	sprintf(ChrgConfig.PrimeWsUrl,"wss://dm.dev.incharge.network:443/ocpp");
	sprintf(ChrgConfig.SecWsUrl,"wss://dm.dev.incharge.network:443/ocpp");*/
/*	sprintf(ChrgConfig.PrimeWsUrl,"ws://f749cc9b1febd633.octt.openchargealliance.org:8603");*/

	sprintf(ChrgConfig.SecWsUrl,"000000000000000000000000000000000000");
    sprintf(ChrgConfig.HelplineNo,"888-998-2546");
	sprintf(ChrgConfig.ChargePointID,"%s",ChrgConfig.SerialNumber);  // Configurable

	sprintf(ChrgConfig.WelcomeMsg,"Welcome to Blink Smart EV Charging");
	sprintf(ChrgConfig.OfferMsg,"Flat 20%% Discount on Blink App");

	ChrgConfig.HeartbeatInterval = 300;  // default
	ChrgConfig.MeterValueSampleInterval = 120;

	ChrgConfig.AllowOfflineTxForUnknownId = FALSE;         // Boolean
	ChrgConfig.AuthorizationCacheEnabled = FALSE; 	   	   // Boolean

	ChrgConfig.LocalAuthorizeOffline = FALSE;              // Boolean
	ChrgConfig.StopTransactionOnEVSideDisconnect = FALSE;  // Boolean
	ChrgConfig.StopTransactionOnInvalidId = TRUE;          // Boolean
	ChrgConfig.LocalAuthListEnabled = FALSE;               // Boolean
	ChrgConfig.Config = 0;                                 // Boolean

//	ChrgConfig.ConnectorSwitch3to1PhaseSupported = FALSE;  // Boolean          // Not in use   // todo  ConnectorSwitch3to1PhaseSupported is used for load-balancing on-off flag
	ChrgConfig.LoadBalancing = TRUE;  // Boolean          // Not in use

	ChrgConfig.LocalPreAuthorize = FALSE;                  // Boolean          // Not in use
	ChrgConfig.ReserveConnectorZeroSupported = FALSE;      // Boolean          // Not in use
	ChrgConfig.AuthorizeRemoteTxRequests = FALSE; 	   	   // Boolean          // Not in use

	ChrgConfig.ConnectionTimeOut = 120;                 //Connector plug in time out
	ChrgConfig.ResetRetries = 3;

	ChrgConfig.TransactionMessageAttempts = 3;
	ChrgConfig.LocalAuthListMaxLength = LOCAL_LIST_COUNT;
	ChrgConfig.SendLocalListMaxLength = SEND_LOCAL_LIST_COUNT;
	ChrgConfig.MaxChargingProfilesInstalled = 3;

	ChrgConfig.TransactionMessageRetryInterval = 60;
	ChrgConfig.GetConfigurationMaxKeys = 43;

	ChrgConfig.ClockAlignedDataInterval = 0;

	ChrgConfig.GsmResetTimeOut = GSM_RESET_TIMEOUT;                        // Used for GSM Reset Time Out
	ChrgConfig.MinMaxCSQ = 0;                      //LightIntensity        // Not in use  // Used for Minimum and maximum CSQ
	ChrgConfig.SupportedFeatureProfilesMaxLength = CPMPCount;              // Not in use
	ChrgConfig.MaxEnergyOnInvalidId = 0;                                   // Not in use

	ChrgConfig.ChargeProfileMaxStackLevel = CPMPCount;
	ChrgConfig.ChargingScheduleMaxPeriods = 8;                             // Max charging schedule periods

	ChrgConfig.Conn0Availability = TRUE;
	ChrgConfig.Conn1Availability = TRUE;
	ChrgConfig.FreeVendMode = FALSE;

	ChrgConfig.Transaction_1 = FALSE;
	ChrgConfig.Conn1_State = FALSE;
	ChrgConfig.PluginTimeout = 120;
	ChrgConfig.LocalAuthListVersion = 0; //LocalIDTagListInfo.listVersion;
	ChrgConfig.TimeZone = 1;
	ChrgConfig.ParkingPaid = 0;
//	sprintf(ChrgConfig.PrimeWsUrl,"wss://ocpp-socket-dev.zemetric.com:443");
	ChrgNState.FirmwareState = 255;


	ChrgConfig.ChargingCost = 0.00f;
	ChrgConfig.ParkingCost  = 0.00f;
	ChrgConfig.SessionCost  = 0.00f;
	ChrgConfig.ParkingPaid = 0;

	ChrgConfig.WireChkPeriod = 20;



//	if (ChrgConfig.WifiPass[0] == 255){ memcpy(ChrgConfig.WifiPass, "123456789", sizeof(ChrgConfig.WifiPass)); }
//	if (ChrgConfig.WifiSSID[0] == 255){ memcpy(ChrgConfig.WifiSSID, "Blink_Network", sizeof(ChrgConfig.WifiSSID)); }

	sprintf(ChrgConfig.WifiPass, "123456789");
	sprintf(ChrgConfig.WifiSSID, "Blink_Network");
	printf("<-- WifiPass                 : '%s'-->\r\n",ChrgConfig.WifiPass);
	printf("<-- WifiSSID                 : '%s'-->\r\n",ChrgConfig.WifiSSID);



	SaveConfiguration();

}


/*---------------------------------------------------------------------------------------------------------*/
void SaveConfiguration(void)
{
	ChargeConfig tempconfig = {0};
	uint16_t size = sizeof(ChrgConfig);
	ChrgConfig.Crc = 0;
	uint16_t crc = GetCRC((uint8_t *)&ChrgConfig, size-2);
	ChrgConfig.Crc = crc;
	/*--------------------------------------------------------------------------------------*/
	ExtfErase(Sec4Kb,COFIG_ADRS); HAL_Delay(50);

	ExtfByteWrite((uint8_t *)&ChrgConfig,COFIG_ADRS,sizeof(ChrgConfig));
	/*--------------------------------------------------------------------------------------*/
	HAL_Delay(10);
	ExtfRead((uint8_t *)&tempconfig,COFIG_ADRS,sizeof(tempconfig));
	HAL_Delay(10);
	uint16_t tempcrc = tempconfig.Crc;
	//tempconfig.Crc = 0;
	/*--------------------------------------------------------------------------------------*/
	uint16_t Tcrc = GetCRC((uint8_t *)&tempconfig, size-2);
	/*--------------------------------------------------------------------------------------*/
	if(tempcrc == Tcrc)
	{   printf("<--- Configuration CRC OK --->\r\n");  }
	else
	{

		for(uint8_t i=0;i<=5;i++)                 // 10
		{

			/*--------------------------------------------------------------------------------------*/
			ExtfErase(Sec4Kb,COFIG_ADRS); HAL_Delay(100);
			ExtfByteWrite((uint8_t *)&ChrgConfig,COFIG_ADRS,sizeof(ChrgConfig));  HAL_Delay(10);
			/*--------------------------------------------------------------------------------------*/

			ExtfRead((uint8_t *)&tempconfig,COFIG_ADRS,sizeof(tempconfig));  HAL_Delay(10);
			uint16_t tempcrc = tempconfig.Crc;
			tempconfig.Crc = 0;
			/*--------------------------------------------------------------------------------------*/
			crc = GetCRC((uint8_t *)&tempconfig, size-2);
			/*--------------------------------------------------------------------------------------*/
			if(tempcrc == crc)  {   printf("<--- Configuration CRC OK --->\r\n");  break; }
			else
			{
				printf("<********* Configuration CRC not matched *********>\r\n");
				ChrgNState.VendorErrorCode = FlashWriteError;
				ChrgNState.LastStatus = Faulted;
			}
		}
	}
	/*--------------------------------------------------------------------------------------*/
}

/* -------------------------------------------------------------------------------------------------------------------------*/
void ReadCacheList(void)
{
	//ExtfErase(Sec4Kb,Cache_List_Adrs); HAL_Delay(50);

	ExtfRead((uint8_t *)&CacheList,Cache_List_Adrs,sizeof(CacheList));
	HAL_Delay(10);
	for(uint8_t i=0;i<CACHE_LIST_COUNT;i++) {
		if (CacheList[i].status == Accepted)
		{
			printf("<---- Cache List Index[%u]Status[%u] = %s ---->\n",CacheList[i].index,CacheList[i].status,CacheList[i].idTag);
		}
	}
	//if ((CacheList[0].status > 10) || (CacheList[0].status < 0))  { ClearCache();  UpdateCacheList(); }
}

/*<------------------------------------------------------------------------------------------------------------------------------>*/
void ReadAuthList(void)
{
	ExtfRead((uint8_t *)&LocalAuthList,LOCAL_Auth_Adrs,sizeof(LocalAuthList));
	HAL_Delay(10);
//	printf("<---- Auth List Version = %lu ---->\n",ChrgConfig.LocalAuthListVersion);
//	for(uint8_t i=0;i<LOCAL_LIST_COUNT;i++) {
//		if (LocalAuthList[i].status == Accepted)
//		{
//			printf("<---- Auth List Index[%u]Status[%u] = %s ---->\n",LocalAuthList[i].index,LocalAuthList[i].status,LocalAuthList[i].idTag);
//		}
//	}
}

/*<----------------------------------------------------------------------------------------------------------------------------------->*/
void ReadProfile(void)
{
	uint16_t size = sizeof(TxDefaultProfileCon1);  //TypedefProfileInfoSize
	uint32_t startAddress = PROFILE_ADRS;

	   //ExtfErase(Sec4Kb,PROFILE_ADRS); HAL_Delay(50);
	ExtfRead((uint8_t *)&CP_MaxProfile, startAddress, size);            // Read Charge Point Max Profile From Flash
	startAddress = startAddress + size;
//	ExtfRead((uint8_t *)&TxDefaultProfileCon0, startAddress, size);     // Read Ch0 Tx Default Profile From Flash
//	startAddress = startAddress + size;
	ExtfRead((uint8_t *)&TxDefaultProfileCon1, startAddress, size);     // Read Ch1 Tx Default Profile From Flash
	startAddress = startAddress + size;
//	ExtfRead((uint8_t *)&TxDefaultProfileCon2, startAddress, size);     // Read Ch2 Tx Default Profile From Flash
//	startAddress = startAddress + size;

	HAL_Delay(10);
}

/*---------------------------------------------------------------------------------------------------------*/
void ReadMeterData(void)  // todo Need to store in flash
{
	EvStatus.current_calib_constant = 320787494;  // -> ((0.01341105*2500)/Rburden-1)*134217728
	EvStatus.voltage_calib_constant = 1811582986; // -> (((CAL_VRMS_CC * (R19+R20+R21+R22+R23))/1000)-1)*134217728

}

/*---------------------------------------------------------------------------------------------------------*/
void ExFlashErase(uint8_t inst, uint32_t SecAdr)
{
	for(uint8_t i = 0;i<=5;i++)
	{
		if (ExtfErase(inst,SecAdr))
		{  HAL_Delay(50);   printf("<--- Erase Successful --->\r\n"); break;  }
		else  { printf("<**** Flash Clear Error ****>\r\n");  }
	}
}


/*--------------------------------------------------------------------------------------------------------------------------------*/
void ClearFlash(void)
{
	ExFlashErase(Sec4Kb,COFIG_ADRS);         printf("\n<---- Configuration Cleared ---->\r\n");
	ExFlashErase(Sec4Kb,PROFILE_ADRS);       printf("\n<---- Profile Cleared ---->\r\n");
	ExFlashErase(Sec4Kb,LOCAL_Auth_Adrs);    printf("\n<---- Local Authentication Cleared ---->\r\n");
	ExFlashErase(Sec4Kb,Cache_List_Adrs);    printf("\n<---- Cache List Cleared ---->\r\n");
}


/*****************************************************************************************************************/

void UpdateProfile(void)
{
	uint16_t size = sizeof(TxDefaultProfileCon1);
	uint32_t startAddress = PROFILE_ADRS;

	printf("<--- Updating Profile..............\r\n");
	ExtfErase(Sec4Kb,PROFILE_ADRS); HAL_Delay(50);

	ExtfByteWrite((uint8_t *)&CP_MaxProfile, startAddress, size);              // Update Charge Point Max Profile in Flash
	startAddress = startAddress + size;
	ExtfByteWrite((uint8_t *)&TxDefaultProfileCon0, startAddress, size);       // Update Ch0 Tx Default Profile in Flash
	startAddress = startAddress + size;
	ExtfByteWrite((uint8_t *)&TxDefaultProfileCon1, startAddress, size);       // Update Ch1 Tx Default Profile in Flash
	printf("<--- Profile Updated ---->\r\n");

	HAL_Delay(10);
}


/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/

#define FLASH_PAGE_SIZE   256U
#define FLASH_TOTAL_SIZE  (2U * 1024U * 1024U)  // 2MB


uint8_t ExtfWritefw(const uint8_t *buf, uint32_t addr, uint32_t len)
{
    if (addr + len > FLASH_TOTAL_SIZE) return 0;

    while (len) {
        // how many bytes remain in the current 256-byte page?
        uint32_t page_off   = addr & (FLASH_PAGE_SIZE - 1U);
        uint32_t page_room  = FLASH_PAGE_SIZE - page_off;

        // we can program at most 256 bytes per 0x02 command AND not cross page
        uint32_t chunk = (len < page_room) ? len : page_room;
        if (chunk > FLASH_PAGE_SIZE) chunk = FLASH_PAGE_SIZE;

        // WREN
        if (!ExtfEnWrite()) return 0;

        // 0x02 Page Program + 24-bit address
        CsLow();
        FlashSpiCom(0x02000000 | addr, w32bit);   // opcode+addr
        for (uint32_t i = 0; i < chunk; i++) {
            FlashSpiCom(buf[i], w8bit);
        }
        CsHi();

        // wait WIP=0
        if (!ExtfBusy()) return 0;

        addr += chunk;
        buf  += chunk;
        len  -= chunk;
    }
    return 1;
}
/*--------------------------------------------------------------------------------------------------------------------------------*/
void ClearFlashCacheList(void)
{
	ExFlashErase(Sec4Kb,Cache_List_Adrs);
	printf("\n<---- Cache List Cleared ---->\r\n");
}
/*--------------------------------------------------------------------------------------------------------------------------------*/
void ClearFlashAuthList(void)
{
	ExFlashErase(Sec4Kb,LOCAL_Auth_Adrs);
	printf("\n<---- Local Authentication Cleared ---->\r\n");
}
/*--------------------------------------------------------------------------------------------------------------------------------*/
void SaveAuthList(void)
{
	ExtfErase(Sec4Kb,LOCAL_Auth_Adrs); HAL_Delay(50);
	ExtfByteWrite((uint8_t *)&LocalAuthList,LOCAL_Auth_Adrs,sizeof(LocalAuthList));
	HAL_Delay(10);

	for(uint8_t i=0;i<130;i++)
	{
		if ((LocalAuthList[i].idTag[0] != 0) && (LocalAuthList[i].idTag[0] != 255))
		{
			printf("<---- Updated IdTag =%s ---->\n",LocalAuthList[i].idTag);
		}
		else  { }
	}
}

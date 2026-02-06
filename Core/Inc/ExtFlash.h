/*
 * ExtFlash.h
 *
 *  Created on: Nov 25, 2024
 *      Author: Administrator
 */

#ifndef INCLUDES_EXTFLASH_H_
#define INCLUDES_EXTFLASH_H_

#include"stdio.h"
#include"main.h"



#define FCS_Pin GPIO_PIN_4
#define FCS_GPIO_Port GPIOE


extern uint32_t Idtag_list[10];



/*---------------------------------------------------------------------------------------------------------*/
#define UsCfgStart  			((uint32_t)0x81A0000)
#define UsCfgSize	  			((uint32_t)0x20000)
#define IAPStart    			((uint32_t)0x81C0000)
#define IAPSize	    			((uint32_t)0x40000)
/*---------------------------------------------------------------------------------------------------------*/
/*0 - 0X1FFFFF   NOT FOR USE, uSED FOR FIRMWARE FILE */
#define 	COFIG_ADRS			0x3F0000 // Configuration Flash Address //
#define 	PROFILE_ADRS		0x3F2000 //  Flash Address
#define 	powerUsedCntAddr1	0x3F6000 //  Flash Address
#define     powerUsedCntAddr2   0x3F6020

#define 	LOCAL_Auth_Adrs		0x210000 //  Flash Address
#define 	Cache_List_Adrs		0x220000 //  Flash Address
#define 	TransactionID_Adrs	0x230000 //  Flash Address
#define     firmkeyAddr         0x240000

/*---------------------------------------------------------------------------------------------------------*/
#define 	FlashId				0x1f8701 // Flash Manufacturer ID check device data sheet
#define 	WinbondFlash		0xef4017 // Flash Manufacturer ID check device data sheet
#define 	WinbondFlash2		15679510 // Flash Manufacturer ID check device data shee3
#define     WinbondFlash3       2049793

/*---------------------------------------------------------------------------------------------------------*/
#define TDPCountGun0       10     // Tx Default Profile size Gun 1
#define TDPCountGun1       10     // Tx Default Profile size Gun 1
#define TDPCountGun2       10     // Tx Default Profile size Gun 2
#define CPMPCount          10     // Charge Point Max Profile size

#define SSPCount           9      // Start Period limit

#define MAX_WELCOME_MSG_LEN 64
#define MAX_OFFER_MSG_LEN   64

enum
{
  w8bit = 8,  w16bit = 16 ,  w24bit = 24, w32bit = 32
};
/*---------------------------------------------------------------------------------------------------------*/
enum
{
  Sec4Kb = 0x20,  Sec32Kb = 0x52 ,  Sec64Kb = 0xD8
};

enum
{
	ChargePointMaxProfile = 1, TxDefaultProfile, TxProfile,

	Absolute = 1,Recurring, Relative,

	Daily = 1, Weekly, Null,

	Amp = 1, Watt

};


enum{
	AuthMode = 0,
	FreevendMode,
	SoftFreevendMode
};



/*--------------------------------------------------- Data Structure ------------------------------------------------------*/

//typedef struct
//{
//	uint32_t ConfigVer;
//	uint8_t AllowOfflineTxForUnknownId;         // Boolean
//	uint8_t AuthorizationCacheEnabled; 	   		// Boolean
//	uint8_t AuthorizeRemoteTxRequests; 	   		// Boolean
//	uint8_t LocalAuthorizeOffline;              // Boolean
//	uint8_t LocalPreAuthorize;                  // Boolean
//	uint8_t StopTransactionOnEVSideDisconnect;  // Boolean
//	uint8_t StopTransactionOnInvalidId;         // Boolean
//	uint8_t Config;                             // UnlockConnectorOnEVSideDisconnect;  // Boolean
//	uint8_t LocalAuthListEnabled;               // Boolean
//	uint8_t ReserveConnectorZeroSupported;      // Boolean    /*** Reservation profile***/
////	uint8_t ConnectorSwitch3to1PhaseSupported;  // Boolean    /*** Smart Charging profile***/ //ConnectorSwitch3to1PhaseSupported is used for load-balancing on-off flag
//	uint8_t LoadBalancing;
//	uint8_t MaxEnergyOnInvalidId;
//	uint8_t ResetRetries;
//	uint8_t SupportedFeatureProfilesMaxLength;
//	uint8_t TransactionMessageAttempts;
//	uint8_t LocalAuthListMaxLength;
//	uint8_t SendLocalListMaxLength;
//	uint8_t MaxChargingProfilesInstalled;
//	uint8_t Conn0Availability;
//	uint8_t Conn1Availability;
//	uint8_t Dummy_1;
//	uint8_t FreeVendMode;
//	uint8_t ZP;                                   /* 0 -> */
//	uint8_t Dummy_2;
//
//	uint16_t TransactionMessageRetryInterval;
////	uint16_t BlinkRepeat;                           // Used for GSM reboot timeout
//	uint16_t GsmResetTimeOut;                       // Used for GSM reboot timeout
//	uint16_t ClockAlignedDataInterval;
//	uint16_t ConnectionTimeOut;
//	uint16_t GetConfigurationMaxKeys;
////	uint16_t LightIntensity;
//	uint16_t MinMaxCSQ;                             // Used for Min and Max CSQ
//	uint16_t HeartbeatInterval;
//	uint16_t Meter1Interval;
//	uint16_t Dummy_3;
//	uint16_t ChargeProfileMaxStackLevel;
//
//	uint32_t ChargingScheduleMaxPeriods;
//
//	char Model[20];				char ChargePointID[24];			char SerialNumber[24];
//	char PrimeWsUrl[128];		char SecWsUrl[64];				char OperatorAPN[40];
//	char WifiSSID[32]; 			char WifiPass[32];				char SimNumber[16];
//
//
//
//	char StopTxnSampledData[128];                        // max string 62
//	char StopTxnAlignedData[128];                        // max string 62
//	char MeterValuesSampledData[128];                    // max string 80
//	char MeterValuesAlignedData[128];                    // max string 80
//	char SupportedFeatureProfiles[128];                  // max string 88
//
//	char ChargingScheduleAllowedChargingRateUnit[32];    // max string 13
//	char ConnectorPhaseRotation[32];                     // max string 13
//	char FirmVersion[32];                                // max string 13
//
//	uint32_t Transaction_1,Dummy_4;
//	uint8_t Conn1_State,Dummy_5;
//	float  LocalAuthListVersion;
//	uint16_t Crc;
//
//}ChargeConfig;

typedef struct
{
	uint32_t ConfigVer;
	uint8_t AllowOfflineTxForUnknownId;         // Boolean
	uint8_t AuthorizationCacheEnabled; 	   		// Boolean
	uint8_t AuthorizeRemoteTxRequests; 	   		// Boolean
	uint8_t LocalAuthorizeOffline;              // Boolean
	uint8_t LocalPreAuthorize;                  // Boolean
	uint8_t StopTransactionOnEVSideDisconnect;  // Boolean
	uint8_t StopTransactionOnInvalidId;         // Boolean
	uint8_t Config;                             // UnlockConnectorOnEVSideDisconnect;  // Boolean
	uint8_t LocalAuthListEnabled;               // Boolean
	uint8_t ReserveConnectorZeroSupported;      // Boolean    /*** Reservation profile***/
//	uint8_t ConnectorSwitch3to1PhaseSupported;  // Boolean    /*** Smart Charging profile***/ //ConnectorSwitch3to1PhaseSupported is used for load-balancing on-off flag
	uint8_t LoadBalancing;
	uint8_t MaxEnergyOnInvalidId;
	uint8_t ResetRetries;
	uint8_t SupportedFeatureProfilesMaxLength;
	uint8_t TransactionMessageAttempts;
	uint8_t LocalAuthListMaxLength;
	uint8_t SendLocalListMaxLength;
	uint8_t MaxChargingProfilesInstalled;
	uint8_t Conn0Availability;
	uint8_t Conn1Availability;
	uint8_t Dummy_2;   // Conn2Availability
	uint8_t FreeVendMode;
	uint8_t ZP;                                   /* 0 -> */
	uint8_t Dummy_3;
	uint16_t PluginTimeout;
	uint16_t WireChkPeriod;

	uint8_t TimeZone;

	uint16_t TransactionMessageRetryInterval;
//	uint16_t BlinkRepeat;                           // Used for GSM reboot timeout
	uint16_t GsmResetTimeOut;                       // Used for GSM reboot timeout
	uint16_t ClockAlignedDataInterval;
	uint16_t ConnectionTimeOut;
	uint16_t GetConfigurationMaxKeys;
//	uint16_t LightIntensity;
	uint16_t MinMaxCSQ;                             // Used for Min and Max CSQ
	uint16_t HeartbeatInterval;
	uint16_t MeterValueSampleInterval;
	uint16_t Dummy_1;   // Meter2Interval
	uint16_t ChargeProfileMaxStackLevel;
	uint32_t ChargingScheduleMaxPeriods;


	char Model[20];				char ChargePointID[24];			char SerialNumber[24];
	char PrimeWsUrl[128];		char SecWsUrl[128];				char OperatorAPN[16];
	char WifiSSID[32]; 			char WifiPass[64];				char SimNumber[16];
	char BasicAuthUser[64];     char BasicAuthPass[64];         char AP_pass[64];
    char HelplineNo[24];        char WelcomeMsg[MAX_WELCOME_MSG_LEN];
    char OfferMsg[MAX_OFFER_MSG_LEN]; char     Type[8];


	uint32_t StopTxnSampledDataFlag;
	uint32_t StopTxnAlignedDataFlag;
	uint32_t MeterValuesSampledDataFlag;
	uint32_t MeterValuesAlignedDataFlag;

	char Dummy_4[112];
	char Dummy_5[128];
	char Dummy_6[128];
	char Dummy_7[128];
	char SupportedFeatureProfiles[128];                  // max string 88

	char ChargingScheduleAllowedChargingRateUnit[32];    // max string 13
	char ConnectorPhaseRotation[32];                     // max string 13
	char FirmVersion[32];                                // max string 13

	uint32_t Transaction_1;
	uint8_t Conn1_State;
	uint32_t  LocalAuthListVersion;
	uint16_t Crc;


    float ChargingCost;
	float ParkingCost;
	float SessionCost;
	float VPM;
	float MOF;

	_Bool ParkingPaid;

	uint32_t FirmwareKey;
    uint32_t PREP;

    uint16_t GPM;


}ChargeConfig;

extern ChargeConfig ChrgConfig;


typedef struct
{
	uint8_t AccessType;
	uint8_t FirmUpdateFlag;
	uint8_t Retries;
	uint16_t RetryInterval;
	char Location[1700];
	char ChargePointID[24];
    uint32_t StartTime;
    uint8_t FirmStatus;
    uint8_t DownloadProgress;

}FirmInfo;
extern FirmInfo FirmwareInfo;

typedef struct
{
	uint8_t ConnectorId;
	uint8_t StackLevel;
	uint8_t ChargingProfilePurpose;
	uint8_t chargingProfileKind;
	uint8_t RecurrencyKind;
    uint8_t chargingRateUnit;
	uint8_t MaxStartPeriodNum;

	uint32_t StartPeriod[SSPCount];  //
	uint32_t duration;               // todo
	uint16_t chargingProfileId;      // todo

	float minChargingRate;
	float limit[SSPCount];         // 9 Byte

	uint32_t TransID;             // Use for TxProfile only

	uint32_t validFrom;
	uint32_t validTo;

	uint32_t StartSchedule;       //Start schedule date   // 4 byte
	uint32_t Dummy_1;             //Stop schedule date    // 4 byte

}TypedefProfileInfo;
extern TypedefProfileInfo CP_MaxProfile[CPMPCount], TxDefaultProfileCon1[TDPCountGun1];
typedef struct
{
 uint8_t status;
 uint8_t connectorID;
 uint8_t chargingRateUnit;
 uint8_t limit;
 uint8_t minChargingRate;

 uint16_t startPeriod;
 uint16_t chargingSchedule;
 uint16_t duration;

 RTC_DateTypeDef Date;       //Start schedule date   // 4 byte
 RTC_TimeTypeDef Time;       //Start schedule time   // 20 byte


}TypedefGetCompositeStruct;

/*---------------------------------------------------------------------------------------------------------*/

// Download context
typedef struct {
    char lineBuf[1024];       // Buffer for HEX lines
    uint32_t lineIdx;         // Current index in lineBuf
    uint32_t totalBytes;      // Total bytes received
    uint32_t parsedLines;     // Total lines parsed
    uint32_t expectedSize;    // Expected file size (from Dummy15 or external)
    uint32_t lastChunkId;     // Last processed chunk ID
    uint8_t lastPercentage;   // Last reported progress percentage
    _Bool parseError;          // Error flag
    _Bool downloadStarted;     // Initialization flag
} HexDownloadContext;

extern HexDownloadContext wifiHexCtx;

/*---------------------------------------------------------------------------------------------------------*/

extern TypedefProfileInfo ProfileInfo;
extern TypedefProfileInfo CP_MaxProfile[CPMPCount];
extern TypedefProfileInfo TxDefaultProfileCon0[CPMPCount], TxDefaultProfileCon1[TDPCountGun1],TxDefaultProfileCon2[TDPCountGun2];
extern TypedefProfileInfo TxProfileConn1, TxProfileConn2;
extern TypedefProfileInfo DefTxDefaultProfileCon0, DefTxDefaultProfileCon1, DefTxDefaultProfileCon2;

extern TypedefGetCompositeStruct GetCompositeGun0, GetCompositeGun1, GetCompositeGun2;


/*<------------------------   Function & Prototypes ------------------------->*/
void ReadChargerConfiguration(void);
void ReadMeterData(void);
void SettodefaultConfig(void);
void SaveConfiguration(void);
void UpdateCacheList(void);
void ReadFlashData(void);
uint16_t GetCRC(uint8_t * MsgStr, uint16_t mlen);
void ReadCacheList(void);
void ReadAuthList(void);
void ReadProfile(void);
void ReadOnGoingTransaction(void);
void ClearFlash(void);
uint8_t ExtfErase(uint8_t inst, uint32_t SecAdr);
void ClearFlashProfileList(void);
void ExFlashErase(uint8_t inst, uint32_t SecAdr);
uint8_t ParseZemFile(char * hstr);
void ExtfWrite(uint8_t *udbuff, uint32_t WrtAddress, uint16_t size);
void ExtfRead(uint8_t *udbuff, uint32_t ReadAddress, uint16_t size);
void UpdateProfile(void);
void InitSaveHexFile(void);
uint8_t ExtfWritefw(const uint8_t *buf, uint32_t addr, uint32_t len);
void ClearFlashCacheList(void);
void SaveAuthList(void);
void ClearFlashAuthList(void);

#endif /* INCLUDES_EXTFLASH_H_ */

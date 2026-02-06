/*
 * ChargState.h
 *
 *  Created on: Dec 5, 2024
 *      Author: Administrator
 */

#ifndef INC_CHARGSTATE_H_
#define INC_CHARGSTATE_H_

/*<----------------------------------Macros------------------------------------------>*/
/*---------------------------------------------------------------------------------------------------------*/
#define RFIDTIMERLIMIT      20
/*---------------------------------------------------------------------------------------------------------*/
#define DATAREADY			(1 << 0)
#define STARTCHARGE			(1 << 1)
#define STOPCHARGE			(1 << 2)
#define STOPSTATUSUPDATE	(1 << 3)
#define STARTSTATUSUPDATE	(1 << 4)
#define SOFTRESET       	(1 << 5)
#define HARDRESET       	(1 << 6)
#define ResetOnIdle_       	(1 << 7)
#define ResetImmediate_     (1 << 8)
#define REMOTESTART         (1 << 9)
#define REMOTESTOP          (1 << 10)

/*---------------------------------------------------------------------------------------------------------*/
#define RFID1ReaderFailure_			(1 << 0)   // Vendor Error Code
#define RFID2ReaderFailure_			(1 << 1)
#define RS485CommError_			    (1 << 2)
#define ConfigFlashReadError_	    (1 << 3)
#define FlashReaderFailure_		    (1 << 4)
#define GSMWeakSignal_              (1 << 5)
#define ESPCommuFailure_	        (1 << 6)
#define ProfileFlashReadError_      (1 << 7)
#define CacheReadError_             (1 << 8)
#define SDcardNotFound_             (1 << 9)
#define GSMModuleError_             (1 << 10)
/*---------------------------------------------------------------------------------------------------------*/
#define TrigConn1Status			(1 << 0)   // Trigger Messages Flag
#define TrigConn2Status			(1 << 1)
#define TrigHeartBeat			(1 << 2)
#define TrigM1_Value	        (1 << 3)
#define TrigM2_Value		    (1 << 4)
#define Trig_FirmStatus         (1 << 5)
#define Trig_DiagonStatus	    (1 << 6)


/*<-------------------------------------------------------------------------------------------------------->*/
/*<-------------------------------------------------------------------------------------------------------->*/
extern uint8_t PlugIn_Ch1_TimeOutFlag;
extern uint8_t PilotState;
extern uint8_t TriggerMsg;

/*<------------------------------------------------------------------->*/
//# Define the threshold values for different PilotState ranges

#define AVAILABLE_MIN         3690  // 10.5v /*Pilot State Available Minimum And Maximum Lim*/
#define AVAILABLE_MAX         3950  // 12 v
#define PREPARING_MIN         3275  // 8 v /*Pilot State Preparing Minimum And Maximum Lim*/
#define PREPARING_MAX         3587  // 10 v
#define CHARGING_MIN          2780  // 5 v /*Pilot State Charging Minimum And Maximum Lim*/
#define CHARGING_MAX          3080  // 7v
#define PilotErrorStateMin    2300  // 2v
#define PilotErrorStateMax    2600  // 4v
/*<--------------------Enumeration---------------------->*/


enum
{
	NoStateChange = 255,
	BoardStateChange = 0, Conn1StateChange , Conn1StateChange_A2_A3, Conn1StateChange_A3_A2, Conn2StateChange, FirmwareStatusUpdate,DiagnosStatusUpdate, Conn2StateChange_A2_A3, Conn2StateChange_A3_A2,

	Available = 1, Preparing, Charging, SuspendedEV, SuspendedEVSE, Finishing, Reserved, Unavailable, Faulted, Occupied,AuthPreparing,EvCommErr,     // Charger State

	NoError = 0, ConnectorLockFailure, EVCommunicationError, GroundFailure, HighTemperature, InternalError,                  // OCPP Error
	LocalListConflict, OtherError, OverCurrentFailure, OverVoltage, PowerMeterFailure,
	PowerSwitchFailure,ReaderFailure, ResetFailure, UnderVoltage,WeakSignal,CABLE_TAMPER_ALERT,DOOR_OPEN_ALERT,

	EmergencyStop = 0, EVDisconnected, HardReset, Local, Other, PowerLoss, Reboot, Remote, SoftReset, UnlockCommand, DeAuthorized,  // Transaction Stop Reason

	StartTran = 0, StartTransactionStatus, StopTrans, StopTransactionStatus,

	Downloading = 1, DownloadFailed, Downloaded, Idle = 255, Installing = 5, InstallationFailed, Installed,    // Firmware Status

	D_Idle = 1, D_Uploaded, D_UploadFailed, D_Uploading,    // Diagnostic status

	noError = 0, groundFailure = 2200, powerSwitchFailure, resetFailuer, powerMeterFailure, underVoltage, overVoltage, overCurrentFailure,  // Vendor Error Code
	RFID1ReaderFailure, RS485CommError, flashReaderFailure, ESPCommuFailure, meterTemperatureHigh, NTCtemperuteHigh, boardTemperaturehigh,
	GSMWeakSignalStrength, primaryServerURlNotFound, secondaryServerURlNotFound, profileFlashReadError,	configurationFlashReadError,
	localListReadError, cacheReadError, RTCError, localListConflict, EVCommuError, primaryServerMessagesFormatViolation,
	secondaryServerMessagesFormatViolation,	chargePointIDError, SDcardNotFound, SDcardWriteError, SDcardReadError,
	RelayError, PilotError, CableError, InvalidServerResponse, FlashWriteError, RFID2ReaderFailure, GSMModuleError,WaitingForChargingOn,WireTampError,OpenDoorError,

	ResetOnIdle = 1,ResetImmediate,

	RfidStateidle,cardsense,cardauthfailed,cardauthpass,cardinvelid,cardblocked,cardexpire,

	NoPageSet = 0, HardwareinfoPage, NetworkinfoPage, MeterinfoPage, AdcValuesinfo



};


enum{
	GroundFault_Deduct = 1,
	LowVoltageFault,
	HighVoltageFault,
	OvercurrentFault,
	HighTempFault,
	CCIDFault,
	RelayFault,
	CurrentOverAllocation,
	WireThefted,
	WireNotThefted,
	humidity_err,
	EVCommunicationErr
};

/*---------------------------------------------------------------------------------------------------------*/

typedef struct
{
	uint8_t 	LastStatus;
	uint8_t     FirmwareLastState;
	uint8_t     DiagnosLastState;
	uint8_t     DiagnosState;
	uint8_t     NotifyEventLastState;
	uint8_t     NotifyEventState;
	uint8_t     chargerstate;           // 1B State of charger
	uint8_t     FirmwareState;          // 1B Firmware status update State
    uint8_t     connectorid;            // 1B Connector ID
    uint8_t     falutcode;              // 1B Fault code
    uint8_t     pilot_pwm;              // 1B Pilot PWM value
    uint8_t     RfIdDataProcessFlag;
    uint8_t     ConnHFMState;
    uint8_t     RfidState;
    uint8_t     rfiddisplaytime;
    uint8_t     rfiddisplayauthtime;


    uint16_t    VendorErrorCode;        // 2B Vendor Error Code
    uint16_t     TftPST;
    uint16_t     Pilotstatewait;



    float       ACvoltage;              // 4B AC voltage in Voltage
    float       ACcurrent;              // 4B AC Current value in amps
    float       metertemperature;       // 4B AD chip Temperature
    float       ntctemperature;         // 4B Chip Temperature
    float       boardtemperature;       // 4B Board temperature measured with onboard NTC
    float       meterdata;              // 4B Instantaneous wh/kWh value
//    float       StartFee;
/*
    float       EngFee;
    float       ParkFee;
*/



    uint32_t    charging_session_id;    // 4B Charging session ID
    uint32_t    StateFlags;    			// 4B C

    char    	RfidTag[24];    		// 24B C
    char        Supportcontact[20];
    char        SupportMailId[120];


    uint8_t InfopageSet;
    /*uint8_t SuspendEvTimeOut;*/

    _Bool CardSensed;
    _Bool StopHmiProcess;

}ChrgState;

typedef struct
{
	volatile uint8_t     T_RFID1PacketCounter;
	volatile uint8_t     T_RFID2PacketCounter;
	volatile uint8_t     T_GSMInternetTimer;
	volatile uint8_t     T_RdId1Timer;
	volatile uint8_t     T_RdId2Timer;
	volatile uint8_t     T_RS485_Timer;

	volatile uint16_t    T_FirmwareTimer;
	volatile uint16_t    T_FirmwareTimeout;
	volatile uint16_t    T_PlugIn_Ch1_TimeOut;
	volatile uint16_t    T_PlugIn_Ch2_TimeOut;
	volatile uint16_t    T_GSMRebootTimer;
	volatile uint16_t    T_GSMPacketDelayCounter;
	volatile uint16_t    T_DiagnosRetryInterval;

	volatile uint32_t    T_CH1TxProfileStartPeriodTimer;
	volatile uint32_t    T_CH2TxProfileStartPeriodTimer;



}TypedefTimer;

extern ChrgState ChrgNState, ChrgNStateSecSer;
extern ChrgState Chrg1State, Chrg1StateSecSer;
extern ChrgState Chrg2State, Chrg2StateSecSer;

extern TypedefTimer Timers;


/*<------------------------- Charger & it's State ------------------->*/
typedef struct
{
	uint8_t  	ChrgerId;
	uint8_t  	MsgId;
	uint16_t 	Command;
	uint32_t  	uData;
	float		fdata;
	uint8_t     DataBuffer[128]; // uint8_t     DataBuff[128];   DataBuff[0] = current
	uint32_t  	u32_d1;
} CReqest;
extern CReqest Ch1Req;


/*<------ Enum --------->*/
enum{
	BcdState_0 = 0U,
	BcdState_1,
	BcdState_2,
	BcdState_3,
    BcdState_4,
	BcdState_5,
	BcdState_6,
	BcdState_7,

	CurrentLim_10 = 16U,
	CurrentLim_20 = 24,
	CurrentLim_30 = 32,
	CurrentLim_40 = 40,
	CurrentLim_50 = 48,
	CurrentLim_60 = 56,
	CurrentLim_70 = 64,
	CurrentLim_80 = 80

};
extern uint8_t BcdState;





/*<---------------------- Function & It's Prototypes -------------------------------->*/
void StatusResponseSecServer(uint8_t num);
void CheckStatusResponse(uint8_t num);
void InitilizeChargerState(void);
uint8_t FreeVendModeHandler(void);
uint8_t StatusCheck(void);
char * GetStatusStr(uint8_t StsCode, uint8_t OcppPrt);
char * GetErrorCodeStr(uint8_t ErrorCode);
char * GetVendorErrorCodeStr(uint16_t ErrorCode);
char * GetReasonStr(uint8_t Reason);
char * GetFirmStatusStr(uint8_t Status);
char * GetStr(uint8_t ResType);
void InitializePilotState(void);
void Pilot_Status_Check(void);
void SetDutyPilot(uint16_t duty);
void SetPilotPWM(void);
void InitilizeBcdSwitchState(void);
uint8_t MainChargerHandler(void);
uint8_t State_Machine_Plug_1(void);
uint8_t HardSoftResetFlagCheckFunction(void);
char * GetConextStr(uint8_t ContextType);
void SystemReset(void);

#endif /* INC_CHARGSTATE_H_ */

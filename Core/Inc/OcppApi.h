/*
 * OcppApi.h
 *
 *  Created on: Dec 2, 2024
 *      Author: Administrator
 */

#ifndef INC_OCPPAPI_H_
#define INC_OCPPAPI_H_

#include"main.h"
#include"WebSocket.h"
#include"ChargState.h"

/*<-------------------------Macros------------------------->*/
/*------------------------- OCPP Flags ------------------------------------------------------------------------*/
#define StartTransFlag 		(1<<0)
#define StopTransFlag 		(1<<1)
#define MeterUpdateFlag 	(1<<2)
#define HeartBeatFlag   	(1<<3)
#define StatusUpdateFlag 	(1<<4)
#define ConfigUpdateFlag 	(1<<5)
#define FirmwareUpdateFlag 	(1<<6)
#define ConEnableFlag 	    (1<<7)
#define ConDisableFlag  	(1<<8)
#define SoftResetFlag       (1<<9)
#define HardResetFlag       (1<<10)
#define SmartChargingFlag   (1<<12)
#define ClockAlignedM1Flag  (1<<13)
#define ClockAlignedM2Flag  (1<<14)
#define NotifyEventCH_1Flag  (1<<15)
#define NotifyEventCH_2Flag  (1<<16)


#define MaxClkAlignedIntervalLim  300
#define MinClkAlignedIntervalLim  30
#define MaxHeartbeatinterval      86400
#define MinHeartbeatinterval      30
#define MaxMeterValueInterval     300
#define MinMeterValueIntervalLim  15

/*---------------------------------------------------------------------------------------------------------*/
#define PlugInTimeAddUp   60

/*---------------------------------------------------------------------------------------------------------*/
extern uint8_t ScheduledChangeAvailabilityFlag_0;
extern uint8_t ScheduledChangeAvailabilityFlag_1;

/*----------------- Enumeration----------------------*/

typedef struct
{
	uint8_t StopReason;
	uint8_t dummy;
	uint32_t transactionId;
	uint32_t OcppFlags;
	char LocalRfid[24];
	volatile uint16_t MeterTimer;

}OcppSession;
extern OcppSession Conn1OcppSes;
extern OcppSession Conn2OcppSes;


/*------------------------------------- Data Structure ------------------------------------------*/
typedef struct
{
	uint8_t ServerState;
	volatile uint8_t Status;
	volatile uint8_t ResponseTout;
	volatile uint16_t HartbeatTimer;
	volatile uint16_t interval;




	//uint8_t TimeStamp[30];

} OcppServer;

extern OcppServer	PrimServer, SecServer;


typedef struct
{
	uint8_t connectorID;
	uint8_t pluginfee;
	uint8_t powerInterrupted;

	uint16_t duration;
	uint16_t maximumcurrent;
	uint16_t MaxPower;

	float costkWh;
	float costMin;
	float pricekWh;
	float priceMin;
	float totalEnergyDelivered;
	float totalSaleCost;

	uint32_t transactionId;

	char stationID[24];    // need to check max length
	char idTag[24];
	char messageid[24];    // need to check max length
	char vendorId[30];     // need to check max length

}TypedefDataTransafer;


typedef struct
{
	uint8_t urltype;
	uint8_t retries;

	uint16_t retryInterval;
	uint32_t filelength;

	char location[256];
	char startTime[24];
	char stopTime[24];

	char pass[64];
	char user[64];
	char url[64];

	char fileName[64];
	char filedata[1024];

}TypedefGetDiagnostics;

extern TypedefGetDiagnostics GetDiagnostics;

enum
{
	BootNotif, Ocpplinkup,

	Clock = 3, Periodic, Trigger,
	StatusNRsp = 1, Status1Rsp, Status2Rsp, HEARTBEAT , AUTHORIZE1, AUTHORIZE2, START_TRANS1 , START_TRANS2 ,
	STOP_TRANS1, STOP_TRANS2 , METER_VALUE1 , METER_VALUE2 , FirmStatusRsp, DiagnosStatusRsp, ClockAliMeterValue1, ClockAliMeterValue2, NotifiEventRsp_1, NotifiEventRsp_2, /**/ OcpplinkupFailed,
	FTP = 1,HTTPS,

	HfStsIdle = 4, HfStsStartTrans,HfStsStartTransSent,HfSentStsNotif, HfStopTrans,HfStopTransSent,HfTrnsCplt

};



/*<----------------------  Function & Prototypes --------------------------->*/

void OcppServerResponse(WebSock * wsPack);


/*<----------- OCPP & MSG ------------->*/
void SendResponse(WebSock * wsPack,uint8_t res);
void SendBootNotification(WebSock * wsPack);
void SendStatusNotification(ChrgState *chst, WebSock * wsPack);
void StartTransaction(OcppSession *ocs,ChrgState *chst, WebSock * wsPack);
void StopTransaction(OcppSession *ocs, ChrgState *chst, WebSock * wsPack);
void SendFirmStatusNotification(ChrgState *chst, WebSock * wsPack);
uint8_t GetConfigResponse(WebSock * wsPack);
void SendHeartBeat(WebSock * wsPack);
void AuthorizeRequest(ChrgState *chst, WebSock * wsPack);
void SendMetervaluePacket(OcppSession *ocs, ChrgState *chst,WebSock * wsPack, uint8_t contexttype);
void SendTriggerMetervaluePacket(OcppSession *ocs, ChrgState *chst, WebSock * wsPack, uint8_t contexttype);

/*<------------------ Parse Message's -------------------->*/
void ParseRemoteStartTransaction(char *jsonstr, WebSock * wsPack);
void ParseRemoteStopTransaction(char *jsonstr,WebSock * wsPack);
uint8_t ParseGetConfiguration(char *jsonstr, WebSock * wsPack);
uint8_t ParseChangeConfiguration(char *jsonstr, WebSock * wsPack);
uint8_t ParseChangeAvailability(char *jsonstr, WebSock * wsPack);
uint8_t ParseSetChargingProfile(char *jsonstr, WebSock * wsPack);
uint8_t ParseTriggerMessage(char *jsonstr, WebSock * wsPack);
void ParseGetDiagnosticsMessage(char *jsonstr, WebSock * wsPack);

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
void ParseResetMessage(char *jsonstr, WebSock * wsPack);
uint8_t ParseUpdateFirmware(char *jsonstr, WebSock * wsPack);
void SendFirmwareResponse(WebSock * wsPack,uint8_t res);



#endif /* INC_OCPPAPI_H_ */

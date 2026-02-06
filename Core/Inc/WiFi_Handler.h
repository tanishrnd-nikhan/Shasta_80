/*
 * WiFi_Handler.h
 *
 *  Created on: Mar 1, 2024
 *      Author: Dinesh
 */

#ifndef INC_WIFI_HANDLER_H_
#define INC_WIFI_HANDLER_H_


#include "main.h"
#include"ExtFlash.h "
//#include "string.h"
//#include "stdio.h"
//#include <stdint.h>

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
#define WiFiCmdPayLoadLength   2000

#define NET_CONNECTED           (1 << 0)
#define WEB_SERVER_CONNECTED    (1 << 1)
#define HANDSHAKE               (1 << 5)



#define U6BuffSize 	1024 * 2 // Mod bus UART buffer Size
#define WiFiCMD_MAX_TIME    1000 // 1000
/*---------------------------------------------------------------------------------------------------------*/
#define WiFiCmdDelay

/*<------------------------------------------------------------------------------->*/
/*<------------------------------------------------------------------------------->*/

extern _Bool ota_in_progress;

extern UART_HandleTypeDef huart6;


//enum {
//
//	WiFi_Initialization = 5, WiFi_Connected, WiFi_NotConnected, WiFi_WaitingForConnection, WiFi_Disconnected,
//
//}TypedefWiFiState;

enum {

	WiFi_Initialization = 5, WiFi_Connected, WiFi_NotConnected, WiFi_WaitingForConnection, WiFi_Disconnected,

	W_Status = 100, W_Cmd_1, W_Cmd_2, W_Cmd_3

};

enum
{
    WB_STA_ssid = 1, WB_STA_pass, WB_AP_ssid, WB_AP_pass, WB_WEB_PrimSERVERURL, WB_WEB_SecSERVERURL,
	WB_CP_ID, WB_Network_APN, WB_BasicAuthUser, WB_BasicAuthPass, WB_config10,
    WB_config11, WB_config12, WB_config13, WB_config14, WB_config15, WB_config16, WB_config17,
	WB_config18, WB_config19, WB_config20, WB_config21, WB_WEB_Port, WB_Switches_status,
	WB_FirmURL, WB_OtherValue, switchSts
};

typedef struct{

	uint8_t CmdId;
	uint8_t ServerId;

	uint8_t Payload[WiFiCmdPayLoadLength];

	uint16_t P_length;
	uint16_t Crc;

}TypedefWifipacket;

extern TypedefWifipacket WiFiPacket;

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/


uint8_t WiFi_Tx(char *txdata);
uint8_t WiFi_Rx(char *rxdata);
/****************************************************************************************************/
#define MAX_SSID_LEN              32
#define MAX_PASS_LEN              64
#define MAX_SERVER_URL_LEN        128
#define CP_ID_MAX_LEN             24

#define WiFi_PACKET_SIZE          1024    //512


#define MAX_OCPP_SERVER_URL_LEN   256
#define MAX_APN_LEN               16
#define MAX_FIRMWARE_URL_LEN      256
#define MAX_OTHER_VALUE_LEN       64
#define OTA_MAX_RETRIES 10        // Maximum retries per chunk
#define OTA_TIMEOUT_MS 10000     // Timeout for chunk response
#define OTA_CHUNK_SIZE 512


/****************************************************************************************************/
enum {
     GetWiFiSTADetails = 10, SetWiFiSTADetails, GetWifiStatus, CheckdataAvail,
	 ChangWiFiSTACred, WebSocketCredchange, DataFromWebSocket, DataFromSTM32,
	 ESP32_Reset, DataFromWebPage, STM32_Reset, WebServerHandshake, OTA_Update,OTA_Done,Ota_Request,

	OTA_Idle = 100,
	OTA_Downloading,
	OTA_Stored,
	OTA_UartTrans,
	OTA_UartTransCplt,
	OTA_DownloadFailed,
	OTA_Downloaded,
	OTA_Installing,
	OTA_InstallationFailed,
	OTA_Installed,

	FirmwareUpdateThHttps = 1,
	FirmwareUpdateThftp,


};


/****************************************************************************************************/
typedef struct  {

    char ocpp_server[64];        // ocpp_server
    char apn[16];                // apn
    char firmware_url[150];      // firmware_url
    char ssid[MAX_SSID_LEN];     // ssid
    char password[32];           // password
    char OtherValue[MAX_OTHER_VALUE_LEN];        // OtherValue

}TypeDefWebPageDataStruct;


/*---------------------------------------------------------------------------------------------------------*/
typedef struct
{
	_Bool WebBasicAuth  	:1;
	_Bool ETHEnable      	:1;
	_Bool WIFIEnable        :1;
	_Bool GSMEnable         :1;
	_Bool D1Enable       	:1;  // Dummy
	_Bool D2Enable       	:1;  // Dummy
	_Bool D3Enable       	:1;  // Dummy
	_Bool D4Enable       	:1;  // Dummy

} TypeDefFlagReg;

typedef struct __attribute__((packed)) {
    uint8_t packet_id;       // Packet ID
    uint8_t WifiStatus;      // WifiStatus
    uint8_t ServerID;        // Dummy_Byte
    uint8_t DataStatus;      // Dummy_Byte
    uint8_t Error;           // Dummy_Byte
    uint8_t Dummy4;          /*  Dummy_Byte     Wifi Signal Strength*/
    uint8_t Dummy5;          // Dummy_Byte    // total 7 bytes

    uint16_t DataLen;         // Dummy_Byte
    uint16_t Dummy7;          // Dummy_Byte
    uint16_t OTAStatus;       // Dummy_Byte Used For OTA Status
    uint16_t Dummy9;          // Dummy_Byte
    uint16_t Dummy10;         // Dummy_Byte
    uint16_t Dummy11;         // Dummy_Byte
    uint16_t Dummy12;         // Dummy_Byte
    uint16_t Dummy13;         // Dummy_Byte    // total 16 bytes

    uint32_t Dummy14;         // Dummy_Byte
    uint32_t Dummy15;         // Dummy_Byte
    uint32_t Dummy16;         // Dummy_Byte
    uint16_t Dummy17;         // Dummy_Byte    // total 16 bytes
    uint16_t Dummy18;         // Dummy_Byte    // Ota Download Process

    // TOTAL 40 bytes

    uint8_t DataBuff[982];    // data buffer total 512 bytes    // 470

    uint16_t checksum;        // CRC16 checksum
    uint8_t EndOfData;          // Dummy_Byte
}Typedef_WiFi_packet;


//typedef struct  {
//
//    char STA_ssid[MAX_SSID_LEN];                 // WifiStatus
//    char STA_password[MAX_PASS_LEN];             // Dummy_Byte
//    char AP_ssid[MAX_SSID_LEN];                  // WifiStatus
//    char AP_password[MAX_PASS_LEN];              // Dummy_Byte
//    char WEB_PrimSERVERURL[MAX_SERVER_URL_LEN];
//    char WEB_SecSERVERURL[MAX_SERVER_URL_LEN];
//    char CP_ID[CP_ID_MAX_LEN];                   // Dummy_Byte
//    char Network_APN[MAX_APN_LEN];               // Dummy_Byte
//    uint16_t WEB_PORT;
//	  uint8_t IsSSL;
//    uint8_t WifiState;
//
//}TypeDefWiFiCredentials;

typedef struct  {
    char STA_ssid[MAX_SSID_LEN];                   // STA SSID                   // 32
    char STA_password[MAX_PASS_LEN];               // STA password               // 64
    //char AP_ssid[MAX_SSID_LEN];                    // AP SSID
    char AP_password[MAX_PASS_LEN];                // AP password                // 64
    char WEB_PrimSERVERURL[MAX_SERVER_URL_LEN];    // OCPP server URL            // 128
    char WEB_SecSERVERURL[MAX_SERVER_URL_LEN];     // OCPP secondary server URL  // 128
    char CP_ID[CP_ID_MAX_LEN];                     // Charge oint ID             // 24
    char Network_APN[MAX_APN_LEN];                 // APN                        // 16

    uint16_t WEB_PrimPort;                                                       // 2
    uint16_t WEB_SecPort;                                                        // 2

    uint8_t IsSSL;                                                               // 1
    uint8_t WifiState;                                                           // 1

    TypeDefFlagReg Switches_status;
    uint8_t Dummy_1;
    uint8_t Dummy_2;
    uint8_t Dummy_3;                                                          // 4
    /*uint8_t WifiSignalSth;*/

}TypeDefWiFiCred;
/*---------------------------------------------------------------------------------------------------------*/
typedef struct
{
	uint8_t CalibrationKeyDetectionCount;
	uint8_t Meter_CalibrationCount;
	uint8_t Dummy_0;

	uint8_t EEPROMConfVern;   // Version
	uint8_t Dummy_2;   // Default messages interval
	uint8_t P_OCPP_Ver;           // OCPP_Version
	uint8_t S_OCPP_Ver;
	uint8_t Dummy_3;           // OCPP_Version
	uint8_t Dummy_4;
	uint8_t Dummy_5;
	uint8_t CH1CurrentLimit;    //Ch_1 current limit
	uint8_t Dummy_7;
    uint8_t LaststateCurrentSw;
	uint8_t GSMAcknowledgeTimeout;   // GSM Module OCPP messages Acknowledge Timeout
	uint8_t OTAState;

	TypeDefFlagReg FlagReg;           // All Flags


	uint16_t Costing;  // Price
	uint16_t Dummy_11;   //
	uint16_t ResetCount; // Reset Counter
	uint16_t FaultCount; // Fault Counter
	uint16_t RebootCount; // Reboot Counter
	uint16_t FirmwareUpdateCount; // Firmware Update Counter
	uint16_t DefaultInterval;


	uint32_t Dummy_16;  // Total meter value
	uint32_t Dummy_17;  // Firmware CRC
	uint32_t TxnId_ra;


	float Dummy_19;  // Meter 1 Calibration Value
	float Dummy_21;
	float TotalMeterValue;  // Meter 1 Total meter value in kWh

   _Bool OtaFlag;
   _Bool WireFault;
   _Bool DoorFault;

} TypeDefEEPROMConfig;   // Total  48 bytes




/*---------------------------------------------------------------------------------------------------------*/
extern TypeDefEEPROMConfig EEPROMConfiguration, LocalEEPROMConfiguration;
/****************************************************************************************************/
extern Typedef_WiFi_packet WifiPaket;
//extern TypeDefWiFiCredentials WiFiCredentials;
extern TypeDefWebPageDataStruct WebPageDataStr;
extern TypeDefWiFiCred BasicWiFiDetailes;

/****************************************************************************************************/
extern uint16_t WiFiCmdTimer;


/****************************************************************************************************/

void ESP32_Module_Reset(void);
uint8_t WiFiSendToServer(uint8_t Connid,uint8_t *bytbuffr,int16_t bSize);
uint8_t WiFi_Task(uint8_t ConnId);
void HandleWifiCmd(void);
void ResetEsp32(void);
extern void Uart6ISRSetup(void);
//void ProcessStrCMDs(char * StrCmd);
uint8_t CheckUartErrors(UART_HandleTypeDef * huart);
//void WiFiTxCmd(void);
//void ESP32_Module_Reset(void);
uint8_t WifiUartSend(uint8_t * pkt,size_t len);
void ProcessWifiWebPageCMD(char *str);
void WebPageData(uint8_t cmd,uint8_t *data, uint16_t strlen);
void SendFirmwareURL_ToWiFi(char *url, uint8_t accessType);

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/




/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/

#endif /* INC_WIFI_HANDLER_H_ */

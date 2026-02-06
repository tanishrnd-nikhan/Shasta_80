/*
 * Gsm.h
 *
 *  Created on: Nov 25, 2024
 *      Author: Administrator
 */

#ifndef INCLUDES_GSM_H_
#define INCLUDES_GSM_H_

extern UART_HandleTypeDef huart2;


#define Socket1	0x01
#define Socket2	0x2

#define AVERAGE_CSQ        8    // Average CSQ should be -> 18
#define MINI_CSQ           2     //  15
#define MAX_CSQ            30    //  30

#define GSM_RESET_TIMEOUT  600   //Seconds
#define GSM_NetWaitTimeOut 1200    //Seconds
/*---------------------------------------------------------------------------------------------------------*/



/*---------------------------------------------------------------------------------------------------------*/
enum
{
  RSPOK = 0,
  RSPERR = -200
};
enum
{
	DATA_COMPELETE = 1,
	DATA_PENDING = !DATA_COMPELETE
};

enum
{
  FALSE = 0U,
  TRUE = !FALSE
};

enum
{
	READ_FIRM_VER,GET_IMEI, CHECK_SIM , GET_CSQ, CHECK_NETWORK , CHECK_SMS , PdpActivation,
	PrimServerConn, SecServerConn
};

/*---------------------------------------------------------------------------------------------------------*/

enum
{
	GSM_RESET,GSM_CLOSE_TCP,GSM_CPIN,GSM_CSQ,GSM_CREG,
	GSM_CGREG,GSM_COPS,GSM_QICSGP,
	GSM_QIDEACT,GSM_QIACT,GSM_QICFG,
	GSM_QIOPEN,GSM_HS,GSM_CONNECTED
};
typedef enum Net_State
{
	NO_INTERNET,
	GSM_INTERNET,
	WIFI_INTERNET
}Net_S;

/*---------------------------------------------------------------------------------------------------------*/

typedef struct
{
	Net_S status;
}Internet;

typedef struct
{
	char IMEI[18]; 			// IMEI Number
	char IMSI[18]; 			// IMSI Number
	char SimCCID[22]; 		// CCID Number
	uint8_t SimState; 		// SIM Status
	uint8_t NetRegState; 	// Network Register status
	uint8_t CSQlvl; 		// GSM Signals in ASU
	uint8_t PdpState; 		// Network Register status
	uint8_t TcpState; 		//
	uint8_t IsSSL; 		    //
	uint8_t WsState; 		//
	uint8_t WsPort;

} GSMinfostr;

extern GSMinfostr GsmliveStatus;

typedef struct
{
	char APN[40];
	char DNS_IP[40];
	uint16_t TcpPort;

} SysConfig;

typedef struct
{
	uint8_t ConnectID;
	uint16_t PORT;
	char DNS[40];
	char CH_ID[32];
	char CH_PATH[32];

} TypedefServer_Info;

extern TypedefServer_Info Pri_Server_Info_C, Sec_Server_Info_C;

#define GbufSize 10240   // 2048

//#------------
#define GPKEY_Pin GPIO_PIN_8
#define GPKEY_GPIO_Port GPIOA
//#-------------
#define GSM_STS_Pin GPIO_PIN_7
#define GSM_STS_GPIO_Port GPIOD
//#-------------
#define GSMRST_Pin GPIO_PIN_4
#define GSMRST_GPIO_Port GPIOD

#define Socket1	0x01
#define Socket2	0x2



/* Function & Prototypes */
void ClrBuffer(void);
void GetBase64Key(char * ikey);
uint8_t Read_IMEI(void);
uint16_t GetServerResponce(uint8_t Connid , uint8_t * RecvData);
void GetQistate(uint8_t Connid);
uint8_t QiSendToServer(uint8_t Connid,uint8_t *bytbuffr,int16_t bSize);
uint8_t QiSendAck(uint8_t Connid);
void ResetGSMModule(void);
uint8_t GsmSoftReboot(void);
void NetStatus(void);
void QiCloseTcpConn(uint8_t Connid);
void GSMHardReset(void);
void GSMJumpStart(void);
//uint8_t OpenFTPConnection(char *url,uint8_t FTPType);
uint8_t GetNewFirmware(char *downloadurl);
uint8_t GetNewFirmwareFTP(char *downloadurl);

void GSMErrorCodes(uint16_t code);
uint8_t PrintError(char * buff);
uint8_t UploadDiagFileToFTPServer(char *url);// ftp://user:pass@url/path
uint8_t ReadDiagnosticsFileNUpload(void);
uint8_t DiagnosticsFileUploadViaHTTPS(void);

/*<--------------------------------------------------------->*/
extern uint8_t LowCSQ;
extern uint16_t FirmwareDownloadTimer;


#endif /* INCLUDES_GSM_H_ */

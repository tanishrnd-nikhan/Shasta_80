/*
 * WebSocket.h
 *
 *  Created on: Dec 2, 2024
 *      Author: Administrator
 */

#ifndef INC_WEBSOCKET_H_
#define INC_WEBSOCKET_H_



extern RNG_HandleTypeDef hrng;



/*-------Macros----------*/
#define WEB_FIN           0x80
#define MASK_SET          0x80
#define MaxPayloadSize    6144 //1024*4 4Kbyte   // 4096


/*------ENUM------*/
typedef enum
{
 	CONTINUATION1 = 0,	TEXT1 = 1,	BINARY1 = 2,	CLOSE1 = 8,	PING1 = 9,	PONG1 = 10
} WS_OPCODE1;

typedef enum
{
 	Ocpp16 = 0, Ocpp201
} OCPP_PROTOCOL;


typedef enum
{
 	ocpp1_6, ocpp2_0_1
} OCPP_Protocol;

typedef enum
{
	Ethernet = 1, WiFi, GSM
} TypeDefInternetConnectionType;

/*---------------------------------------------------------------------------------------------------------*/
typedef struct
{
	uint8_t Connid;
	char wpath[127];
	char wshost[128];
	char base64Key[28];
	uint8_t payload[MaxPayloadSize]; // 3KByte max Payload
	uint8_t wsopcode;
	uint8_t pmask;
	uint16_t plength;
	uint32_t maskKey;
	uint32_t Ocppmsgid;
	//char Ocppmsgid[64];
	char Servmsgid[64];
	uint8_t OcppPrt;
//	size_t payload_size;
} WebSock;

extern WebSock PrimWebSock;
extern WebSock SecWebSock;

/*<---------------Function & Prototypes------------------>*/
void WebSocketResponce(uint8_t Connid);
void WebSocketConnect(uint8_t Connid);
uint8_t GSMCloseWebSocConnection(void);
void InitlizeWebSockets(void);
void GetHttpWebReq(WebSock * Wsock);
uint8_t QsendToWebSocket(WebSock * wsPack);
uint8_t WiFisendToWebSocket(WebSock * wsPack);
void InternetConnectivity(void);
void InternetConnectivity(void);



extern uint8_t Internetgatewaytype;
extern uint16_t WifiCheckTimeOut;
//extern uint8_t InternetGatewayCheckCmd;

#endif /* INC_WEBSOCKET_H_ */

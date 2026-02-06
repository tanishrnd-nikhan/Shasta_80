/*
 * Dwin.h
 *
 *  Created on: Jan 14, 2025
 *      Author: Administrator
 */

#ifndef INC_DWIN_H_
#define INC_DWIN_H_
void DWIN_SendFormatted(uint16_t addr, const char *fmt, ...);
void DWIN_SendFormatted2(uint16_t addr, const char *fmt, ...);

void RestartHMI(void);
void DWINRxISRSetup(void);
float calculate_temperature(uint16_t adc_value);




#define CMD_HEAD1           0x5A
#define CMD_HEAD2           0xA5
#define CMD_WRITE           0x82
#define CMD_READ            0x83


#define DbufSize  512
#define RFIDDISTIMEOUT 5
#define INFO_PAGE_PERIOD_MS 20


#define waitPluginpge 1
#define Paymentpge    10
#define Chargingpge   4
#define Sessionprpge  5
#define PlugInpge     6
#define Infopge       7
#define Waitfortappge 8
#define PPWCpge       2
#define UpdateSoft    9
#define HelpPge       11
#define Blinkpge 3

#define FaulticonAddr    0x2800
#define GndFaultIcon     9
#define HighvoltIcon     2
#define Lowvolticon      1
#define CCIDfaulticon    3
#define WTFicon          0
#define hightempicon     4
#define contactFailicon  5
#define Exceecurrenticon 6
#define Overcurrenticon  7
#define Humidityerricon  8
#define Unavilicon 21
#define Suspevseicon 20
#define SuspendedEvicon 19
#define finshingremoteicon 15
#define finshingreseticon 16
#define finshingcardicon 17
#define finshingevdissicon 18
#define thankspageicon 12
#define Otacplticon 13
#define Authrisingicon 14
#define Authsuccesicon 10
#define authfailedicon 11
#define Invalidcardicon 22
#define Faultevcommerr 23


#define TZ_INDIA_H   5
#define TZ_INDIA_M   30

#define TZ_USA_EST_H  (-5)
#define TZ_USA_EST_M  (0)

#define TZ_USA_PST_H  (-8)
#define TZ_USA_PST_M  (0)

#define TZ_UAE_H (4)
#define TZ_UAE_M (0)


#define IND      1
#define USAEST   2
#define USAPST   3
#define UAE      4



extern UART_HandleTypeDef huart3;
extern uint8_t PilotState;
extern uint8_t Fault_Deduct;
extern uint8_t WifiSignalSth;
extern uint8_t Authpagetimeout;


extern _Bool DoorSts;
extern _Bool authpass;
extern _Bool AuthreqTimeout;


#define DWIN_MAX_CACHE  10   // number of text fields you use

typedef struct
{
    uint16_t addr;
    char     lastText[64];
} DWIN_TextCache_t;


typedef struct{

	uint32_t ChargingTime;
	uint32_t ParkingTime;

}DisplayStuff32;

typedef struct{

}DisplaystuffBool;



#endif /* INC_DWIN_H_ */

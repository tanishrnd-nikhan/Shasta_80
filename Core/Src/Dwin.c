
/*
 * Dwin.c
 *
 *  Created on: Nov 29, 2024
 *      Author: ANKIT
 */

#include"main.h"
#include"Gsm.h"
#include"ExtFlash.h"
#include"ChargState.h"
#include"Dwin.h"
#include"OcppApi.h"
#include"ChargerData.h"
#include <math.h>
#include"stdarg.h"
#include <math.h>


/* ================================
   INFO PAGE STRINGS
================================ */

static const char *str_out_lug   = "OL1: %u L2: %u      ";
static const char *str_in_lug    = "INL1: %u L2: %u     ";
static const char *str_plug_temp = "PL1: %u PL2: %u";
static const char *str_park_time = "Parked time: %lu Min";
static const char *str_hum_err   = "Humidity Sensor Err...!";
static const char *str_sht_temp  = "sTemp: %u";
static const char *str_sht_Humid  = "Humidity: %u%%";
static const char *str_meter_temp= "mTemp: %lu";
static const char *str_max_curr  = "Max Current: %lu Amps";
static const char *str_lid_close = "LID Status: CLOSE";
static const char *str_lid_open  = "LID Status: OPEN";
static const char *str_sess_kwh  = "Session kWh: %.4f";
static const char *str_ocppup    = "OCPP Connected    ";
static const char *str_ocppdn    = "OCPP not Connected";
static const char *str_gweth     = "Gateway Ethernet";
static const char *str_gw_wifi   = "Gateway Wi-Fi";
static const char *str_gw_gsm    = "Gateway Cellular";


char Tftstr[250];  // Define Tftstr as a character array of sufficient size



uint16_t humidity = 0;
uint16_t temprature = 0;
uint16_t Slen = 0;

uint32_t PdTime = 0;
uint32_t CdTime = 0;

uint32_t CdStartTime = 0;
uint32_t PdStartTime = 0;

/*==============================================================================*/

_Bool authpass = 0;
_Bool AuthreqTimeout;
_Bool Parkfeeapplied = 0;

/*==============================================================================*/

uint8_t rxByte;              // for receiving 1 byte
uint8_t header_ok = 0;
uint8_t Authpagetimeout = 0;
uint8_t Dbuf[16];
uint8_t Dbufi = 0;
uint8_t valid1[9] = {0x5A,0xA5,0x06,0x83,0x29,0x00,0x01,0x00,0x01};
uint8_t valid2[9] = {0x5A,0xA5,0x06,0x83,0x29,0x00,0x01,0x00,0x02};
uint8_t Strdata[250];
uint8_t SendCount = 0, Counter60s = 0, SysMode = 0;
uint8_t Counter1 = 0, Counter2 = 0, StateOfPlug = 0, LastauthMode = 255;
uint8_t TimeZone = 0;


/*==============================================================================*/
static volatile uint8_t UartEnable = 1;
static uint8_t DUartEnable = 0;


/*==============================================================================*/
extern uint16_t CountForTFT;
extern UART_HandleTypeDef huart3;
HAL_StatusTypeDef SHTC3_GetTempHumi(uint16_t *temp, uint16_t *humi);
static DWIN_TextCache_t dwinCache[DWIN_MAX_CACHE] = {0};

/*==============================================================================*/

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
uint32_t RTC_GetEpochSeconds(void)
{
    RTC_TimeTypeDef sTime;
    RTC_DateTypeDef sDate;

    HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN); // MUST be read after time

    return (sTime.Hours * 3600UL) +
           (sTime.Minutes * 60UL) +
           (sTime.Seconds);
}


/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
void TransmitData(uint8_t *data, uint32_t len){

	HAL_UART_Transmit(&huart3, data, len, HAL_MAX_DELAY);
}


void RestartHMI(void){
	uint8_t sendBuffer[10] = {CMD_HEAD1, CMD_HEAD2, 0x07, CMD_WRITE, 0x00, 0x04, 0x55, 0xaa, CMD_HEAD1, CMD_HEAD2};
    for(uint8_t i = 0; i < 100; i++){TransmitData(sendBuffer, sizeof(sendBuffer));HAL_Delay(2);}

}


void SetPageHMI(uint16_t pageAddr)
{
    uint8_t sendBuffer[10] = {
        CMD_HEAD1, CMD_HEAD2,
        0x07, 0x82,
        0x00, 0x84, // Address for "set page"
        0x5A, 0x01, // Command code
        (pageAddr >> 8) & 0xFF, // High byte
        pageAddr & 0xFF         // Low byte
    };
    TransmitData(sendBuffer, sizeof(sendBuffer));
}

void Write_Data_On_Address(uint32_t Data, uint32_t Address){

	uint8_t sendBuffer[8] = {CMD_HEAD1, CMD_HEAD2, 0x05, CMD_WRITE, 0x00, 0x00, 0x00, 0x00};
	sendBuffer[4] = (Address>>8) & 0xFF; sendBuffer[5] = (Address & 0xFF);
	sendBuffer[6] = (Data >> 8) & 0xFF; sendBuffer[7] = (Data & 0xFF);
	TransmitData(sendBuffer, 8);

}


void Write_Str_On_Address(unsigned char *datastr, unsigned int address){

	unsigned char sendBuffer[10];

	sendBuffer[0] = CMD_HEAD1;
	sendBuffer[1] = CMD_HEAD2;
	sendBuffer[2] = 0x05;
	sendBuffer[3] = CMD_WRITE;
	sendBuffer[4] = (unsigned char)(address >> 8);
	sendBuffer[5] = (unsigned char)(address);
    TransmitData(sendBuffer, 8);
}


void set_address(unsigned int address, unsigned char length){

	uint8_t sendBuffer[10];
	sendBuffer[0] = CMD_HEAD1;
	sendBuffer[1] = CMD_HEAD2;
	sendBuffer[2] = length + 3;
	sendBuffer[3] = CMD_WRITE;
	sendBuffer[4] = (unsigned char)(address >> 8);
	sendBuffer[5] = (unsigned char)address;
	sendBuffer[6] = 0;

	TransmitData(sendBuffer, 6);
	memset(sendBuffer, 0, 10);

}
/*-------------------------------------------------------------------------------------------------------*/
/*-------------------------------------------------------------------------------------------------------*/
void Sendqrhmi(void)
{
    uint8_t data[] = {
        0x5A, 0xA5, 0x1C, 0x82, 0x52, 0x40, 0x68,
        0x74, 0x74, 0x70, 0x3A, 0x2F, 0x2F, 0x77,
        0x77, 0x77, 0x2E, 0x64, 0x77, 0x69, 0x6E,
        0x2E, 0x63, 0x6F, 0x6D, 0x2E, 0x63, 0x6E,
        0x2F, 0xFF, 0xFF
    };
    set_address(6400, sizeof(data));
    HAL_UART_Transmit(&huart3, data, sizeof(data), 100);
//    while (HAL_UART_GetState(&huart3) != HAL_UART_STATE_READY);
}
/*-------------------------------------------------------------------------------------------------------*/
/*-------------------------------------------------------------------------------------------------------*/
void DWIN_SendFormatted2(uint16_t addr, const char *fmt, ...)
{

	char buf[64];
    va_list args;

    //# Clear Address 1st
    memset(buf, 0, strlen(buf));
    set_address(addr, strlen(buf));
    HAL_UART_Transmit(&huart3, (uint8_t *)buf, strlen(buf), 100);

    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);

    uint16_t len = strlen(buf);
    set_address(addr, len);
    HAL_UART_Transmit(&huart3, (uint8_t *)buf, len, 100);
    while (HAL_UART_GetState(&huart3) != HAL_UART_STATE_READY);
}

static DWIN_TextCache_t* DWIN_GetCache(uint16_t addr)
{
    for (int i = 0; i < DWIN_MAX_CACHE; i++)
    {
        if (dwinCache[i].addr == addr)
            return &dwinCache[i];

        if (dwinCache[i].addr == 0)
        {
            dwinCache[i].addr = addr;
            return &dwinCache[i];
        }
    }
    return NULL;  // cache full
}


void DWIN_SendFormatted(uint16_t addr, const char *fmt, ...)
{
    char newText[64];
    va_list args;

    DWIN_TextCache_t *cache = DWIN_GetCache(addr);
    if (cache == NULL)
        return;   // no cache slot available

    /* Format new string */
    va_start(args, fmt);
    vsnprintf(newText, sizeof(newText), fmt, args);
    va_end(args);

    /* If same text, skip */
    if (strcmp(cache->lastText, newText) == 0)
        return;

    uint16_t oldLen = strlen(cache->lastText);
    uint16_t newLen = strlen(newText);

    /* Clear old text area completely */
    if (oldLen > 0)
    {
        char clearBuf[64] = {0};
        set_address(addr, oldLen);
        HAL_UART_Transmit(&huart3, (uint8_t *)clearBuf, oldLen, 100);
        while (HAL_UART_GetState(&huart3) != HAL_UART_STATE_READY);
    }

    /* Write new text */
    set_address(addr, newLen);
    HAL_UART_Transmit(&huart3, (uint8_t *)newText, newLen, 100);
    while (HAL_UART_GetState(&huart3) != HAL_UART_STATE_READY);

    /* Update cache */
    strncpy(cache->lastText, newText, sizeof(cache->lastText) - 1);
}


/*-------------------------------------------------------------------------------------------------------*/
/*----------------------------------- Calibrating NTC Temperature Sensor --------------------------------*/

#define BETA_VALUE 3700.0      // Tuned from 3950 to fix high-temp deviation
#define R_FIXED     47000.0
#define R0          10000.0
#define T0          298.15     // 25°C in Kelvin
#define VCC         3.3
#define ADC_MAX     4095.0

/*--------------------------------------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------------------------------------*/
float calculate_temperature(uint16_t adc_value) {
    float v_out = (adc_value / ADC_MAX) * VCC;
    float r_ntc = (R_FIXED * v_out) / (VCC - v_out);
    float temp_kelvin = 1.0 / ((1.0 / T0) + (1.0 / BETA_VALUE) * log(r_ntc / R0));
    float temp_celsius = temp_kelvin - 273.15;
    float temp_fahrenheit = (temp_celsius * 9.0 / 5.0) + 32.0;
    return temp_fahrenheit;
}



/*--------------------------------------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------------------------------------*/
/*Set Current Allocation Bar Status*/
void MaxxCurrentSetSwtich(void)
{
    Write_Data_On_Address(CurrentAllocation_Lim, 0x6201);            //# Current on bar Set Maximum Current

#if(0)
	switch(CurrentAllocation_Lim){

	//# 0.
	case CurrentLim_10:
        Write_Data_On_Address(CurrentAllocation_Lim, 0x6201);            //# Current on bar Set Maximum Current
		break;
	//# 1.
	case CurrentLim_20:
        Write_Data_On_Address(0x10, 0x6201);            //# Current on bar Set Maximum Current
		break;
	//# 2.
	case CurrentLim_30:
        Write_Data_On_Address(0x15, 0x6201);            //# Current on bar Set Maximum Current
		break;
	//# 3.
	case CurrentLim_40:
        Write_Data_On_Address(0x20, 0x6201);            //# Current on bar Set Maximum Current
		break;
	//# 4.
	case CurrentLim_50:
        Write_Data_On_Address(0x25, 0x6201);            //# Current on bar Set Maximum Current
		break;
	//# 5.
	case CurrentLim_60:
        Write_Data_On_Address(0x30, 0x6201);            //# Current on bar Set Maximum Current
		break;
	//# 6.
	case CurrentLim_70:
        Write_Data_On_Address(0x35, 0x6201);            //# Current on bar Set Maximum Current
		break;
	//# 7.
	case CurrentLim_80:
        Write_Data_On_Address(0x40, 0x6201);            //# Current on bar Set Maximum Current
		break;
	}
#endif
}
/*--------------------------------------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------------------------------------*/
static void ShowNetworkData(void){
	uint8_t iconIndex = 0;

	if (WsOverEth) {
	   iconIndex = (PrimServer.ServerState == Ocpplinkup) ? 10 : 9;
	}
	else if (WsOverWiFi) {
	   if (PrimServer.ServerState == Ocpplinkup) {
	     // Example: You can re-enable detailed WiFi bars later
	     iconIndex = 5;  // Full signal (or use your WifiSigSth logic)
	   } else {
	     iconIndex = 6;  // No connection
	   }
	}
	else if (WsOverGSM) {
	uint8_t csq = GsmliveStatus.CSQlvl;
	if (PrimServer.ServerState == Ocpplinkup) {
	if      (csq <  10) iconIndex = 0;
	else if (csq <  14) iconIndex = 1;
	else if (csq <  20) iconIndex = 2;
	else if (csq <  25) iconIndex = 3;
	else
		iconIndex = 4;  // 25+ → full bars
	}
	else{	iconIndex = 0; }
	}
    Write_Data_On_Address(iconIndex, 0x6003);
    }

/*--------------------------------------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------------------------------------*/
/*

RTC_TimeTypeDef rtcLast;
RTC_DateTypeDef rtcDate;

uint8_t rtcRunning = 0;


static uint32_t RTC_Seconds(RTC_TimeTypeDef *t)
{
    return (t->Hours * 3600UL) +
           (t->Minutes * 60UL) +
           (t->Seconds);
}


void UpdateCdTime_RTC(uint8_t relayState)
{
    RTC_TimeTypeDef now;
    RTC_DateTypeDef date;

    HAL_RTC_GetTime(&hrtc, &now, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &date, RTC_FORMAT_BIN);

    if(relayState)
    {
        if(!rtcRunning)
        {
            rtcLast = now;
            rtcRunning = 1;
        }
        else
        {
            uint32_t lastSec = RTC_Seconds(&rtcLast);
            uint32_t nowSec  = RTC_Seconds(&now);
            uint32_t delta;

            if(nowSec >= lastSec)
                delta = nowSec - lastSec;
            else
                delta = (86400UL - lastSec) + nowSec;

            CdTime += delta;
            rtcLast = now;
        }
    }
    else
    {
        rtcRunning = 0;   // pause
    }
}
*/



static void ShowMeterData(void){
    static uint8_t Cnt = 0;
    Cnt++;

    /*UpdateCdTime_RTC(RelayHigh ? 1 : 0);*/

    switch(Cnt){

    case 1:
    	if(Chrg1State.InfopageSet){
        	if(EvStatus.MeterStatus == Faulted) DWIN_SendFormatted(0x6940,"Sys Meter Error");
        	else DWIN_SendFormatted2(0x6940,"I: %.2f A  V: %uV", EvStatus.MeterCurrent,(uint16_t)EvStatus.MeterVoltage);
    	}
    	break;

    case 2:
        if(PilotState == Charging){
    	// ------------ 1. Display kWh -----------------------------
        DWIN_SendFormatted2(0x2000, ": %.4f kWh      ", EvStatus.SessionTkwh);

        // ------------ 2. Time Formatting -------------------------
        uint32_t hrs  = CdTime / 3600;
        uint32_t mins = (CdTime % 3600) / 60;
        uint32_t secs = CdTime % 60;

        DWIN_SendFormatted2(0x2040, "%: %02lu:%02lu:%02lu", hrs, mins, secs);
        DWIN_SendFormatted2(0x2080, ": N/A");

        // ------------ 3. Rounded Values --------------------------
        float cur  = ((int)(EvStatus.MeterCurrent * 100))   / 100.0f;     // 2 decimals
        float volt = ((int)(EvStatus.MeterVoltage * 10000)) / 10000.0f;   // 4 decimals

        float delikwhvalue = (cur * volt) / 1000.0f;
        delikwhvalue = ((int)(delikwhvalue * 10000)) / 10000.0f;

        // ------------ 4. Display kW ------------------------------
        DWIN_SendFormatted2(0x2120, ": %.4f kW", delikwhvalue);
        }
    	break;

    default:Cnt = 0; break;

    }

}

/*--------------------------------------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------------------------------------*/
static void DisplayPilotHandler(void){


	static _Bool WaitForAuth = 0;
	static _Bool cleartxnreason = 0;
	static uint8_t TxnStopRes = 0;
    static uint8_t LaststatePilot = 0;
    if(PilotState != LaststatePilot){Chrg1State.TftPST = 0;}

	switch(PilotState){

	case Finishing:
		LaststatePilot = Finishing;

		//# Set Finishing Page
		if(Chrg1State.Pilotstatewait > 1 && Chrg1State.Pilotstatewait < 4000){
 	       if(!cleartxnreason){TxnStopRes = Conn1OcppSes.StopReason;cleartxnreason= 1;}
 	       switch(TxnStopRes){

 	       case Remote:
       		SetPageHMI(Blinkpge);
       		Write_Data_On_Address(finshingremoteicon,FaulticonAddr);
	    	   break;

 	       case SoftReset:
       		SetPageHMI(Blinkpge);
       		Write_Data_On_Address(finshingreseticon,FaulticonAddr);
	             break;

 	       case Local:
       		SetPageHMI(Blinkpge);
       		Write_Data_On_Address(finshingcardicon,FaulticonAddr);
	    	    break;

 	       case EVDisconnected:
       		SetPageHMI(Blinkpge);
       		Write_Data_On_Address(finshingevdissicon,FaulticonAddr);
	    	    break;

 	       case HardReset:
       		SetPageHMI(Blinkpge);
       		Write_Data_On_Address(finshingreseticon,FaulticonAddr);
	    	    break;

 	       default:
       		SetPageHMI(Blinkpge);
       		Write_Data_On_Address(finshingevdissicon,FaulticonAddr);
 	    	     break;

      	    }

		}

		//# Set the Summary
		if(Chrg1State.Pilotstatewait > 4000 && Chrg1State.Pilotstatewait < 20000){
			SetPageHMI(Sessionprpge);
    		DWIN_SendFormatted2(0x1284, ": %.4f kWh     ",EvStatus.SessionTkwh); //# Energy Delivered

        	uint8_t pdhrs  = PdTime / 3600;
        	uint8_t pdmins = (PdTime % 3600) / 60;
        	uint8_t pdsecs = PdTime % 60;
        	DWIN_SendFormatted2(0x1244, "%: %02lu:%02lu:%02lu",pdhrs,pdmins,pdsecs);             //# Parking Time

    		uint8_t cdhrs  = CdTime / 3600;
    		uint8_t cdmins = (CdTime % 3600) / 60;
    		uint8_t cdsecs = CdTime % 60;
    		DWIN_SendFormatted2(0x1324, "%: %02lu:%02lu:%02lu",cdhrs,cdmins,cdsecs);             //# Charging Time

    		DWIN_SendFormatted2(0x1364, ": N/A");                       //# Energy Cost
    	    DWIN_SendFormatted2(0x1404, ": N/A");                       //# Parking Cost
    	    DWIN_SendFormatted2(0x1444, ": N/A");                       //# Total Payable
		}

		//# Set the Summary
		if(Chrg1State.Pilotstatewait > 20000 && Chrg1State.Pilotstatewait < 26000){
			  EvStatus.SessionTkwh = 0.00000f; //# Clear the session kWh
			  Chrg1State.CardSensed = 0;
			  SetPageHMI(Blinkpge);
    		  Chrg1State.CardSensed = 0;
    	      Write_Data_On_Address(thankspageicon,FaulticonAddr);
    		  Chrg1State.CardSensed = 0;
		      CdTime = 0;
		}
		break;

    case SuspendedEV:
    	/*---------------------------------------------------------------------------------------*/
    	LaststatePilot = SuspendedEV;
    	if(Chrg1State.TftPST <= 3){
		SetPageHMI(Blinkpge);
		Write_Data_On_Address(SuspendedEvicon,FaulticonAddr);
    	}
    	/*---------------------------------------------------------------------------------------*/
    	else if(Chrg1State.TftPST > 3 && Chrg1State.TftPST <= 6 ){
		SetPageHMI(Sessionprpge);
    	DWIN_SendFormatted(0x1284, ": %.4f kWh     ",EvStatus.SessionTkwh); //# Energy Delivered

    	uint8_t pdhrs  = PdTime / 3600;
    	uint8_t pdmins = (PdTime % 3600) / 60;
    	uint8_t pdsecs = PdTime % 60;
    	DWIN_SendFormatted(0x1244, "%: %02lu:%02lu:%02lu",pdhrs,pdmins,pdsecs);             //# Parking Time

		uint8_t cdhrs  = CdTime / 3600;
		uint8_t cdmins = (CdTime % 3600) / 60;
		uint8_t cdsecs = CdTime % 60;
		DWIN_SendFormatted2(0x1324, "%: %02lu:%02lu:%02lu",cdhrs,cdmins,cdsecs);             //# Charging Time

    	DWIN_SendFormatted2(0x1364, ": N/A");                       //# Energy Cost
    	DWIN_SendFormatted2(0x1404, ": N/A");                       //# Parking Cost
    	DWIN_SendFormatted2(0x1444, ": N/A");                       //# Total Payable
    	}
    	else if(Chrg1State.TftPST > 6){ Chrg1State.TftPST = 0; }
        /*---------------------------------------------------------------------------------------*/
    	break;

    case Unavailable:
    	LaststatePilot = Unavailable;
		SetPageHMI(Blinkpge);
		Write_Data_On_Address(Unavilicon,FaulticonAddr);
    	break;


    case Charging:
    {
        LaststatePilot = Charging;

        if (HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_13) == 1)
        {
            WaitForAuth = 0;
            Connector1.Tftwait = 0;
            Chrg1State.CardSensed = 1;

            // ------------ Simplified TFT PST Page Logic -------------
            if (Chrg1State.TftPST < 14)
            {
                SetPageHMI(Chargingpge);
            }
            else
            {
                Chrg1State.TftPST = 0;
            }
            authpass = 0;
        }
        else
        {
            // No card → go to Wait for Auth or PlugIn depending on mode
            if (!WaitForAuth && !authpass && !ChrgConfig.FreeVendMode)
            {
                Connector1.Tftwait = 5;
                WaitForAuth = 1;
                SetPageHMI(Waitfortappge);
                cleartxnreason = 0;
            }
            else if (ChrgConfig.FreeVendMode || ChrgConfig.FreeVendMode == SoftFreevendMode)
            {
                Connector1.Tftwait = 5;
                WaitForAuth = 1;
                SetPageHMI(PlugInpge);
                cleartxnreason = 0;
            }
            else
            {
                break;
            }
        }
    }
    break;


	    /*----------------------------------------------------------------------------------------------------------*/
	    /*----------------------------------------------------------------------------------------------------------*/
	    case Available:


	        char helpLine[64];
	        float maxPowerkW;

	        /* Prepare common strings & values */
	        snprintf(helpLine, sizeof(helpLine),
	                 "Need Help? Call Us: %s", ChrgConfig.HelplineNo);

	        maxPowerkW = (CurrentAllocation_Lim * 240.0f) / 1000.0f;

	        /* Reset flags */
	        LaststatePilot = Available;
	        Sendqrhmi();
	        WaitForAuth      = 0;
	        Connector1.Tftwait = 0;
	        cleartxnreason   = 0;
	        CdTime           = 0;

	        if (authpass)
	            break;

	        /* ---------------- UI Page Handling ---------------- */

	        if (Chrg1State.TftPST <= 4)
	        {
/*
	            SetPageHMI(waitPluginpge);
	            DWIN_SendFormatted(0x3300,
	                "Welcome Powering Your Ride with Blink");
*/

	        	SetPageHMI(waitPluginpge);
	        	DWIN_SendFormatted(0x3300,"%s", ChrgConfig.WelcomeMsg);


	        }
	        else if (Chrg1State.TftPST <= 8)
	        {
	            SetPageHMI(waitPluginpge);
	            DWIN_SendFormatted(0x3300,
	                "Maximum Deliverable Power %.2f kW AC", maxPowerkW);

	        }
	        else if (Chrg1State.TftPST <= 12)
	        {
	            SetPageHMI(waitPluginpge);
	            DWIN_SendFormatted(0x3300, "%s", helpLine);

	        }
	        else if (Chrg1State.TftPST < 20)
	        {
	            SetPageHMI(PPWCpge);

	            DWIN_SendFormatted2(0x1020, ": $%.2f/Session", ChrgConfig.SessionCost);
	            DWIN_SendFormatted2(0x1000, ": $%.2f/kWh",     ChrgConfig.ChargingCost);

	            if (ChrgConfig.ParkingPaid)
	            {
	                DWIN_SendFormatted2(0x3000, ": $%.2f/10mins", ChrgConfig.ParkingCost);
	                Write_Data_On_Address(7, 0x3820);
	            }
	            else
	            {
	                DWIN_SendFormatted2(0x3000, ": $00/00mins");
	                Write_Data_On_Address(6, 0x3820);
	            }

	            DWIN_SendFormatted(0x3180, "%s", ChrgConfig.OfferMsg);
	        }
	        else if (Chrg1State.TftPST < 24)
	        {
	            SetPageHMI(Paymentpge);
	            DWIN_SendFormatted(0x3340, "%s", helpLine);
	        }
	        else
	        {
	            Chrg1State.TftPST = 0;
	        }
	    	break;


      	/*----------------------------------------------------------------------------------------------------------*/
      	/*----------------------------------------------------------------------------------------------------------*/
        case Preparing:
    	LaststatePilot = Preparing;
    	cleartxnreason = 0;
    	if(authpass){break;}
    	if(!ChrgConfig.FreeVendMode){
    		if(Chrg1State.TftPST <= 3){SetPageHMI(PlugInpge);
			float maxxkwh = CurrentAllocation_Lim * 240;
			maxxkwh = maxxkwh/1000;
          	DWIN_SendFormatted(0x6980,"Max Power %.1fkWh AC         ",maxxkwh);
    		}
    	    if(Chrg1State.TftPST > 3 && Chrg1State.TftPST <= 6){SetPageHMI(Waitfortappge);}
      	    else if(Chrg1State.TftPST > 3 && Chrg1State.TftPST <= 9){SetPageHMI(PlugInpge);
			float maxxkwh = CurrentAllocation_Lim * 240;
			maxxkwh = maxxkwh/1000;
          	DWIN_SendFormatted(0x6980,"Max Power %.1fkWh AC        ",maxxkwh);
      	    }
      	    else if(Chrg1State.TftPST > 9 && Chrg1State.TftPST < 12){SetPageHMI(Waitfortappge);}
      	    else if(Chrg1State.TftPST >= 12){Chrg1State.TftPST = 0;}
    	}else{
    		if(Chrg1State.TftPST <= 5){SetPageHMI(PlugInpge);
			float maxxkwh = CurrentAllocation_Lim * 240;
			maxxkwh = maxxkwh/1000;
          	DWIN_SendFormatted(0x6980,"Max Power %.1fkWh AC        ",maxxkwh);
    		}
    		else if(Chrg1State.TftPST > 5 && Chrg1State.TftPST <= 9){SetPageHMI(PlugInpge);
			float maxxkwh = CurrentAllocation_Lim * 240;
			maxxkwh = maxxkwh/1000;
          	DWIN_SendFormatted(0x6980,"Max Power %.1fkWh AC        ",maxxkwh);
    		}
    		else if(Chrg1State.TftPST >= 9){Chrg1State.TftPST = 0;}
    	}
    	break;

    case SuspendedEVSE:
		SetPageHMI(Blinkpge);
		Write_Data_On_Address(Suspevseicon,FaulticonAddr);
    	break;



    default:
    	break;
	}

}

/*--------------------------------------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------------------------------------*/
static void DisplayFaultHandler(void){
    //# 4. Fault & Handler

	char DisplayHelpLine1[64];
	char DisplayHelpLine2[64];
	snprintf(DisplayHelpLine1, sizeof(DisplayHelpLine1),
	         "    Helpline: %s", ChrgConfig.HelplineNo);

	snprintf(DisplayHelpLine2, sizeof(DisplayHelpLine2),
	         "Need Help? Call Us: %s", ChrgConfig.HelplineNo);


//	_Bool CanShowEVCommErr = Pstate == EvCommErr
//   		               && Connector1.chargerstate != Faulted;
//
//	if(CanShowEVCommErr){
//		if(Chrg1State.TftPST < 5){
//			SetPageHMI(Blinkpge);
//			Write_Data_On_Address(Faultevcommerr,FaulticonAddr);
//	    }
//		else if(Chrg1State.TftPST >= 5 && Chrg1State.TftPST < 10){
//			SetPageHMI(HelpPge);
//		}
//		else{
//			Chrg1State.TftPST = 0;
//		}
//    	DWIN_SendFormatted(0x4000, "%s", DisplayHelpLine1);
//    	DWIN_SendFormatted(0x4040, "%s", DisplayHelpLine2);
//	}


	switch(Fault_Deduct){

        case GroundFault_Deduct:
        	if(Chrg1State.TftPST < 5){
        		SetPageHMI(Blinkpge);
        		Write_Data_On_Address(GndFaultIcon,FaulticonAddr);
        	}
        	else if(Chrg1State.TftPST >= 5 && Chrg1State.TftPST < 10){SetPageHMI(HelpPge);}
        	else{Chrg1State.TftPST = 0;}
        	DWIN_SendFormatted(0x4000, "%s", DisplayHelpLine1);
        	DWIN_SendFormatted(0x4040, "%s", DisplayHelpLine2);
        	break;

        case LowVoltageFault:
        	if(Chrg1State.TftPST < 5){
        		SetPageHMI(Blinkpge);
        		Write_Data_On_Address(Lowvolticon,FaulticonAddr);
        	}
        	else if(Chrg1State.TftPST >= 5 && Chrg1State.TftPST < 10){SetPageHMI(HelpPge);}
        	else{Chrg1State.TftPST = 0;}
        	DWIN_SendFormatted(0x4000, "%s", DisplayHelpLine1);
        	DWIN_SendFormatted(0x4040, "%s", DisplayHelpLine2);
        	break;

        case HighVoltageFault:
        	if(Chrg1State.TftPST < 5){
        		SetPageHMI(Blinkpge);
        		Write_Data_On_Address(HighvoltIcon,FaulticonAddr);
        	}
        	else if(Chrg1State.TftPST >= 5 && Chrg1State.TftPST < 10){SetPageHMI(HelpPge);}
        	else{Chrg1State.TftPST = 0;}
        	DWIN_SendFormatted(0x4000, "%s", DisplayHelpLine1);
        	DWIN_SendFormatted(0x4040, "%s", DisplayHelpLine2);
        	break;

        case OvercurrentFault:
        	if(Chrg1State.TftPST < 5){
        		SetPageHMI(Blinkpge);
    		    Write_Data_On_Address(Overcurrenticon,FaulticonAddr);
            }
        	else if(Chrg1State.TftPST >= 5 && Chrg1State.TftPST < 10){SetPageHMI(HelpPge);}
        	else{Chrg1State.TftPST = 0;}
        	DWIN_SendFormatted(0x4000, "%s", DisplayHelpLine1);
        	DWIN_SendFormatted(0x4040, "%s", DisplayHelpLine2);
        	break;

        case CCIDFault:
        	if(Chrg1State.TftPST < 5){
        		SetPageHMI(Blinkpge);
        		Write_Data_On_Address(CCIDfaulticon,FaulticonAddr);
        	}
        	else if(Chrg1State.TftPST >= 5 && Chrg1State.TftPST < 10){SetPageHMI(HelpPge);}
        	else{Chrg1State.TftPST = 0;}
        	DWIN_SendFormatted(0x4000, "%s", DisplayHelpLine1);
        	DWIN_SendFormatted(0x4040, "%s", DisplayHelpLine2);
        	break;

        case HighTempFault:
        	if(Chrg1State.TftPST < 5){
        		SetPageHMI(Blinkpge);
        		Write_Data_On_Address(hightempicon,FaulticonAddr);
        	}
        	else if(Chrg1State.TftPST >= 5 && Chrg1State.TftPST < 10){SetPageHMI(HelpPge);}
        	else{Chrg1State.TftPST = 0;}
        	DWIN_SendFormatted(0x4000, "%s", DisplayHelpLine1);
        	DWIN_SendFormatted(0x4040, "%s", DisplayHelpLine2);
        	break;

        case CurrentOverAllocation:
        	if(Chrg1State.TftPST < 5){
        		SetPageHMI(Blinkpge);
        		Write_Data_On_Address(Exceecurrenticon,FaulticonAddr);
        	}
        	else if(Chrg1State.TftPST >= 5 && Chrg1State.TftPST < 10){SetPageHMI(HelpPge);}
        	else{Chrg1State.TftPST = 0;}
        	DWIN_SendFormatted(0x4000, "%s", DisplayHelpLine1);
        	DWIN_SendFormatted(0x4040, "%s", DisplayHelpLine2);
        	break;

        case RelayFault:
        	if(Chrg1State.TftPST < 5){
        		SetPageHMI(Blinkpge);
        		Write_Data_On_Address(contactFailicon,FaulticonAddr);
        	}
        	else if(Chrg1State.TftPST >= 5 && Chrg1State.TftPST < 10){SetPageHMI(HelpPge);}
        	else{Chrg1State.TftPST = 0;}
        	DWIN_SendFormatted(0x4000, "%s", DisplayHelpLine1);
        	DWIN_SendFormatted(0x4040, "%s", DisplayHelpLine2);
        	break;

        case WireThefted:
	        //# 7. Wire Theft Signal
            if(!WireStatus){
            	if(Chrg1State.TftPST < 5){
            		SetPageHMI(Blinkpge);
            		Write_Data_On_Address(WTFicon,FaulticonAddr);
            	}
            	else if(Chrg1State.TftPST >= 5 && Chrg1State.TftPST < 10){SetPageHMI(HelpPge);}
            	else{Chrg1State.TftPST = 0;}
        	DWIN_SendFormatted(0x4000, "%s", DisplayHelpLine1);
        	DWIN_SendFormatted(0x4040, "%s", DisplayHelpLine2);
            }else break;
        	break;

        case humidity_err:
        	if(Chrg1State.TftPST < 5){
        		SetPageHMI(Blinkpge);
    		    Write_Data_On_Address(Humidityerricon,FaulticonAddr);
            }
        	else if(Chrg1State.TftPST >= 5 && Chrg1State.TftPST < 10){SetPageHMI(HelpPge);}
        	else{Chrg1State.TftPST = 0;}
        	DWIN_SendFormatted(0x4000, "%s", DisplayHelpLine1);
        	DWIN_SendFormatted(0x4040, "%s", DisplayHelpLine2);
        	break;

        case EVCommunicationErr:
        	if(Chrg1State.TftPST < 5){
    			SetPageHMI(Blinkpge);
    			Write_Data_On_Address(Faultevcommerr,FaulticonAddr);
            }
        	else if(Chrg1State.TftPST >= 5 && Chrg1State.TftPST < 10){SetPageHMI(HelpPge);}
        	else{Chrg1State.TftPST = 0;}
        	DWIN_SendFormatted(0x4000, "%s", DisplayHelpLine1);
        	DWIN_SendFormatted(0x4040, "%s", DisplayHelpLine2);
            break;

        default:
        	break;
        }

}

/*--------------------------------------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------------------------------------*/
static void DisplayUnavailable(void)
{
	SetPageHMI(Blinkpge);
	Write_Data_On_Address(Unavilicon,FaulticonAddr);
}

/*--------------------------------------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------------------------------------*/
void FormatCPID(char *out, const char *in)
{
    memcpy(out, &in[0], 4);
    out[4] = '-';
    memcpy(&out[5], &in[4], 4);
    out[9] = '-';
    memcpy(&out[10], &in[8], 4);
    out[14] = '-';
    memcpy(&out[15], &in[12], 5);
    out[20] = '\0';
}

/*--------------------------------------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------------------------------------*/
void Convert_UTC_To_TZ(RTC_TimeTypeDef *src, RTC_TimeTypeDef *dst, int8_t hr_offset, int8_t min_offset)
{
    int32_t hour  = src->Hours  + hr_offset;
    int32_t min   = src->Minutes + min_offset;

    // Normalize minutes overflow/underflow
    if (min >= 60) {
        min -= 60;
        hour++;
    } else if (min < 0) {
        min += 60;
        hour--;
    }

    // Normalize hour overflow/underflow (24h)
    if (hour >= 24) {
        hour -= 24;
    } else if (hour < 0) {
        hour += 24;
    }

    // Assign back
    dst->Hours   = hour;
    dst->Minutes = min;
    dst->Seconds = src->Seconds;   // optional
}

/*--------------------------------------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------------------------------------*/
static void DisplayChargerDet(void){

    Chrg1State.RfidState = RfidStateidle;
	static uint8_t MeterdataCnt = 0;
    MeterdataCnt++;


	switch(MeterdataCnt){
	case 1:
	    break;

	case 2:
	    if(EvStatus.MeterStatus == stsMeterStart){
	    	DWIN_SendFormatted(0x6B40, "Charging Time: %lu Min",CdTime/60);
	    }else{
	    	DWIN_SendFormatted(0x6B40, "Total kWh: %.4f              ",EvStatus.TotalpowerConsume);
	    }
	    break;

	case 3:
	    break;

    //# Update the time and the date on the display
	case 4:
	{
	    RTC_TimeTypeDef utc, local;
	    HAL_RTC_GetTime(&hrtc, &utc, RTC_FORMAT_BIN);

	    int8_t tz_hour = 0;
	    int8_t tz_min  = 0;

	    switch (ChrgConfig.TimeZone)
	    {
	        case IND:      tz_hour = TZ_INDIA_H;     tz_min = TZ_INDIA_M;     break;
	        case USAEST:   tz_hour = TZ_USA_EST_H;   tz_min = TZ_USA_EST_M;   break;
	        case USAPST:   tz_hour = TZ_USA_PST_H;   tz_min = TZ_USA_PST_M;   break;
	        case UAE:      tz_hour = TZ_UAE_H;       tz_min = TZ_UAE_M;       break;
	        default:       break;
	    }

	    Convert_UTC_To_TZ(&utc, &local, tz_hour, tz_min);
	    DWIN_SendFormatted(0x6E00, "%02d:%02d", local.Hours, local.Minutes);
	}
	break;


	case 5:
			if(PrimServer.ServerState == Ocpplinkup){
				Write_Data_On_Address(25,0x12CA);
			}
			else{
				Write_Data_On_Address(24,0x12CA);
			}
			//# Write data on Wifi Eth
			Write_Data_On_Address(16,0x12C4); //wifi
			Write_Data_On_Address(22,0x12C6); // eth

		break;

	case 6:
		ShowNetworkData();
		break;

	case 7:
		/*ChrgConfig.FreeVendMode =  ReadSw2State();*/
		if(!ChrgConfig.FreeVendMode){Write_Data_On_Address(7,0x3520);}
		else if(ChrgConfig.FreeVendMode == SoftFreevendMode){Write_Data_On_Address(8,0x3520);}
		else if(ChrgConfig.FreeVendMode){Write_Data_On_Address(8,0x3520);}
		break;


	default:
		MeterdataCnt = 0;
		break;
	}





    //# 6. Refreshing Every 60Sec Configuration Of Charger
	if(Counter60s == 1){
		Counter60s = 0;
		SendCount++;

		switch(SendCount){

		case 1:
		    Write_Data_On_Address(2, 0x6102);
            break;

    	default:
    		SendCount = 0;
    		break;
		}

	/*--------------------------------------------------------------------------------------------------------------------------------------------------------*/
		//# Single Time Transmit Stuff
		static _Bool Loopoff = 0;
		static uint8_t cntn = 0;
		if(!Loopoff){
			cntn++;
			switch(cntn){
			case 1:
			    //# 6. Set The Firmware Version
	            DWIN_SendFormatted(0x10C8,"Fv: %s", ChrgConfig.FirmVersion);
	            DWIN_SendFormatted(0x10C8,"Fv: %s", ChrgConfig.FirmVersion);

			    break;
			case 2:
				char formattedCPID[21];
				FormatCPID(formattedCPID, ChrgConfig.ChargePointID);
				DWIN_SendFormatted(0x69C0, "%s", formattedCPID);
	            DWIN_SendFormatted(0x69C0,"%s",  formattedCPID);
	            DWIN_SendFormatted(0x69C0,"%s",  formattedCPID);
	            break;
			default:
				Loopoff = 1;
				break;
			 }
		  }
	    }

}

/*--------------------------------------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------------------------------------*/


/* ================================
   DISPLAY INFO PAGE
================================ */

static void DisplayInfoPage(void)
{
    static uint32_t lastTick = 0;
    uint32_t now = HAL_GetTick();

    /* Run only every INFO_PAGE_PERIOD_MS */
    if ((now - lastTick) < INFO_PAGE_PERIOD_MS)
        return;

    lastTick = now;


    SetPageHMI(Infopge);
    Counter2++;
    switch (Counter2)
    {
        case 1: {
            uint16_t ol2 = calculate_temperature(TempProbe1);
            uint16_t ol1 = calculate_temperature(TempProbe4);
            DWIN_SendFormatted2(0x6B00, str_out_lug, ol1, ol2);
        } break;

        case 2: {
            uint16_t in2 = calculate_temperature(TempProbe2);
            uint16_t in1 = calculate_temperature(TempProbe3);
            DWIN_SendFormatted2(0x6B40, str_in_lug, in1, in2);
        } break;

        case 3: {
            uint16_t pl2 = calculate_temperature(EvTempProbe2);
            uint16_t pl1 = calculate_temperature(EvTempProbe1);
            DWIN_SendFormatted2(0x6880, str_plug_temp, pl1, pl2);
        } break;

        case 4:

        	break;
        case 5:
            DWIN_SendFormatted2(0x6C00, str_park_time, PdTime / 60);
            break;

        case 6:
            SHTC3_GetTempHumi(&temprature, &humidity);
            DWIN_SendFormatted2(0x68C0, str_sht_Humid, humidity);

            break;

        case 7:
            SHTC3_GetTempHumi(&temprature, &humidity);
            DWIN_SendFormatted2(0x6C80, str_sht_temp, temprature);
            break;

        case 8: {
            uint16_t mtemp = (EvStatus.Temperature * 9.0f / 5.0f) + 32.0f;
            DWIN_SendFormatted2(0x12A4, str_meter_temp, mtemp);
        } break;

        case 9:
            DWIN_SendFormatted2(0x6900, str_max_curr, CurrentAllocation_Lim);
            break;

        case 10:
        	break;

        case 11:
            DWIN_SendFormatted(0x6980, "%s", DoorSts ? str_lid_close : str_lid_open);
            break;

        case 12:
            DWIN_SendFormatted2(0x10C8, str_sess_kwh, EvStatus.SessionTkwh);
            break;

        case 13:
            DWIN_SendFormatted2(0x10E8, "%s", str_fw_ver);
            break;

        case 14:
        	if(PrimServer.ServerState == Ocpplinkup){
        	DWIN_SendFormatted2(0x3700, "%s", str_ocppup);
        	}
        	else{
            DWIN_SendFormatted2(0x3700, "%s", str_ocppdn);
        	}
        	break;

        case 15:
            if(WsOverEth){ DWIN_SendFormatted2(0x3740, "%s", str_gweth);}
            else if(WsOverWiFi){ DWIN_SendFormatted2(0x3740, "%s", str_gw_wifi);}
            else if(WsOverGSM){ DWIN_SendFormatted2(0x3740, "%s", str_gw_gsm);}
        	break;

        case 16:
			char formattedCPID[21];
			FormatCPID(formattedCPID, ChrgConfig.ChargePointID);
			DWIN_SendFormatted2(0x3780, "%s", formattedCPID);
        	break;

        case 17:
        	ShowNetworkData();
        	break;


        default:
            Counter2 = 0;
            break;
    }
}

/*--------------------------------------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------------------------------------*/

static void DisplayCardSts(void){

	switch(Chrg1State.RfidState){

	case cardexpire:
		SetPageHMI(Blinkpge);
		Write_Data_On_Address(11,0x2800);

		break;

	case cardblocked:
		SetPageHMI(Blinkpge);
		Write_Data_On_Address(11,0x2800);
		break;

	case cardauthfailed:
		SetPageHMI(Blinkpge);
		Write_Data_On_Address(11,0x2800);
		break;

	case cardinvelid:
		SetPageHMI(Blinkpge);
		Write_Data_On_Address(Invalidcardicon,0x2800);
		break;

	case cardauthpass:
		SetPageHMI(Blinkpge);
		Write_Data_On_Address(10,0x2800);
		authpass = 1;
		break;
	}
}

/*--------------------------------------------------------------------------------------------------------*/
/*--------------------------------------------------------------------------------------------------------*/
void SendDataTft(void){


	 ShowMeterData();

	/*--------------------------------------------------------------------------------------------------------*/
	_Bool CanshowAuthorizationPage =
			Chrg1State.rfiddisplayauthtime
			&& PrimServer.ServerState == Ocpplinkup
			&& Connector1.chargerstate != Faulted
			&& !Authpagetimeout && !Chrg1State.StopHmiProcess;
	/*--------------------------------------------------------------------------------------------------------*/
	_Bool CanShowPilotState = Connector1.chargerstate != Faulted
			                  && (ChrgConfig.Conn0Availability != RESET)
							  && (ChrgConfig.Conn1Availability != RESET)
							  && Pstate != 12 && !Chrg1State.StopHmiProcess;

	/*--------------------------------------------------------------------------------------------------------*/
     _Bool CanShowUnavailable = (ChrgConfig.Conn0Availability == RESET)
    		                   || (ChrgConfig.Conn1Availability == RESET) ||
							   ((Connector1.chargerstate == Faulted) && ( Connector1.falutcode == DOOR_OPEN_ALERT));
 	/*--------------------------------------------------------------------------------------------------------*/
     _Bool CanShowChargerDet = !Chrg1State.rfiddisplaytime
    		                && !Chrg1State.InfopageSet
			                && !Chrg1State.rfiddisplayauthtime
			                && !Authpagetimeout && !Chrg1State.StopHmiProcess;
  	/*--------------------------------------------------------------------------------------------------------*/
    _Bool CanShowInfoPage = Chrg1State.InfopageSet && !Chrg1State.StopHmiProcess;
   	/*--------------------------------------------------------------------------------------------------------*/
    _Bool CanShowCardSts = Chrg1State.rfiddisplaytime
    		               && !Chrg1State.rfiddisplayauthtime
    		               && Connector1.chargerstate != Faulted
						   && !Chrg1State.StopHmiProcess;
   	/*--------------------------------------------------------------------------------------------------------*/
    _Bool CanShowAuthTimeoutPage = Authpagetimeout
    		&& PrimServer.ServerState == Ocpplinkup
			&& !ChrgConfig.FreeVendMode
			&& !Chrg1State.StopHmiProcess;

	/*--------------------------------------------------------------------------------------------------------*/
	/*--------------------------------------------------------------------------------------------------------*/

	if(CountForTFT >= 1 && CanShowChargerDet){
		CountForTFT = 0;
		Counter60s ++;
		Counter1++;
        /*==================================================*/
 		DisplayChargerDet();
        /*=================================================*/
		DisplayFaultHandler();
        /*=================================================*/
        if(CanShowPilotState){ DisplayPilotHandler(); }
        /*=================================================*/
        else if(CanShowUnavailable){ DisplayUnavailable(); }
	}
   /*--------------------------------------------------------------------------------------------------------*/
	else if(CanShowInfoPage){ DisplayInfoPage(); }
	/*--------------------------------------------------------------------------------------------------------*/

	else if(CanshowAuthorizationPage){ SetPageHMI(12); }
	/*--------------------------------------------------------------------------------------------------------*/
	else if(CanShowCardSts){ DisplayCardSts();	}
	/*--------------------------------------------------------------------------------------------------------*/
	if(CanShowAuthTimeoutPage){
		SetPageHMI(Blinkpge);
		Write_Data_On_Address(24,0x2800);
	}
	/*--------------------------------------------------------------------------------------------------------*/
	/*--------------------------------------------------------------------------------------------------------*/


}

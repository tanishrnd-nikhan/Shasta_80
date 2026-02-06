/*
 * Adc.c
 *
 *  Created on: Oct 1, 2024
 *      Author: Ankit
 */


/*-----------------------------------------------------------------------------------------------------------------*/
/*-----------------------------------------------------------------------------------------------------------------*/
#include"main.h"
#include "Variable.h"
#include"ExtFlash.h"
#include"WebSocket.h"
#include"ChargState.h"
#include"SdCard.h"
#include"Dwin.h"
#include"OcppApi.h"
#include"Dwin.h"
#include"ChargeByte.h"

/*-----------------------------------------------------------------------------------------------------------------*/
/*-----------------------------------------------------------------------------------------------------------------*/
extern TIM_HandleTypeDef htim15;
extern TIM_HandleTypeDef htim12;
volatile uint16_t buzzTimer = 0;
volatile uint8_t buzzPlayCount = 1;

/*-----------------------------------------------------------------------------------------------------------------*/
/*-----------------------------------------------------------------------------------------------------------------*/
/*Interrupt Handling For Input Capture */
#define INPUT_PWM_TIM_CLK 96000000
PwmInput PilotFeedbackPwm; // Global variable to store PWM data

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim) {

	/* Check if the interrupt is for channel 1*/
    if(htim->Instance == TIM2 && htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1)  {

    uint32_t icValue = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
    if (icValue != 0) {
    // Capture the high time from channel 2
    uint32_t highTime = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_2);
    // Calculate duty cycle and frequency
    float PwmDuty = ((100) - (((float)highTime * 100) / icValue));
    PilotFeedbackPwm.dutyCycle = PwmDuty; // Cast to float for accurate division
    PilotFeedbackPwm.frequency = INPUT_PWM_TIM_CLK / icValue; // Assuming INPUT_PWM_TIM_CLK is defined
    } else {
    // Handle case where icValue is zero, if necessary
    /*PilotFeedbackPwm.dutyCycle = 0.0f; // Reset duty cycle to zero
    PilotFeedbackPwm.frequency = 0;     // Reset frequency to zero*/
      }
   }

	/* Check if the interrupt is for channel 1*/
    static uint32_t lastCapture3 = 0;
    static uint32_t cf = 0;
    if (htim->Instance == TIM3 && htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1)
    {
        uint32_t currentCapture = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
        uint32_t diffCapture;

        if (currentCapture >= lastCapture3)
            diffCapture = currentCapture - lastCapture3;
        else
            diffCapture = (0xFFFF - lastCapture3) + currentCapture + 1;

        lastCapture3 = currentCapture;

        if (diffCapture > 0){
            cf = (float)INPUT_PWM_TIM_CLK / diffCapture ;
            PilotFeedbackPwm.WtfFreq = cf / 2;
        }else{
            PilotFeedbackPwm.WtfFreq = 0;
        }
    }
}

/*-----------------------------------------------------------------------------------------------------------------*/
/*-----------------------------------------------------------------------------------------------------------------*/
/* PILOT AND ITS FEEDBACK PWM GENERATION  */
uint16_t CrrValue = 0;
uint8_t GeneratedDuty = 0;
void SetDutyPilot(uint16_t duty){

	 GeneratedDuty = duty/10;
	 TIM4->CCR1 = (duty * 24);
	 CrrValue = (duty * 24);
	 HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1);
}

/*
void SetDutyPilot(uint16_t duty)
{
    GeneratedDuty = duty / 10;
    CrrValue = duty * 24;
    TIM4->CCR1 = CrrValue;
}
*/


/*-----------------------------------------------------------------------------------------------------------------*/
/*-----------------------------------------------------------------------------------------------------------------*/
void HandlingTimerPwmIntrr(void){

	HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_1); // Start Interrupt Tim2 input PWM Capture Main channel
	HAL_TIM_IC_Start(&htim2, TIM_CHANNEL_2);    // Start Interrupt Tim2 Input PWM Capture Correspond Channel
	HAL_TIM_IC_Start_IT(&htim3, TIM_CHANNEL_1); // Start Interrupt Tim2 input PWM Capture Main channel
	HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1);   // Start PWM for EV

}

/*-----------------------------------------------------------------------------------------------------------------*/
/*-----------------------------------------------------------------------------------------------------------------*/
void set_time (uint8_t hr, uint8_t min, uint8_t sec)
{
	RTC_TimeTypeDef sTime = {0};
	sTime.Hours = hr;
	sTime.Minutes = min;
	sTime.Seconds = sec;
	sTime.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
	sTime.StoreOperation = RTC_STOREOPERATION_RESET;
	if (HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BIN) != HAL_OK)
	{
		Error_Handler();
	}
}

/*-----------------------------------------------------------------------------------------------------------------*/
/*-----------------------------------------------------------------------------------------------------------------*/
void set_date (uint8_t year, uint8_t month, uint8_t date)  // monday = 1
{
	RTC_DateTypeDef sDate = {0};
//	sDate.WeekDay = day;
	sDate.Month = month;
	sDate.Date = date;
	sDate.Year = year;
	if (HAL_RTC_SetDate(&hrtc, &sDate, RTC_FORMAT_BIN) != HAL_OK)
	{
		Error_Handler();
	}

	HAL_RTCEx_BKUPWrite(&hrtc, RTC_BKP_DR1, 0x2345);  // backup register
}

/*-----------------------------------------------------------------------------------------------------------------*/
/*-----------------------------------------------------------------------------------------------------------------*/
void get_time_date(char *time, char *date)
{
  RTC_DateTypeDef gDate;
  RTC_TimeTypeDef gTime;

  /* Get the RTC current Time */
  HAL_RTC_GetTime(&hrtc, &gTime, RTC_FORMAT_BIN);
  /* Get the RTC current Date */
  HAL_RTC_GetDate(&hrtc, &gDate, RTC_FORMAT_BIN);

  /* Display time Format: hh:mm:ss */
  sprintf((char*)time,"%02d:%02d:%02d",gTime.Hours, gTime.Minutes, gTime.Seconds);

  /* Display date Format: dd-mm-yyyy */
  sprintf((char*)date,"%02d-%02d-%2d",gDate.Date, gDate.Month, 2000 + gDate.Year);
}

/*-----------------------------------------------------------------------------------------------------------------*/
/*-----------------------------------------------------------------------------------------------------------------*/
void BuzzerPlay(void) {
    if (buzzPlayCount > 0) {
        buzzTimer++;

        // Turn on the buzzer for 500ms
        if (buzzTimer <= 350) {
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_9, GPIO_PIN_SET);  // Buzzer ON
        }
        // Turn off the buzzer for the next 350ms
        else if (buzzTimer > 350 && buzzTimer <= 700) {
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_9, GPIO_PIN_RESET);  // Buzzer OFF
        }
        // Reset the timer and decrement the play count after 700ms (1 second)
        else if (buzzTimer > 700) {
            buzzTimer = 0;       // Reset the timer after 1 second
            buzzPlayCount--;     // Decrease the play count
        }
    }
}

void PlayBuzzer(uint8_t count) {

    buzzPlayCount = count;  // Set the play count
    buzzTimer = 0;          // Initialize timer to 0

}


/*-----------------------------------------------------------------------------------------------------------------*/
/*-----------------------------------------------------------------------------------------------------------------*/
float ReadPowerUsed(void)
{
    uint8_t buffer[4];
    float value = 0.0f;

    ExtfRead(buffer, powerUsedCntAddr1, sizeof(float));
    memcpy(&value, buffer, sizeof(float));
    uint8_t ff_pattern[sizeof(float)];
    memset(ff_pattern, 0xFF, sizeof(float));
    if (memcmp(buffer, ff_pattern, sizeof(float)) == 0) {

    	if(!ExtfErase(0x20, powerUsedCntAddr1))
        {
            printf("Erase failed at 0x%lX\r\n", (unsigned long)powerUsedCntAddr1);
        }
     }else{
    	 return value;
     }

    ExtfRead(buffer, powerUsedCntAddr2, sizeof(float));
    memcpy(&value, buffer, sizeof(float));
    uint8_t ff_pattern2[sizeof(float)];
    memset(ff_pattern2, 0xFF, sizeof(float));
    if (memcmp(buffer, ff_pattern2, sizeof(float)) == 0) {

    	if(!ExtfErase(0x20, powerUsedCntAddr2))
        {
            printf("Erase failed at 0x%lX\r\n", (unsigned long)powerUsedCntAddr2);
        }

    }else{
    	return value;
    }

    return 0;
}
/*-----------------------------------------------------------------------------------------------------------------*/
/*-----------------------------------------------------------------------------------------------------------------*/
#define UsedRtSw 1
#define UsedDipSw 0
#define HardFreevendModeUse 0

uint8_t ReadSw2State(void){

	static uint8_t state = 0;
#if UsedRtSw

	if(HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_7) == GPIO_PIN_RESET){
		state |= 0x01;
	}
	if(HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_8) == GPIO_PIN_RESET){
		state |= 0x02;
	}
	if(HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_9) == GPIO_PIN_RESET){
		state |= 0x04;
	}

	return state;

#endif

#if UsedDipSw
	if(HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_8) == GPIO_PIN_RESET){
		state = 1;
	}else{
		state = 2;
	}
#endif

/*if(HardFreevendModeUse){
	if(state == 1){ ChrgConfig.FreeVendMode = 1;}
	if(state == 2){ ChrgConfig.FreeVendMode = 0;}
}
else{
	if(state == 1){ ChrgConfig.FreeVendMode = 0;}
	if(state == 2){ ChrgConfig.FreeVendMode = 0;}
	return ChrgConfig.FreeVendMode;
    }
    */
}


/*-----------------------------------------------------------------------------------------------------------------*/
/*-----------------------------------------------------------------------------------------------------------------*/
void ConfigurationSetup(void)
{
    printf("\r\n<-------- BLINK EV CHARGER SHASTA 80 ------------->\r\n");

    /*--------------------------------------------------------*/
    /*--------------------------------------------------------*/
    /* Reset & Basic Bring-up */
    ResetEsp32();
    HAL_Delay(500);
	RestartHMI();
	HAL_Delay(500);
	GSMJumpStart();
	HAL_Delay(500);

	//# Initialize Display
    /*--------------------------------------------------------*/
    /*--------------------------------------------------------*/
    /* Display Init Animation */
    for (uint16_t i = 0; i <= 100; i++)
    {
        Write_Data_On_Address(i, 0x1202);
        HAL_Delay(25);

        if (i == 0)   // send text only once
        {
            DWIN_SendFormatted2(0x3400, "%s", str_fw_ver);
            DWIN_SendFormatted2(0x3440, "%s", Hardware_Version);
        }
    }

    /*--------------------------------------------------------*/
    /*--------------------------------------------------------*/
    printf("Main Firmware Version -- %s\n\r",str_fw_ver);
    printf("Wifi Firmware Version -- %s\r\n",WiFi_Firm_Ver);
    printf("Hardware Version -- %s\n\r",Hardware_Version);
    printf("Rfid Firmware Version -- %s\r\n",Rfid_Firm_Version);

    /*--------------------------------------------------------*/
	ChargeByteInit();                   //# Init ChargeByte
    /*--------------------------------------------------------*/
    HandlingTimerPwmIntrr();           //# Timer interrupt is used for the measurement of frequency and duty cycle of input PWM
    /*--------------------------------------------------------*/
    SetDutyPilot(DUTY_PILOT);          //# Initial PWM Duty 100%
    /*--------------------------------------------------------*/
	AD9153Init();                      //# Initial Setup for the Metering` AD9153
    /*--------------------------------------------------------*/
	InitlizeFlash();                   //# Initialize Flash and Check Communication
    /*--------------------------------------------------------*/
	ReadFlashData();                   //# Read Flash Data
    /*--------------------------------------------------------*/
	InitlizeWebSockets();              //# Initialize Web Socket and Creation of WebSocket
    /*--------------------------------------------------------*/
	InitilizeChargerState();           //# Initialize Charger and Charging State
    /*--------------------------------------------------------*/
	/*initSD();*/                      //# Initialize SdCard & it's Data
    /*--------------------------------------------------------*/
	Init_EEPROM();                     //# Initialize EEPROM & it's Data
    /*--------------------------------------------------------*/
	InitilizeBcdSwitchState();
    /*--------------------------------------------------------*/
	SetPageHMI(waitPluginpge);         //# Set Main page
    /*--------------------------------------------------------*/
	printf("<---- Initialization OK ---->\r\n");
    /*--------------------------------------------------------*/
    switch(PrimWebSock.OcppPrt)	{
    case Ocpp16: 	    printf("<---- EV_MST_BOARD Pri WebSock OCPP Version  : [1.6] ---->\r\n"); 		break;
    case Ocpp201: 	printf("<---- EV_MST_BOARD Pri WebSock OCPP Version  : [2.0.1] ---->\r\n"); 	break;
    default: 			printf("<---- EV_MST_BOARD Pri WebSock OCPP Version  : ERROR ---->\r\n");
    }

    /*--------------------------------------------------------*/
    /*--------------------------------------------------------*/
    switch(SecWebSock.OcppPrt)	{
    case Ocpp16: 	printf("<---- EV_MST_BOARD Sec WebSock OCPP Version  : [1.6] ---->\r\n"); 		break;
    case Ocpp201:   printf("<---- EV_MST_BOARD Sec WebSock OCPP Version  : [2.0.1] ---->\r\n"); 	break;
    default: 		printf("<---- EV_MST_BOARD Sec WebSock OCPP Version  : ERROR ---->\r\n");
    }

    /*--------------------------------------------------------*/
    /*--------------------------------------------------------*/
	//# Timer Interrupt For 1MS
    HAL_TIM_Base_Start_IT(&htim15);

    /*--------------------------------------------------------*/
    /*--------------------------------------------------------*/
    //# WatchDog Refresh
    WatchDogRefresh();

    /*--------------------------------------------------------*/
    /*--------------------------------------------------------*/
    //# Total Power in Kwh
    EvStatus.TotalpowerConsume = ReadPowerUsed();
    printf("Total Power Used : %4f \n\r", EvStatus.TotalpowerConsume);

    /*--------------------------------------------------------*/
    /*--------------------------------------------------------*/

    //# Total Power in Wh
    EvStatus.TotalPowerConsumeWh = EvStatus.TotalpowerConsume*10000;
    HAL_Delay(500);

    /*--------------------------------------------------------*/
    /*--------------------------------------------------------*/
    Chrg1State.rfiddisplaytime = RESET;
    Chrg1State.rfiddisplayauthtime = RESET;
    Chrg1State.RfidState = RfidStateidle;
    Chrg1State.CardSensed = RESET;
    Chrg1State.StopHmiProcess = RESET;

    /*--------------------------------------------------------*/
    /*--------------------------------------------------------*/
    uint8_t ReadSWsts = ReadSw2State();
    if(ReadSWsts == 3){ Chrg1State.InfopageSet = SET; }
    else{Chrg1State.InfopageSet = RESET;}

    /*--------------------------------------------------------*/
    /*--------------------------------------------------------*/


    /* uint8_t ReadSWst = ReadSw2State();
    if(ReadSWst == 2){ ChrgConfig.FreeVendMode = 1; }
    else{ ChrgConfig.FreeVendMode = 0; }*/

    /*--------------------------------------------------------*/
    /*--------------------------------------------------------*/

    //# If there is any ongoing TXN send stop TXN First
    if(EEPROMConfiguration.TxnId_ra){
    	if(!ChrgConfig.FreeVendMode){
    	Conn1OcppSes.OcppFlags |= StopTransFlag;
    	Conn1OcppSes.transactionId = EEPROMConfiguration.TxnId_ra;
    	Conn1OcppSes.StopReason = PowerLoss;
        }
    	else{
        	Conn1OcppSes.OcppFlags |= StopTransFlag;
        	Conn1OcppSes.transactionId = EEPROMConfiguration.TxnId_ra;
        	Conn1OcppSes.StopReason = PowerLoss;
        	Chrg1State.ConnHFMState = HfStopTrans;
    	}
}

    /*--------------------------------------------------------*/
    /*--------------------------------------------------------*/

    //# If Last State Is Unavailable Send or set to Unavailable
    if(ChrgConfig.Conn0Availability == RESET){
    	Connector1.chargerstate = Unavailable;
    	ChrgNState.chargerstate = Unavailable;
    	Chrg1State.chargerstate = Unavailable;

    }

    /*--------------------------------------------------------*/
    /*--------------------------------------------------------*/

}

/*-----------------------------------------------------------------------------------------------------------------*/
/*-----------------------------------------------------------------------------------------------------------------*/


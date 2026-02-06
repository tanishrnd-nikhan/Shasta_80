/*
 * Variable.h
 *
 *  Created on: Oct 3, 2024
 *      Author: Administrator
 */

#ifndef VARIABLE_H_
#define VARIABLE_H_

#include"stdio.h"
#include"main.h"




extern ADC_HandleTypeDef hadc1;
extern ADC_HandleTypeDef hadc3;
extern TIM_HandleTypeDef htim5;
extern TIM_HandleTypeDef htim2;
extern RTC_HandleTypeDef hrtc;
extern TIM_HandleTypeDef htim4;
extern SPI_HandleTypeDef hspi4;
extern UART_HandleTypeDef huart1;


//#define DUTY_PILOT 1200 // Value used for 50% duty PWM
#define WATCHDOG_ENABLE   1  // 1->ENABLE 0->DISABLE



/* Variable used For PWM Generation and PWM Sensing */
typedef struct {
    uint32_t frequency;    // Frequency of the PWM signal
    float dutyCycle;       // Duty cycle percentage
    uint32_t WtfFreq;

} PwmInput;

extern PwmInput PilotFeedbackPwm;



/*<----------- Variable To Store The ADC Value ----------->*/

#define NumOfConversionAdc1 9
extern uint16_t Adc1dataConverted[NumOfConversionAdc1];

extern uint16_t GroundFaultAdc;
extern uint16_t TempProbe1;
extern uint16_t TempProbe2;
extern uint16_t TempProbe3;
extern uint16_t TempProbe4;
extern uint16_t EvTempProbe1;
extern uint16_t EvTempProbe2;
extern uint16_t EvPlugPP;
extern uint8_t Preparing_Flag;



extern uint16_t PlugIn_Ch1_TimeOut;

/*<------------------------------------------------------->*/




/*<----------------------- Macros --------------------------->*/

#define LOWVOLTAGE_LIM1      167
#define LOWVOLTAGE_LIM2      150
#define HIGHVOLTAGE_LIM1     277
#define HIGHVOLTAGE_LIM2     290
#define PROBE_HIGHTEMP_LIM   210 /*120 Dc*/
#define FINISHING_TIM_MS     26000
#define COUNT_TO_WAIT        500000
#define NO_OF_SAMPLES        10000
#define OVERCURRENT_LIM      81
#define WIRELOST_MINCNT      123500
#define WIRELOST_MAXXCNT     129000
#define OpenDoorfaultEn      1
/*<------------------------------------------------------->*/


#define MEASURE_WINDOW_MS 1000   // 1 second window
#define INPUT_PIN_STATE   (HAL_GPIO_ReadPin(GPIOG, GPIO_PIN_15))  // your GPIO pin



void Counters(void);
void FaultHandler(void);
void InitChargerMode(void);
_Bool StuckChannelTest(void);
uint8_t ReadSw2State(void);
uint8_t CheckWireStatus(void);
uint8_t CheckWireStatus(void);
uint8_t ReadPilotState(void);






extern uint16_t CounterMeterData;

/*Variables To Store the RFID TAG Data */
#define U1BuffSize  150  // RFID UART buffer size
extern uint8_t U1Buff[U1BuffSize];  /* Buffer To Store The Data OF RFID TAG*/
extern uint8_t Pstate;


/* Function & it's Prototypes */
void Uart1ISRSetup(void);
void Adc_Start(void);                                           /* To Start ADC1 And ADC3 */
void AD9153Init(void);                                          /* Starting Metering */
void HandlingTimerPwmIntrr(void);                               /* Handling Timer interrupt */
void get_time_date(char *time, char *date);                     /* to get real time & date */
void set_date (uint8_t year, uint8_t month, uint8_t date);      /* to set date and month and year */
void set_time (uint8_t hr, uint8_t min, uint8_t sec);           /* to set time */
void InitlizeFlash(void);                                       /* To Configure The ExtFlash*/
void Init_EEPROM(void);                                         /* Configure EEPROM */
uint8_t Read_IMEI(void);                                        /* Read the module and SIM identification */
void GSM_Task(void);                                            /* GSM & Communication Task*/
void RfidCom(void);
void PlayBuzzer(uint8_t count);
void BuzzerPlay(void);
void Ocpp_COM_Task(void);
void ChargerStatusCheckTask(void);
void HandleWifiCmd(void);

/***** HMI DWIN Function & it's Prototypes  *********/
void restartHMI(void);
void SetPageHMI(uint16_t pageAddr);
void SendCurrentValue(uint16_t address, uint32_t data);
void SendVoltageValue(uint16_t address, uint32_t data);
void SendDataTft(void);


/************* Metering Function & Prototypes *************/

void ReadEnergyData(void);
void doAutoCalibration(void);
void CheckWireTheftFault(void);
void NFC_RfidInit(void);
uint8_t CheckPlugStatusForIdTag(uint8_t conn);



/*************** Function & Prototypes For RFID ***********/

#endif /* VARIABLE_H_ */

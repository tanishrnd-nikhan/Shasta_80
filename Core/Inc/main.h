/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32h7xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
//
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "Variable.h"

#include "ChargState.h"
#include "OcppApi.h"
#include "ExtFlash.h"
#include "ChargerData.h"
#include "LocalAuthList.h"
#include "EEPROM.h"
//#include "ChargerData.h"
#include "Gsm.h"
#include <time.h>
#include "Daignostic.h"
#include "ChargingProfile.h"
#include "WiFi_Handler.h"
#include"ctype.h"


/*==================================================================================*/
/*==================================================================================*/

#define FirmwareVersion	"SHA80FV01_E8" // ${ProjName}
#define HardwareVersion	"NC231021_04_V1.5" // ${Hardware Version}
#define ConfigVersion	0x28900279   // 0x201007
#define MAXXCURRENTLIM 48


/* USER CODE END Includes */




/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

extern UART_HandleTypeDef huart3;
extern RTC_TimeTypeDef Time;
extern RTC_DateTypeDef Date;  // Use Date for date, not RTC_TimeTypeDef
void set_address(unsigned int address, unsigned char length);
void SystemClock_Config(void);
void PeriphCommonClock_Config(void);
_Bool WireTheftFaultStatus(void);
extern _Bool CheckWireStsFlag;



/*-------------------------------*/
// Data Structure to store Meter values

typedef struct{

	uint8_t MeterStatus;

	uint32_t Temperature;
	float RMSvoltage;
	float RMScurrent;
	uint32_t voltage_calib_constant; // 4B
	uint32_t current_calib_constant; // 4B

	float MeterCurrent;
	float MeterVoltage;

	float Meterpowerfactor;
	float PowerFactorvalue;
	float RealTimePowerPower;
	float totalKwh;
    float SessionPowerConsumption;
    float SessionTkwh;
    float TotalpowerConsume;
    float meterconsume;
    float PowervalInWatt;
    unsigned long TotalPowerConsumeWh;


}Metervalue;

extern Metervalue EvStatus;

typedef enum{

	stsMeterIdle = 3,
	stsMeterStart,
	stsMeterSuspend,
	stsMeterStop

}metersts;
/*-------------------------------*/

/*-----------Macros--------*/


#define RelayOn             HAL_GPIO_WritePin(GPIOE,GPIO_PIN_13,GPIO_PIN_SET)
#define RelayOff            HAL_GPIO_WritePin(GPIOE,GPIO_PIN_13,GPIO_PIN_RESET)

#define DEBUGMODE         1  // 1-> Debug mode on, 0-> Debug mode off
#define Ocppdebug         1  // Ocppdebug print enable / disable      // todo
#define WATCHDOG_ENABLE   1  // 1->ENABLE 0->DISABLE
#define LCD_ENABLE        0  //

extern const char *str_fw_ver;
extern const char *Rfid_Firm_Version;
extern const char *Hardware_Version;
extern const char *WiFi_Firm_Ver;


#define RelayHigh     (GPIOE->IDR & GPIO_PIN_13)

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/*<-------- Function & Prototypes ------------->*/

void SetRtcDateTime(char *TimeStr);
int __io_putchar(int ch);
void WatchDogRefresh(void);
void ConfigurationSetup(void);
void PlayBuzzer(uint8_t count);
void AppInterrupt(void);
void LedBlink(void);

void Write_Data_On_Address(uint32_t Data, uint32_t Address);

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */


//#define EEPROMConfigVersion	0x01
extern uint8_t CountForWireTheftcheck;
extern uint16_t CounterAvg;
extern uint8_t CurrentAllocation_Lim;
extern uint8_t ChargerCurrentLim;
extern _Bool WsOverEth, WsOverWiFi, WsOverGSM;
extern _Bool DoorSts ;


extern uint32_t PdTime;
extern uint32_t CdTime;
extern _Bool PdTimeSet;


/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define FLASHCS_Pin GPIO_PIN_4
#define FLASHCS_GPIO_Port GPIOE
#define BCD_1_Pin GPIO_PIN_0
#define BCD_1_GPIO_Port GPIOF
#define BCD_2_Pin GPIO_PIN_1
#define BCD_2_GPIO_Port GPIOF
#define BCD_4_Pin GPIO_PIN_2
#define BCD_4_GPIO_Port GPIOF
#define DOOR_OPEN_Pin GPIO_PIN_3
#define DOOR_OPEN_GPIO_Port GPIOF
#define RESET_ADI_Pin GPIO_PIN_5
#define RESET_ADI_GPIO_Port GPIOF
#define CS_ADI_Pin GPIO_PIN_6
#define CS_ADI_GPIO_Port GPIOF
#define NTC3_Pin GPIO_PIN_0
#define NTC3_GPIO_Port GPIOC
#define EV_PLUG_NTC1_Pin GPIO_PIN_0
#define EV_PLUG_NTC1_GPIO_Port GPIOA
#define NTC4_Pin GPIO_PIN_3
#define NTC4_GPIO_Port GPIOA
#define PILOT_FB_ADC_Pin GPIO_PIN_4
#define PILOT_FB_ADC_GPIO_Port GPIOA
#define PILOT_PWM_IN_Pin GPIO_PIN_5
#define PILOT_PWM_IN_GPIO_Port GPIOA
#define EV_PLUG_NTC2_Pin GPIO_PIN_6
#define EV_PLUG_NTC2_GPIO_Port GPIOA
#define GFI_ADC_Pin GPIO_PIN_0
#define GFI_ADC_GPIO_Port GPIOB
#define EV_PLUG_PP_Pin GPIO_PIN_1
#define EV_PLUG_PP_GPIO_Port GPIOB
#define NTC1_Pin GPIO_PIN_11
#define NTC1_GPIO_Port GPIOF
#define NTC2_Pin GPIO_PIN_12
#define NTC2_GPIO_Port GPIOF
#define GFCI_POWER_EN_Pin GPIO_PIN_15
#define GFCI_POWER_EN_GPIO_Port GPIOF
#define LED1_Pin GPIO_PIN_0
#define LED1_GPIO_Port GPIOG
#define LED2_Pin GPIO_PIN_1
#define LED2_GPIO_Port GPIOG
#define AUTH_SW1_Pin GPIO_PIN_7
#define AUTH_SW1_GPIO_Port GPIOE
#define AUTH_SW2_Pin GPIO_PIN_8
#define AUTH_SW2_GPIO_Port GPIOE
#define AUTH_SW3_Pin GPIO_PIN_9
#define AUTH_SW3_GPIO_Port GPIOE
#define AUTH_SW4_Pin GPIO_PIN_10
#define AUTH_SW4_GPIO_Port GPIOE
#define CTRL_STS_Pin GPIO_PIN_12
#define CTRL_STS_GPIO_Port GPIOE
#define CTRL_ON_Pin GPIO_PIN_13
#define CTRL_ON_GPIO_Port GPIOE
#define STUCK_CH1_Pin GPIO_PIN_14
#define STUCK_CH1_GPIO_Port GPIOE
#define STUCK_CH2_Pin GPIO_PIN_15
#define STUCK_CH2_GPIO_Port GPIOE
#define TFT_TX_Pin GPIO_PIN_8
#define TFT_TX_GPIO_Port GPIOD
#define TFT_RX_Pin GPIO_PIN_9
#define TFT_RX_GPIO_Port GPIOD
#define WELD_EN1_Pin GPIO_PIN_11
#define WELD_EN1_GPIO_Port GPIOD
#define GFCI_CHK_1_Pin GPIO_PIN_13
#define GFCI_CHK_1_GPIO_Port GPIOD
#define GroundFault_Deduct_Pin GPIO_PIN_14
#define GroundFault_Deduct_GPIO_Port GPIOD
#define LED3_Pin GPIO_PIN_2
#define LED3_GPIO_Port GPIOG
#define LED4_Pin GPIO_PIN_3
#define LED4_GPIO_Port GPIOG
#define LED5_Pin GPIO_PIN_4
#define LED5_GPIO_Port GPIOG
#define LED6_Pin GPIO_PIN_5
#define LED6_GPIO_Port GPIOG
#define LED7_Pin GPIO_PIN_6
#define LED7_GPIO_Port GPIOG
#define ESP_RESET_Pin GPIO_PIN_7
#define ESP_RESET_GPIO_Port GPIOG
#define GP_KEY_Pin GPIO_PIN_8
#define GP_KEY_GPIO_Port GPIOA
#define GSM_LED_Pin GPIO_PIN_3
#define GSM_LED_GPIO_Port GPIOD
#define GSM_RESET_Pin GPIO_PIN_4
#define GSM_RESET_GPIO_Port GPIOD
#define GSM_STATUS_Pin GPIO_PIN_7
#define GSM_STATUS_GPIO_Port GPIOD
#define RS485_DE_Pin GPIO_PIN_10
#define RS485_DE_GPIO_Port GPIOG
#define WireTheft_Signal_Pin GPIO_PIN_15
#define WireTheft_Signal_GPIO_Port GPIOG
#define WireTheft_Signal_EXTI_IRQn EXTI15_10_IRQn
#define WIRE_THEFT_EN_Pin GPIO_PIN_5
#define WIRE_THEFT_EN_GPIO_Port GPIOB
#define RFID_TX_Pin GPIO_PIN_6
#define RFID_TX_GPIO_Port GPIOB
#define RFID_RX_Pin GPIO_PIN_7
#define RFID_RX_GPIO_Port GPIOB
#define Buzzer_Pin GPIO_PIN_9
#define Buzzer_GPIO_Port GPIOB
#define RS232_RX_Pin GPIO_PIN_0
#define RS232_RX_GPIO_Port GPIOE
#define RS232_TX_Pin GPIO_PIN_1
#define RS232_TX_GPIO_Port GPIOE

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */

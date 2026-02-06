/*
 * ChargerData.h
 *
 *  Created on: Dec 9, 2024
 *      Author: Administrator
 */

#ifndef INC_CHARGERDATA_H_
#define INC_CHARGERDATA_H_


#include"main.h"
#include"time.h"



/*<----- Macros--------->*/
#define NextRFIDReadDelay       10      /*Next RFID read delay in seconds*/


/*<--------------------------------------------------->*/

extern uint8_t HardFreeVend;


/*<----------------------Enumeration------------------>*/

enum
{
	Read = 4, Write = 6,
	HardFreeVendMode = 1, SoftFreeVendMode
};


/*<--------------------Data Structure------------------->*/

typedef struct
{
    uint8_t     chrgerid;               // 1B Charger ID
    uint8_t     connectorid;            // 1B Connector ID
    uint8_t     chargerstate;           // 1B State of charger
    uint8_t     falutcode;              // 1B Fault code

    uint8_t     pilot_pwm;              // 1B Pilot PWM value
    uint8_t     switch_state;           // 1B On-board switch state each bit represent one switch
    uint8_t     fault_count;            // 1B Fault count value, if it is 3 then no recovery
    uint8_t     current;            	// 1B Amp  // u8_d1

//    uint8_t     u8_d2;              	// 1B
//    uint8_t     u8_d3;           		// 1B
//    uint8_t     u8_d4;            	// 1B
//    uint8_t     u8_d5;            	// 1B

    uint8_t     fv[6];                  // 6B  Agent board firmware version
//    uint16_t    u16_d6;            		// 2B
//    uint16_t    u16_d7;            		// 2B
//    uint16_t    u16_d8;            		// 2B
    uint16_t    pilot_fb_voltage;       // 2B Feedback voltage of Pilot signal measured on ADC

    float       ACvoltage;              // 4B AC voltage in Voltage
    float       ACcurrent;              // 4B AC Current value in amps
    float       metertemperature;       // 4B AD chip Temperature
    float       ntctemperature;         // 4B Chip Temperature

    float       boardtemperature;       // 4B Board temperature measured with on board NTC
    uint32_t    voltage_calib_constant; // 4B
    uint32_t    current_calib_constant; // 4B
    float       float_d1;               // 4B

    uint32_t    charging_session_id;    // 4B Charging session ID
    double       meterdata;              // 4B Instantaneous kWh value
//    uint32_t    u32_d9;    			// 4B
    uint32_t    u32_d10;    			// 4B
    //uint32_t    u32_d11;    			// 4B

    uint16_t Tftwait;

} Chrgerinfo;

#define 	ChrgerinfoSize 	64
extern Chrgerinfo Connector1;
extern uint8_t RS485PacketCounter, RFID1PacketCounter, RFID2PacketCounter, RFID1_Status, RFID2_Status;


/*<------------------------------------------------------------------------------------------------->*/
/*<------------------------------------------------------------------------------------------------->*/
/*---------------------------------------------------------------------------------------------------------*/
//typedef struct
//{
//	uint8_t CalibrationKeyDetectionCount;
//	uint8_t M1_CalibrationCount;
//	uint8_t M2_CalibrationCount;
//
//	uint8_t EEPROMConfVern;   // Version
//	uint8_t Dummy_2;   // Default messages interval
//	uint8_t P_OCPP_Ver;           // OCPP_Version
//	uint8_t S_OCPP_Ver;
//	uint8_t Dummy_3;           // OCPP_Version
//	uint8_t Dummy_4;
//	uint8_t Dummy_5;
//	uint8_t CH1CurrentLimit;    //Ch_1 current limit
//	uint8_t Dummy_7;
//	TypeDefFlagReg FlagReg;           // All Flags
//
//	uint8_t GSMAcknowledgeTimeout;   // GSM Module OCPP messages Acknowledge Timeout
//
//	uint16_t Costing;  // Price
//	uint16_t Dummy_11;   //
//	uint16_t ResetCount; // Reset Counter
//	uint16_t FaultCount; // Fault Counter
//	uint16_t RebootCount; // Reboot Counter
//	uint16_t FirmwareUpdateCount; // Firmware Update Counter
//
//	uint32_t Dummy_16;  // Total meter value
//	uint32_t Dummy_17;
//	uint32_t Dummy_18;
//
//	float Dummy_19;  // Meter 1 Calibration Value
//	float Dummy_20;  // Meter 2 Calibration Value
//	float Dummy_21;
//
//	float M1_TMV;  // Meter 1 Total meter value in kWh
//	float M2_TMV;  // Meter 2 Total meter value in kWh
//
//	uint16_t DefaultInterval;
//
//} TypeDefEEPROMConfig;   // Total  48 bytes
//
///*---------------------------------------------------------------------------------------------------------*/
//extern TypeDefEEPROMConfig EEPROMConfiguration, LocalEEPROMConfiguration;

/* Interrupt Handling For PWM Generation 50% Duty and 1KZ FREQ */
#define DUTY_PILOT 1000
extern TIM_HandleTypeDef htim3;

enum
{
    GetDataCon1 = 1 , StartChrgCon1, SetPWMLvl1, StopChargCon1, Disp1Msg, SetMeterCL1,
    GetDataCon2 = 81, StartChrgCon2, SetPWMLvl2, StopChargCon2, Disp2Msg, SetMeterCL2,
	SysInfo = 230, SysInfoMSG2, ChInfoAvailability, QRCode,
	SysHardReset = 240
};

extern _Bool WireStatus;
enum{
	NotPresent = 0,
	Present =! NotPresent
};


/*Function & Prototypes*/
void LedBlink(void);
uint8_t HardSoftResetFlagCheckFunction(void);
uint8_t FirmwareStatusUpdateAndReset(time_t realtime);
uint8_t CheckConnectorState(void);
uint8_t StateCheck(void);


/***** Enumeration ******/
typedef enum {
    READ_ID            = 0xEFC8,
    SOFT_RESET         = 0x805D,
    SLEEP              = 0xB098,
    WAKEUP             = 0x3517,
    MEAS_T_RH_CLOCKSTR = 0x7CA2
} etCommand;

/**************************************** SHTC3 Configuration & Reading ******************************************/
extern I2C_HandleTypeDef hi2c2;

/***** Macro's ******/
#define SHTC3_I2C_ADDRESS       (0x70 << 1)
#define CRC_POLYNOMIAL          0x31

/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
uint8_t SetCurrentLimitToTheAgentBoard(void);

uint8_t ClearTxDefProfile(TypedefProfileInfo * profile);
float GetCurrentLimit(float val,uint8_t type);
float CurrentLookUpTable(float val);
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
void Conn0ProfileScheduler(void);
void Conn1ProfileScheduler(void);
void Conn2ProfileScheduler(void);
void ChargePointMaxProfileScheduler(void);
void SetCurrentLimitToTheAgentBoardScheduler(void);
void ClearTxProfileOfCH_1(void);
void ClearTxProfileOfCH_2(void);



void CollectTempSamples(void);
void HandlingFaults(void);
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/



#endif /* INC_CHARGERDATA_H_ */

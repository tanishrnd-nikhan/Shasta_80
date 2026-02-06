/*
 * ChargingProfile.h
 *
 *  Created on: Mar 30, 2023
 *      Author: Admin
 */

#ifndef INC_CHARGINGPROFILE_H_
#define INC_CHARGINGPROFILE_H_
/*---------------------------------------------------------------------------------------------------------*/
#define MAX_LIMIT         40      // MAX CURRENT LIMIT 160 Amp
#define CONN1_MAX_LIMIT   40        // MAX CURRENT LIMIT 80 Amp
#define CONN2_MAX_LIMIT   40        // MAX CURRENT LIMIT 80 Amp
/*---------------------------------------------------------------------------------------------------------*/
enum
{
	CPMaxPro = 0, TxDefProGun0, TxDefProGun1, TxDefProGun2, Chang_PWM, TxProGun1, TxProGun2
};
/*---------------------------------------------------------------------------------------------------------*/
typedef struct
{
	uint8_t ActiveProfile;
	uint8_t ActiveProfileStatus;

	uint32_t ProfileDuration;

}TypedefProfileStatus;

typedef struct
{
	uint8_t CPMPro_Flag;
	uint8_t TxDeProConn0_Flag;
	uint8_t TxDeProConn1_Flag;
	uint8_t TxDeProConn2_Flag;
	uint8_t TxProConn1_Flag;
	uint8_t TxProConn2_Flag;

}TypedefProfileFlags;

typedef struct
{
	uint8_t CPMPTimerFlag;
	uint8_t TxDPConn0TimerFlag;
	uint8_t TxDPConn1TimerFlag;
	uint8_t TxDPConn2TimerFlag;
	uint8_t TxPConn1TimerFlag;
	uint8_t TxPConn2TimerFlag;

}TypedefProfileTimerFlags;

/*---------------------------------------------------------------------------------------------------------*/
extern TypedefProfileStatus Txdefaultprofilecon1, Txdefaultprofilecon2, TxprofileCon1, TxprofileCon2;
extern TypedefProfileFlags ProfileFlag;

/*---------------------------------------------------------------------------------------------------------*/
extern uint8_t CPRunningProfile;
extern uint8_t Con1RunningProfile;
extern uint8_t Con2RunningProfile;
extern uint8_t Gun1TxProfile;
extern uint8_t Gun2TxProfile;
extern float Conn1MaxLimit, Conn2MaxLimit, Conn2Limit;

extern float L_Power, CPMaxLimit;

//extern uint32_t CH1TxProfileStartPeriodTimer,CH2TxProfileStartPeriodTimer;
/*---------------------------------------------------------------------------------------------------------*/
//void ProfileScheduler(void);                // Charger Profile Scheduler Function
void ProfileSchedulerTask(void);

void ChargePointMaxProfileScheduler(void);
void TxDefaultProfileScheduler(void);
void TxProfileScheduler(void);

/*---------------------------------------------------------------------------------------------------------*/
uint8_t GetChargePointMaxProfile(char * jsonstr);    // Get Charge Point Max Profile Function

uint8_t GetConn0TxDefaultProfile(char * jsonstr);
uint8_t GetConn1TxDefProfile(char * jsonstr);    // Get Transaction Default Profile Function for Connector One
uint8_t GetConn2TxDefProfile(char * jsonstr);    // Get Transaction Default Profile Function for Connector Two

uint8_t GetConn1TxProfile(char * jsonstr);  // Get Transaction Profile Function for Connector One
uint8_t GetConn2TxProfile(char * jsonstr);  // Get Transaction Profile Function for Connector Two

uint8_t ClearChargePointMaxProfile(char * jsonstr);  // Clear charge point max profile
uint8_t ClearTxDefaultProfile(char * jsonstr);       // Clear transaction default profile
uint8_t ClearTxProfile(char * jsonstr);              // Clear transaction profile
void ClearBothTransactionProfile(void);
void ParseClearProfileMessage(char *jsonstr, WebSock * wsPack);
/*---------------------------------------------------------------------------------------------------------*/

#endif /* INC_CHARGINGPROFILE_H_ */

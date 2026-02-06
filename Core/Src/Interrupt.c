 /*
 * Interrupt.c
 *
 *  Created on: Jan 21, 2025
 *      Author: Ankit
 */


#include"main.h"

#include "Variable.h"
#include"ChargState.h"
#include"OcppApi.h"
#include"ExtFlash.h"
#include"ChargerData.h"
#include"LocalAuthList.h"
#include"EEPROM.h"
#include"ChargerData.h"
#include"Gsm.h"
#include"tim.h"
#include"Dwin.h"



_Bool PdTimeSet = 0;

uint16_t Adc1dataConverted[NumOfConversionAdc1]; /* BUFFER TO STORE ADC1 DATA */
uint16_t CounterMeterData = 0;
uint16_t CountForTFT = 0;
uint8_t Fault_Deduct = 0;
uint8_t PilotState = 0;
uint8_t CountToClearWireStsFlag = 0;
_Bool CheckWireStsFlag = 0;
extern uint16_t humidity;
float  Conn1MaxLimit = 0;

/*<----------- Variable To Store The ADC Value ----------->*/
uint16_t GroundFaultAdc = 0;
uint16_t TempProbe1 = 0;
uint16_t TempProbe2 = 0;
uint16_t TempProbe3 = 0;
uint16_t TempProbe4 = 0;
uint16_t EvTempProbe1 = 0;
uint16_t EvTempProbe2 = 0;
uint16_t EvPlugPP = 0;
_Bool relayfault = 0;
uint8_t CountTOGetWireSts = 0;
_Bool WireStatus = 1;
uint8_t CurrentAllocation_Lim = 0;
uint8_t ChargerCurrentLim = 0;
uint8_t Preparing_Flag = 0;
uint8_t Pstate = 0;



uint32_t OC_Count = 0;  // Over Current Fault Count
uint32_t OV_Count = 0;  // Over Voltage Fault Count
uint32_t CS_Count = 0;  // Charging State count
uint32_t RO_Count = 0;  // Relay_oFF count

extern _Bool DebugMode_Logs;

volatile uint32_t edge_count = 0;
volatile uint32_t freq_hz = 0;

_Bool WireStatuscheck = 1;
_Bool CanIncreaseWireTfCnt = 0;



/*==================================================================================*/
/*==================================================================================*/
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef* htim)
{
	//# Timer Interrupt Every 1ms
	if(htim->Instance == TIM15){
		AppInterrupt();
	}
}

/*==================================================================================*/
/*<------------------------------ Interrupt Application --------------------------->*/

void AppInterrupt(void){

 //======================================//
   Counters();
 //======================================//
   Adc_Start();
 //======================================//
   FaultHandler();
 //======================================//
   InitializePilotState();
 //======================================//
   InitChargerMode();
 //======================================//


}

/******************************************************************************************************************/
/******************************************************************************************************************/
uint16_t Count1Sec = 0; //# Count For 1Sec
_Bool DebugMode = 1;


void Counters(void){

	static uint8_t WeldCheckCount = 0;
	static uint8_t Wiretfchkcnt= 0;
	static uint16_t Counter500Ms = 0;
	static uint16_t Count1Sec = 0; //# Count For 1Sec

	/*------------ Counter 500 Ms -----------*/
	Counter500Ms++;
	if(Counter500Ms >= 500){
		Counter500Ms = 0;
		CountForTFT++; //# Counter Used For Tft Handling
	}

	/*<-------- Counter For 1Sec ----------->*/
	Count1Sec++;
	if(Count1Sec >= 1000){

		/**************************************************************************************/
		/**************************************************************************************/
		WatchDogRefresh();
		Count1Sec= 0;
		CounterMeterData++; //# Counter Used For Metering
        if(RelayHigh){CdTime++;}

		/**************************************************************************************/
		if(CanIncreaseWireTfCnt){
			Wiretfchkcnt++;
			if(Wiretfchkcnt >= ChrgConfig.WireChkPeriod){WireStatuscheck = 0; Wiretfchkcnt = 0;}
		}else{
			Wiretfchkcnt = 0;
		}

//		Wiretfchkcnt++;
//		if(Wiretfchkcnt >= ChrgConfig.WireChkPeriod){WireStatuscheck = 0; Wiretfchkcnt = 0;}
		/**************************************************************************************/
		if(PrimServer.ServerState == OcpplinkupFailed || SecServer.ServerState == OcpplinkupFailed){
			SecServer.HartbeatTimer++; //# Counter Used for Send HeartBeat to Server
			PrimServer.HartbeatTimer++;
		}

	    /**************************************************************************************/
		//# Perform Stuck Channel Test
		WeldCheckCount++;
		if(WeldCheckCount >= 10)
		{
			WeldCheckCount = 0;
			if(Connector1.chargerstate != Charging){StuckChannelTest();}
		}

	    /**************************************************************************************/
	}
}
/*------------------------------------------------------------------------------------------------------*/
/*------------------------------------------------------------------------------------------------------*/
uint8_t ReadPilotState(void){

    static uint8_t pilotAvgCount = 0;
    static uint32_t pilotAvgSum = 0;
    static uint16_t PilotFeedbackAnalog = 0;
    static uint8_t Pstate = 0;

    // Pilot ADC Average (>> 4 is /16)
    pilotAvgSum += Adc1dataConverted[6];
    if (++pilotAvgCount == 16) {
        PilotFeedbackAnalog = pilotAvgSum >> 4;
        pilotAvgSum = 0;
        pilotAvgCount = 0;
    }

    if(PilotFeedbackAnalog > AVAILABLE_MIN && PilotFeedbackAnalog < AVAILABLE_MAX){Pstate = Available;}
    else if(PilotFeedbackAnalog > PREPARING_MIN && PilotFeedbackAnalog < PREPARING_MAX){Pstate = Preparing;}
    else if (PilotFeedbackAnalog > CHARGING_MIN && PilotFeedbackAnalog < CHARGING_MAX) {Pstate = Charging;}
    else if(PilotFeedbackAnalog > PilotErrorStateMin && PilotFeedbackAnalog < PilotErrorStateMax){Pstate = EvCommErr;}

    if(Pstate == EvCommErr){PilotState = EvCommErr;}


    return Pstate;
}

/******************************************************************************************************************/
/******************************************************************************************************************/
/* Trigger ADC1 */
void Adc_Start(void) {
    static uint16_t counter = 0;
    static uint8_t counterForTemp = 0;
    static uint32_t tempSum[6] = {0};  // TempProbe1-4, EvPlug1, EvPlug2

    counter++;
    if (counter <= 1) return;
    counter = 0;

    HAL_ADC_Start_DMA(&hadc1, (uint32_t*)Adc1dataConverted, NumOfConversionAdc1);

    GroundFaultAdc = Adc1dataConverted[0];
    EvPlugPP = Adc1dataConverted[7];

    //# Read Pilot State
    Pstate = ReadPilotState();

    // Temperature and Plug ADC sums
    tempSum[0] += Adc1dataConverted[1];
    tempSum[1] += Adc1dataConverted[3];
    tempSum[2] += Adc1dataConverted[4];
    tempSum[3] += Adc1dataConverted[8];
    tempSum[4] += Adc1dataConverted[2];
    tempSum[5] += Adc1dataConverted[5];

    if (++counterForTemp == 50) {
        const uint32_t mult = 1311;  // 2^16 / 50 ≈ 1310.72 (scaled up by 2^16)
        TempProbe1 = (tempSum[0] * mult) >> 16;
        TempProbe2 = (tempSum[1] * mult) >> 16;
        TempProbe3 = (tempSum[2] * mult) >> 16;
        TempProbe4 = (tempSum[3] * mult) >> 16;
        EvTempProbe1 = (tempSum[4] * mult) >> 16;
        EvTempProbe2 = (tempSum[5] * mult) >> 16;

        for (uint8_t i = 0; i < 6; i++) tempSum[i] = 0;
        counterForTemp = 0;
    }
}

/*-------------------------------------------------------------------------------------------------------------
                                                Fault Handler
-------------------------------------------------------------------------------------------------------------*/
#define FaulEnable 1
uint8_t wait_ccid = 0;
_Bool WireStsFault = 0;
uint32_t CountToDeclareFault = 0; uint8_t FaultCount = 0;
#define WirethfFen 0

// Common inline macro to raise a fault
#define RAISE_FAULT(deduct, code)   \
    do {                            \
        Fault_Deduct = deduct;      \
        Connector1.falutcode = code;\
        Chrg1State.StateFlags |= DATAREADY; \
        Connector1.chargerstate = Faulted;  \
    } while(0)


void FaultHandler(void)
{
#if FaulEnable

    static uint16_t lvwait = 0;

    OC_Count++;
    OV_Count++;
    lvwait++;
    FaultCount++;
    CS_Count++;
    RO_Count++;

    switch(FaultCount)
    {
    case 1:  // Ground Fault
        if(!(GPIOD->IDR & GPIO_PIN_14))
            RAISE_FAULT(GroundFault_Deduct, GroundFailure);
        break;

    case 2:  // High Voltage
        if(EvStatus.MeterVoltage >= HIGHVOLTAGE_LIM2) {
            RAISE_FAULT(HighVoltageFault, OverVoltage);
        }
        else if(EvStatus.MeterVoltage >= HIGHVOLTAGE_LIM1) {
            if(OV_Count > 10000) {
                OV_Count = 11000;
                RAISE_FAULT(HighVoltageFault, OverVoltage);
            }
        } else {
            OV_Count = 0;
        }
        break;

    case 3: // Low Voltage
        if(EvStatus.MeterVoltage != 0)
        {
            if(EvStatus.MeterVoltage <= LOWVOLTAGE_LIM2) {
                RAISE_FAULT(LowVoltageFault, UnderVoltage);
            }
            else if(EvStatus.MeterVoltage <= LOWVOLTAGE_LIM1) {
                if(lvwait >= 10000) {
                    lvwait = 11000;
                    RAISE_FAULT(LowVoltageFault, UnderVoltage);
                }
            }
            else lvwait = 0;
        }
        break;

    case 4: // CCID
        if(Connector1.chargerstate == Charging) {
            wait_ccid++;
            if((GPIOE->IDR & GPIO_PIN_13) && wait_ccid >= 40) {
                wait_ccid = 30;
                if(!(GPIOE->IDR & GPIO_PIN_12))
                    RAISE_FAULT(CCIDFault, GroundFailure);
            }
        }
        break;

    case 5: // Over Current
        if(EvStatus.MeterCurrent > OVERCURRENT_LIM) {
         if(OC_Count > 10000){
             OC_Count = 11000;
        	 RAISE_FAULT(OvercurrentFault, OverCurrentFailure);
           }
         }
        else if(EvStatus.MeterCurrent > CurrentAllocation_Lim) {
            if(OC_Count > 60000) {
                OC_Count = 61000;
                RAISE_FAULT(CurrentOverAllocation, OverCurrentFailure);
            }
        }
        else OC_Count = 0;
        break;

    case 6: // Relay Fault
        if(relayfault != 0)
            RAISE_FAULT(RelayFault, OtherError);
        break;

    case 7: //# Humidity
        if(humidity >= 80)
            RAISE_FAULT(humidity_err, OtherError);
        break;

    case 8: //# Relay Stuck
        if(Fault_Deduct != 0)
            RelayOff;
    	break;

    case 9: // Door Open STS
    	break;

    default:
        FaultCount = 0;
        break;
    }

#endif
}


#define TEMP_AVG_COUNT   24

typedef struct
{
    uint32_t sum;
    uint8_t  count;
    uint16_t avg;
} TempAvg_t;

TempAvg_t in1_avg = {0};
TempAvg_t in2_avg = {0};
TempAvg_t ol1_avg = {0};
TempAvg_t ol2_avg = {0};



void CollectTempSamples(void)
{
    uint16_t in2 = calculate_temperature(TempProbe2);
    uint16_t in1 = calculate_temperature(TempProbe3);
    uint16_t ol2 = calculate_temperature(TempProbe1);
    uint16_t ol1 = calculate_temperature(TempProbe4);

    /* IN2 */
    in2_avg.sum += in2;
    if (++in2_avg.count >= TEMP_AVG_COUNT) {
        in2_avg.avg = in2_avg.sum / TEMP_AVG_COUNT;
        in2_avg.sum = 0;
        in2_avg.count = 0;
    }

    /* IN1 */
    in1_avg.sum += in1;
    if (++in1_avg.count >= TEMP_AVG_COUNT) {
        in1_avg.avg = in1_avg.sum / TEMP_AVG_COUNT;
        in1_avg.sum = 0;
        in1_avg.count = 0;
    }

    /* OL2 */
    ol2_avg.sum += ol2;
    if (++ol2_avg.count >= TEMP_AVG_COUNT) {
        ol2_avg.avg = ol2_avg.sum / TEMP_AVG_COUNT;
        ol2_avg.sum = 0;
        ol2_avg.count = 0;
    }

    /* OL1 */
    ol1_avg.sum += ol1;
    if (++ol1_avg.count >= TEMP_AVG_COUNT) {
        ol1_avg.avg = ol1_avg.sum / TEMP_AVG_COUNT;
        ol1_avg.sum = 0;
        ol1_avg.count = 0;
    }


    if(in2_avg.avg || in1_avg.avg || ol1_avg.avg || ol2_avg.avg){

      if(in2_avg.avg >= PROBE_HIGHTEMP_LIM ||
         in1_avg.avg >= PROBE_HIGHTEMP_LIM ||
		 ol1_avg.avg >= PROBE_HIGHTEMP_LIM ||
		 ol2_avg.avg >= PROBE_HIGHTEMP_LIM)
      {
          RAISE_FAULT(HighTempFault, HighTemperature);
      }

  }
}





/*------------------------------------------------------------------------------------------------------------*/
/*------------------------------------------------------------------------------------------------------------*/
//uint8_t StuckChWait = 0;
//_Bool StuckChannelTest(void)
//{
//	HAL_GPIO_WritePin(WELD_EN1_GPIO_Port, WELD_EN1_Pin, 1);
//	StuckChWait++;
//	if((HAL_GPIO_ReadPin(STUCK_CH1_GPIO_Port ,STUCK_CH1_Pin) == 1)
//	|| HAL_GPIO_ReadPin(STUCK_CH1_GPIO_Port ,STUCK_CH1_Pin) == 1)
//	{
//		relayfault = 1;
//	}else{
//		relayfault = 0;
//	}
//    if(StuckChWait >= 5){
//    	HAL_GPIO_WritePin(WELD_EN1_GPIO_Port, WELD_EN1_Pin, 0);
//    	StuckChWait = 0;
//    }
//	return relayfault;
//}

_Bool StuckChannelTest(void)
{
    static uint32_t weld_on_tick = 0;
    static _Bool weld_active = 0;

    /* Start pulse */
    if(!weld_active)
    {
        WELD_EN1_GPIO_Port->BSRR = WELD_EN1_Pin;
        weld_on_tick = HAL_GetTick();
        weld_active = 1;
    }

    relayfault = (STUCK_CH1_GPIO_Port->IDR & STUCK_CH1_Pin) ? 1 : 0;

    if(HAL_GetTick() - weld_on_tick >= 5)
    {
        WELD_EN1_GPIO_Port->BSRR = (uint32_t)WELD_EN1_Pin << 16; // OFF
        weld_active = 0;
    }

    return relayfault;
}


/*-------------------------------------------------------------------------------------------------------------
                                       Initialize Pilot & it's State
-------------------------------------------------------------------------------------------------------------*/

_Bool RemoteStopSenseInFreeVend = 0;
#define PILOT_HIGH     (GPIOE->IDR & GPIO_PIN_13)

static uint8_t HandleFinishing(uint32_t *waitCounter, void (*transition)(void))
{
    if (PilotState != Finishing) return 0;

    if (++(*waitCounter) >= FINISHING_TIM_MS)
    {
        transition();
        *waitCounter = 0;
    }
    return 1;
}

static inline void SetStateUnavailable(void)
{
	SetDutyPilot(1000);
	ChrgConfig.Conn1Availability = RESET;
	ChrgNStateSecSer.chargerstate = Unavailable;
	Connector1.chargerstate = Unavailable;
	PilotState = Unavailable;
	Chrg1State.StateFlags |= DATAREADY;
	Chrg1State.Pilotstatewait = 0;
}

static inline void SetStateAvailable(void){
	PdTimeSet = 0;
	PilotState = Available;
    Connector1.chargerstate = Available;
    Chrg1State.StateFlags |= DATAREADY;
}

static inline void SetStatePerpairing(void){
    PilotState = Preparing;
    Connector1.chargerstate = Preparing;
    Chrg1State.StateFlags |= DATAREADY;
}

static inline void StartCharging(void)
{
    RelayOn;
    EvStatus.MeterStatus = stsMeterStart;
    Connector1.chargerstate = Charging;
    Chrg1State.StateFlags |= DATAREADY;
}

static inline void StopCharging(void)
{
    RelayOff;

    EvStatus.MeterStatus = stsMeterStop;
    Chrg1State.StateFlags |= DATAREADY;
}

static inline void GoToFinishing(void)
{
    RelayOff;
    SetDutyPilot(1000);
    PilotState = Finishing;
    Connector1.chargerstate = Finishing;
    Chrg1State.StateFlags |= DATAREADY;
    EvStatus.MeterStatus = stsMeterStop;
}

static inline void GoToSuspended(void)
{
    PilotState = SuspendedEV; SetPilotPWM();
    /*Chrg1State.SuspendEvTimeOut = 10;*/
    Connector1.chargerstate = SuspendedEV;
    Chrg1State.StateFlags |= DATAREADY;
}

static inline void SuspendEV(void)
{
    RelayOff; SetPilotPWM();
    /*Chrg1State.SuspendEvTimeOut = 10;*/
    PilotState = SuspendedEV;
    Connector1.chargerstate = SuspendedEV;
    Chrg1State.StateFlags |= DATAREADY;
}

static inline void SuspendEVSE(void)
{
    PilotState = SuspendedEVSE;
    Connector1.chargerstate = SuspendedEVSE;
    Chrg1State.StateFlags |= DATAREADY;
}

static inline void ResumeCharging(void)
{
    RelayOn;
    PilotState = Charging;
    Connector1.chargerstate = Charging;
    Chrg1State.StateFlags |= DATAREADY;
}




void InitializePilotState(void)
{
    static uint16_t initialwaitms = 0;

    _Bool CanNotUpdatePilotState =
            PilotState == Unavailable ||
            Connector1.chargerstate == Faulted ||
            Connector1.chargerstate == Unavailable ||
            (ChrgNState.chargerstate == Unavailable &&
             ((ChrgConfig.Conn0Availability != RESET) &&
              (ChrgConfig.Conn1Availability != RESET)));

    /* ===============================================
       UNAVAILABLE / FAULTED => HARD BLOCK
    =============================================== */
    if (CanNotUpdatePilotState)
    {
        SetDutyPilot(1000);
        RelayOff;
        Chrg1State.StateFlags |= DATAREADY;
        return;
    }


    /* ===============================================
       STATE MACHINE
    =============================================== */
    switch (Pstate)
    {
        /* -----------------------------
           AVAILABLE
        ----------------------------- */
        case Available:
            initialwaitms = 0;

            if (HandleFinishing(&Chrg1State.Pilotstatewait, SetStateAvailable))
                break;

            if (PilotState == SuspendedEV)
            	GoToFinishing();
            else
                SetStateAvailable();
            break;

        /* -----------------------------
           PREPARING
        ----------------------------- */
        case Preparing:
            PdTimeSet = 1;
            initialwaitms = 0;

            if (HandleFinishing(&Chrg1State.Pilotstatewait, SetStatePerpairing))
                break;

            if (PilotState != SuspendedEV)
                SetStatePerpairing();

            break;

        /* -----------------------------
           CHARGING
        ----------------------------- */
        case Charging:
            PdTimeSet = 1;
            initialwaitms = 0;

            if (ScheduledChangeAvailabilityFlag_0 || ScheduledChangeAvailabilityFlag_1)
            {
                if (HandleFinishing(&Chrg1State.Pilotstatewait, SetStateUnavailable))
                    break;
            }
            else
            {
                if (HandleFinishing(&Chrg1State.Pilotstatewait, SetStatePerpairing))
                    break;
            }

            if (PilotState == Unavailable || Connector1.chargerstate == Faulted)
                break;

            /* EV suspended → resume */
            if (PilotState == SuspendedEV)
            {
                RelayOn;
                PilotState = Charging;
                Connector1.chargerstate = Charging;
                Chrg1State.StateFlags |= (StatusUpdateFlag | DATAREADY);
                break;
            }

            /* Normal plug detect */
            if (HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_13) == GPIO_PIN_RESET)
                Connector1.chargerstate = Preparing;
            else
                Connector1.chargerstate = Charging;

            PilotState = Charging;
            Chrg1State.StateFlags |= DATAREADY;
            break;

        /* -----------------------------
           FAULTED
        ----------------------------- */
        case Faulted:
            Connector1.chargerstate = Faulted;
            Chrg1State.StateFlags |= DATAREADY;
            break;

        /* -----------------------------
           DEFAULT
        ----------------------------- */
        default:
            if (++initialwaitms >= 20000)
            {
                PilotState = Unavailable;
                initialwaitms = 0;
            }
            break;
    }
}

/******************************************************************************************************************/
/******************************************************************************************************************/

void HardfreeVendHandler(void)
{
    CS_Count = 0;
    RO_Count = 0;

    switch (PilotState)
    {

    /*========================== AVAILABLE ============================*/
    case Available:
        if (PILOT_HIGH || PilotState == SuspendedEV)
        {
        	GoToFinishing();
            RemoteStopSenseInFreeVend = RESET;
        }
        //# Normal Available behavior
        SetDutyPilot(1000);
        if(!EEPROMConfiguration.TxnId_ra)Chrg1State.ConnHFMState = HfStsIdle;
        break;


    /*========================= PREPARING =============================*/
    case Preparing:

        if (PILOT_HIGH)
        {
            EvStatus.MeterStatus = stsMeterSuspend;
            RelayOff;

            if (ChrgConfig.FreeVendMode == SoftFreevendMode)
            {
                GoToSuspended();
            }
            else
            {
                Chrg1State.ConnHFMState = HfStopTrans;
                GoToFinishing();
            }
            break;
        }

        /* Normal preparing behavior */
        SetPilotPWM();
        Chrg1State.StateFlags |= DATAREADY;
        if(!EEPROMConfiguration.TxnId_ra)Chrg1State.ConnHFMState = HfStsIdle;
        break;


    /*========================= CHARGING =============================*/
    case Charging:

        /* Resume from suspended */
        if (Connector1.chargerstate == SuspendedEV)
        {
            StartCharging();
        }

        /*--------------------- Remote stop NOT triggered ----------------*/
        if (!RemoteStopSenseInFreeVend)
        {

            if (ChrgConfig.FreeVendMode == SoftFreevendMode){
            	if(Chrg1State.ConnHFMState == HfStsIdle){
            		Chrg1State.ConnHFMState = HfStsStartTrans;
            	}
            	else if(Chrg1State.ConnHFMState == HfStsStartTransSent){
            		StartCharging();
            	}
            }
            else{ StartCharging();  }

            break;

        }
        /*----------------------- Remote stop TRIGGERED -----------------------*/
        else
        {
            if (Chrg1State.StateFlags & STARTCHARGE)
            {
                StartCharging();
                RemoteStopSenseInFreeVend = RESET;
            }

            SetPilotPWM();
            break;
        }
        break;


    /*========================= FINISHING =============================*/
    case Finishing:

            SetDutyPilot(1000);
            StopCharging();
        	RelayOff;
            Chrg1State.ConnHFMState = HfStopTrans;
            GoToFinishing();
    break;


    /*============================ DEFAULT =============================*/
    default:
        break;
    }


    /*===================== COMMON STOP LOGIC =========================*/
    if (EvStatus.MeterStatus == stsMeterStop)
    {
        SetDutyPilot(1000);
    }
    else if (Chrg1State.StateFlags & STOPCHARGE)
    {
        StopCharging();
        GoToFinishing();
        RemoteStopSenseInFreeVend = SET;
    }
}


/******************************************************************************************************************/
/******************************************************************************************************************/

void AuthModeHandler(void)
{
    static uint16_t Suspevsecnt = 0;

    switch(PilotState)
    {

    /*========================= AVAILABLE =========================*/
    case Available:
        if(PILOT_HIGH || PilotState == SuspendedEV){
        	GoToFinishing();
        }
        SetDutyPilot(1000);
        CS_Count = 0;
        Preparing_Flag = 0;
        break;

    /*========================= PREPARING =========================*/
    case Preparing:

        if(PILOT_HIGH){
        	SetDutyPilot(1000);
            if(RO_Count > 500){
                RO_Count = 600;
                RelayOff;
                if(ChrgConfig.StopTransactionOnEVSideDisconnect == SET){GoToFinishing();}
                else{ SuspendEV(); }
            }
        }
        else
        {
            if(Preparing_Flag == 0)
                SetDutyPilot(1000);
            else
                SetPilotPWM();
        }
        CS_Count = 0;
        break;

    /*========================= CHARGING ==========================*/
    case Charging:

    	_Bool CanStartCharge = Chrg1State.StateFlags & STARTCHARGE &&
		!Chrg1State.rfiddisplaytime && !Chrg1State.rfiddisplayauthtime;


        /* Start Charging only after delay */
        if(CanStartCharge){
            if(CS_Count > 1500)
            {
                CS_Count = 1600;
                RelayOn;
                Connector1.chargerstate = Charging;
                Chrg1State.StateFlags |= DATAREADY;
                EvStatus.MeterStatus = stsMeterStart;
            }
        }
        SetPilotPWM();
        /* Check EVSE suspension */
        if((PilotState != SuspendedEVSE) &&
           PILOT_HIGH &&
           (CurrentAllocation_Lim < 6))
        {
            if(++Suspevsecnt > 10000)
            {
                Suspevsecnt = 11000;
                SuspendEVSE();
            }
        }
        else{
        	Suspevsecnt = 0;
            /* Resume from EVSE suspension */
            if(PilotState == SuspendedEVSE){ ResumeCharging(); }
        }
        break;

    /*========================== FAULT =============================*/
    case Faulted:
        CS_Count = 0;
        break;

    /*==============================================================*/
    default:
        break;
    }


    /*======================== STOP CHARGE =========================*/
    if(Chrg1State.StateFlags & STOPCHARGE)
    {
        SetDutyPilot(1000);

        if(RO_Count > 500)
        {
            RO_Count = 1600;
            GoToFinishing();
        }
    }
}

/******************************************************************************************************************/
/******************************************************************************************************************/


void InitChargerMode(void){

/*	ChrgConfig.FreeVendMode =  ReadSw2State();*/


switch(ChrgConfig.FreeVendMode)
{

//# Handling Charger In AuthMode
    case 0:
        if(Connector1.chargerstate != Faulted){ AuthModeHandler(); }
	    break;

//# Handling Charger in HardFreeVend Mode
    case 1:
	    if(Connector1.chargerstate != Faulted){ HardfreeVendHandler(); }
	    break;

//# Handling Charger in SoftFreeVend Mode
    case 2:
	    if(Connector1.chargerstate != Faulted){ HardfreeVendHandler(); }
    	break;

    default:
    	break;

  }

}
/******************************************************************************************************************/
/*<---------------- Adjust PWM Duty According to Current ----------------->*/
/******************************************************************************************************************/
void SetPilotPWM(void){

	uint16_t duty;
	uint8_t AvailableCurrent = CurrentAllocation_Lim;

	 if(AvailableCurrent == 0)
	{
		duty = 1000; // Changed from 500  /*At Initial State Duty Is 50%*/
		SetDutyPilot(duty);
	}
	else{
	if(AvailableCurrent < 6){
        duty = 0;
		SetDutyPilot(duty);
	}
	else if(AvailableCurrent <= 51 && AvailableCurrent >= 6){

		duty = ((AvailableCurrent/0.6) * 10);
		SetDutyPilot(duty);
	}
	else if(AvailableCurrent <= 80 && AvailableCurrent > 51){

		duty = (((AvailableCurrent/2.5) + 64) * 10);
		if(duty <= 960){
			SetDutyPilot(duty);
		}
		else if(duty > 960){
			duty = 1000; // changed form 960
			SetDutyPilot(duty);
 	     }
 	  }
   }
}

/*-----------------------------------------------------------------------------------------------------------------
                                      Initialize BCD Switch State
-------------------------------------------------------------------------------------------------------------------*/
uint8_t BcdState = 0;

// Function to read GPIO pin values
static uint8_t ReadBcdSwitchState(void) {
    // Return a 3-bit value representing the state of the 3 pins (GPIO_PIN_0, GPIO_PIN_1, GPIO_PIN_2)
    uint8_t state = 0;

    if (HAL_GPIO_ReadPin(GPIOF, GPIO_PIN_0) == GPIO_PIN_RESET) state |= 0x01;  // Bit 0
    if (HAL_GPIO_ReadPin(GPIOF, GPIO_PIN_1) == GPIO_PIN_RESET) state |= 0x02;  // Bit 1
    if (HAL_GPIO_ReadPin(GPIOF, GPIO_PIN_2) == GPIO_PIN_RESET) state |= 0x04;  // Bit 2

    return state;
}


/******************************************************************************************************************/
/******************************************************************************************************************/
// Function to initialize the BCD switch state
void InitilizeBcdSwitchState(void)
{
    uint8_t switchState = ReadBcdSwitchState();
    uint16_t currLimit  = 0;
    uint8_t  bcdState   = 0;

    /* Map switch state to BCD state & current limit */
    /*-----------------------------------------------------------------------------------------------------*/
    switch (switchState)
    {
        case 0x07: bcdState = BcdState_7; currLimit = CurrentLim_80; break;
        case 0x06: bcdState = BcdState_6; currLimit = CurrentLim_70; break;
        case 0x05: bcdState = BcdState_5; currLimit = CurrentLim_60; break;
        case 0x04: bcdState = BcdState_4; currLimit = CurrentLim_50; break;
        case 0x03: bcdState = BcdState_3; currLimit = CurrentLim_40; break;
        case 0x02: bcdState = BcdState_2; currLimit = CurrentLim_30; break;
        case 0x01: bcdState = BcdState_1; currLimit = CurrentLim_20; break;
        case 0x00: bcdState = BcdState_0; currLimit = CurrentLim_10; break;
        default: return;
    }

    /* Same switch state as last saved */
    /*-----------------------------------------------------------------------------------------------------*/
    if (EEPROMConfiguration.LaststateCurrentSw == switchState)
    {
        BcdState            = bcdState;
        ChargerCurrentLim   = currLimit;
        CurrentAllocation_Lim = EEPROMConfiguration.CH1CurrentLimit;
    }
    /* Switch position changed */
    /*-----------------------------------------------------------------------------------------------------*/
    else
    {
        BcdState                      = bcdState;
        ChargerCurrentLim             = currLimit;
        Conn1MaxLimit                 = currLimit;
        CurrentAllocation_Lim         = currLimit;

        EEPROMConfiguration.LaststateCurrentSw = bcdState;
        EEPROMConfiguration.CH1CurrentLimit    = currLimit;

        UpdateOtherConfiguration();
        printf("Current Sw Pos == %d\n\r", switchState);
    }

    /* Sanity check */
    /*-----------------------------------------------------------------------------------------------------*/
    if ((EEPROMConfiguration.CH1CurrentLimit >= 80) ||
        (EEPROMConfiguration.CH1CurrentLimit <= 0))
    {
        EEPROMConfiguration.CH1CurrentLimit = CurrentAllocation_Lim;
    }

    /*-----------------------------------------------------------------------------------------------------*/
    if(EEPROMConfiguration.CH1CurrentLimit >= MAXXCURRENTLIM || CurrentAllocation_Lim >= MAXXCURRENTLIM || ChargerCurrentLim >= MAXXCURRENTLIM)
    {
    	ChargerCurrentLim = MAXXCURRENTLIM;
    	CurrentAllocation_Lim = MAXXCURRENTLIM;
    	EEPROMConfiguration.CH1CurrentLimit = MAXXCURRENTLIM;
    }
    /*-----------------------------------------------------------------------------------------------------*/
}


/********************************************************************************************************************/
/********************************************************************************************************************/
extern uint16_t CrrValue;
extern uint8_t GeneratedDuty;

void printLogs(void){

	if(DebugMode_Logs){
		DebugMode_Logs = 0;

	printf("DC: %.2f%% ;", PilotFeedbackPwm.dutyCycle);
	printf("Freq: %lu Hz;", (long unsigned int) PilotFeedbackPwm.frequency);
	printf("I Alloc: %d A;", CurrentAllocation_Lim);
	printf("CRR: %d; ", CrrValue);
	printf("CSQ: %d; ", GsmliveStatus.CSQlvl);
	printf("Generated PWM Duty: %u; \n", GeneratedDuty);
	printf("Meter Current: %.1f; ", EvStatus.MeterCurrent);
	if(PrimServer.ServerState == Ocpplinkup){ printf("Charger OCPP Status : Connected; ");}
	else if(PrimServer.ServerState != Ocpplinkup){ printf("Charger OCPP Status : Not Connected; "); }

	// TODO For tomorrow Check the state of PWM in dual channel
	switch(Connector1.chargerstate){
	case Charging:
		printf("PS: Charging\n\n");
		break;

	case Preparing:
		printf("PS: Preparing\n\n");
		break;

	case Available:
		printf("PS: Available\n\n");
	    break;

	case Faulted:
		printf("PS: Faulted\n\n");
		break;

	default:
		break;
	}
  }
}


#define desPerbased    0
#define WIREPRESENT    2500000
#define WIRENOTPRESENT 3000000
_Bool WireStspin = 0;

uint8_t CheckWireStatus(void){

	WireStspin = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_5);
	static uint32_t TotalSampleVal = 0;
	static uint8_t totalsamplecnt = 0;
	static uint32_t SampleVal = 0;
    static uint8_t wait = 0;
    static uint8_t ReadPilotWireState = 0;

    ReadPilotWireState = ReadPilotState();
    /*---------------------------------------------------------------------------------------*/
    _Bool CanCheckWireSts = ( !WireStatuscheck
			                  && Fault_Deduct != CCIDFault)
		                      && ReadPilotWireState == Available;
    /*---------------------------------------------------------------------------------------*/
		if(CanCheckWireSts){
			//GPIOB->BSRR = GPIO_PIN_5; //# Enable Pin For Check Wire Sts
			HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_SET);
			totalsamplecnt++;
			   TotalSampleVal += PilotFeedbackPwm.WtfFreq;
			   if(totalsamplecnt == 16){
			   SampleVal = TotalSampleVal/16;
			   totalsamplecnt = 0;
			   TotalSampleVal = 0;
			   WireStatuscheck = 1;
			   printf("value sample %lu\n\r",SampleVal);
			if(SampleVal > WIRENOTPRESENT )
            {
            wait++;
            if(wait >= 2){
            wait = 11;
            WireStsFault = WireThefted;
       		Connector1.falutcode = CABLE_TAMPER_ALERT;   // Wire Theft Fault
       		Chrg1State.StateFlags |= DATAREADY;
       		Connector1.chargerstate = Faulted;
       		WireStatus = NotPresent;
       		Fault_Deduct = WireThefted;
            }
            return 0; }else{wait = 0;}
               if(SampleVal < WIREPRESENT ){ return 1;

               	WireStsFault = WireNotThefted;
               	WireStatus   = Present;

               }
               /*---------------------------------------------------------------------------------------*/

#if desPerbased
			   if ((WireChkSampleVal1 != 0) && (!wiresamplesaved))
				{
					float diffPercent = ((float)abs((int32_t)SampleVal - (int32_t)WireChkSampleVal1) / WireChkSampleVal1) * 100.0f;
					if (diffPercent >= 35.0f){ WireChkSampleVal2 = SampleVal; wiresamplesaved = 1; return; }
				}
				if(!wiresamplesaved){
					WireChkSampleVal1 = SampleVal;
			        SampleVal = 0;
			        WireStatuscheck = 1;
				}
#endif
			    /*---------------------------------------------------------------------------------------*/
		   }
	}
		else{
    	HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_RESET);
		//GPIOB->BSRR = (uint32_t)GPIO_PIN_5 <<16U; //# Disable the Wire Status Read Pin
	}
    return 3;
}
/*-------------------------------------------------------------------------------------------------------------
                                     Unlock EV Communication Error
-------------------------------------------------------------------------------------------------------------*/
static void UnlockCharger(void){

	if(Conn1OcppSes.transactionId){
		PilotState              = Finishing;
	    Connector1.chargerstate = Finishing;
	    Connector1.falutcode    = NoError;
        Connector1.chargerstate = Finishing;
	    ChrgNState.chargerstate = Finishing;
	    Fault_Deduct            = RESET;
	}
	else{
		PilotState              = Available;
		Connector1.falutcode    = NoError;
	    Connector1.chargerstate = Available;
        Connector1.chargerstate = Available;
	    ChrgNState.chargerstate = Available;
	    Fault_Deduct            = RESET;

	}
}

/*---------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------*/
static void HandleEVCommError(void){
	static uint8_t PState    = 0;
	static uint8_t LastState = 0;
	PState = ReadPilotState();

    if(PState ==  EvCommErr){
    	RAISE_FAULT(EVCommunicationErr,EVCommunicationError);
    	LastState = EvCommErr;
    }

    if(PState == Available && LastState == EvCommErr){
    	UnlockCharger();
    	LastState = 0;
    }

}
/*---------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------*/
void CheckDoorSTS(void){

static _Bool DoorSts = 0;
DoorSts = HAL_GPIO_ReadPin(GPIOF, GPIO_PIN_3);

#if OpenDoorfaultEn
    if(!DoorSts)
    RAISE_FAULT(0, DOOR_OPEN_ALERT);
#endif

}

/*---------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------*/
void HandlingFaults(void){

	static uint8_t Pstate = 0;


	/*===================  Check WireTemp Fault   ==============================*/
	 if(EEPROMConfiguration.WireFault){
         Pstate = ReadPilotState();
         if(Pstate == Available){
        	 CanIncreaseWireTfCnt = 1;
         }else{
        	 CanIncreaseWireTfCnt = 0;
         }
		 CheckWireStatus();
	 }

	 /*===================  Check temperature Fault ==============================*/
     CollectTempSamples();

     /*===================    Check EvCommError     ==============================*/
     HandleEVCommError();

     /*========================== DOOR Status =====================================*/
     if(EEPROMConfiguration.DoorFault){ CheckDoorSTS(); }

}


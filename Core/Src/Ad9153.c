/*
 * Ad9153.c
 *
 *  Created on: Oct 1, 2024
 *      Author: Ankit
 */

/*===============================================================================================*/
/*                                      Metering Definitions                                     */
/*===============================================================================================*/
#include "Ad9153.h"
#include"main.h"
#include "ExtFlash.h"

/*-------------------------------------- Macros -------------------------------------------------*/
#define MeterDebug    0

/*-------------------------------------- Type Definitions ----------------------------------------*/

/*-------------------------------------- Global Variables ----------------------------------------*/
Metervalue    EvStatus = {0};
EnergyRegs    energyVals;
PowerRegs     powerVals;
RMSRegs       rmsVals;
PQRegs        pqVals;
AcalRegs      acalVals;
Temperature   tempVal;
ChrgState     MeterData;
/*===============================================================================================*/
volatile double Meter1V = 0;
volatile double Meter1I = 0;
extern volatile double Meter1Wh, Meter1Wh_r;

double meterwh = 0;

extern uint32_t pid;
extern uint32_t tempReg;
extern SPI_HandleTypeDef hspi5;


/*===============================================================================================*/
/*                                   AD9153 Hardware Control Functions                           */
/*===============================================================================================*/
/*===============================================================================================*/
/* Chip Select Pin Control */
static void cs_low(void) {
    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_RESET);
}

/*===============================================================================================*/
static void cs_high(void) {
    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_6, GPIO_PIN_SET);
}
/*===============================================================================================*/
/* AD9153 Reset and Enable Control */
static void Ad9153rst(void) {
    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_5, GPIO_PIN_RESET);
}
/*===============================================================================================*/
static void Ad9153En(void) {
    HAL_GPIO_WritePin(GPIOF, GPIO_PIN_5, GPIO_PIN_SET);
}

/*===============================================================================================*/
/*                                SPI Transmission Callbacks                                     */
/*===============================================================================================*/

void HAL_SPI_RxCpltCallback(SPI_HandleTypeDef *hspi) {
    if (hspi->Instance == SPI5) {
        transfer_complete = true;
    }
}
/*===============================================================================================*/

void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *hspi) {
    if (hspi->Instance == SPI5) {
        transfer_complete = true;
    }
}
/*===============================================================================================*/
/****** SPI READ AND WRITE FUNCTIONS FOR AD9153 METERING ******/
// Write 16-bit data to AD9153
static void AD9153Write16(uint16_t RegAdrs, uint16_t CMD) {
    uint8_t TransmitData[4];

    RegAdrs = (uint16_t)((RegAdrs << 4) & 0xFFF0);
    TransmitData[0] = (uint8_t)((RegAdrs >> 8) & 0xFF);
    TransmitData[1] = (uint8_t)(RegAdrs & 0xFF);
    TransmitData[2] = (uint8_t)((CMD >> 8) & 0xFF);
    TransmitData[3] = (uint8_t)(CMD & 0xFF);

    cs_low();
    transfer_complete = false;
    HAL_SPI_Transmit_IT(&hspi5, TransmitData, sizeof(TransmitData));
    while (!transfer_complete) {}
    cs_high();
}
//======================================================================//
// Write 32-bit data to AD9153
static void AD9153Write32(uint16_t RegAdrs, uint32_t CMD) {
    uint8_t TransmitData[6];

    RegAdrs = (uint16_t)((RegAdrs << 4) & 0xFFF0);
    TransmitData[0] = (uint8_t)((RegAdrs >> 8) & 0xFF);
    TransmitData[1] = (uint8_t)(RegAdrs & 0xFF);
    TransmitData[2] = (uint8_t)((CMD >> 24) & 0xFF);
    TransmitData[3] = (uint8_t)((CMD >> 16) & 0xFF);
    TransmitData[4] = (uint8_t)((CMD >> 8) & 0xFF);
    TransmitData[5] = (uint8_t)(CMD & 0xFF);

    cs_low();
    transfer_complete = false;
    HAL_SPI_Transmit_IT(&hspi5, TransmitData, sizeof(TransmitData));
    while (!transfer_complete) {}
    cs_high();
}

//======================================================================//
// Read 32-bit data from AD9153
static uint32_t AD9153Read32(uint16_t RegAdrs) {
    uint32_t Rdataout = 0;
    uint8_t TransmitData[2];
    uint8_t Rxdata[4];

    RegAdrs = (uint16_t)(((RegAdrs << 4) & 0xFFF0) + 8);
    TransmitData[0] = (uint8_t)((RegAdrs >> 8) & 0xFF);
    TransmitData[1] = (uint8_t)(RegAdrs & 0xFF);

    cs_low();
    transfer_complete = false;
    HAL_SPI_Transmit_IT(&hspi5, TransmitData, sizeof(TransmitData));
    while (!transfer_complete) {}
    transfer_complete = false;
    HAL_SPI_Receive_IT(&hspi5, Rxdata, sizeof(Rxdata));
    while (!transfer_complete) {}
    cs_high();

    Rdataout = Rxdata[0] << 24 | Rxdata[1] << 16 | Rxdata[2] << 8 | Rxdata[3];
    return Rdataout;
}

//======================================================================//
// Read 16-bit data from AD9153
static uint16_t AD9153Read16(uint16_t RegAdrs) {
    uint16_t Rdataout;
    uint16_t TempAdrs;
    uint8_t Rxdata[2];
    uint8_t TransmitRegAdrs[2];

    TempAdrs = (uint16_t)(((RegAdrs << 4) & 0xFFF0) + 8);
    TransmitRegAdrs[0] = (uint8_t)((TempAdrs >> 8) & 0xFF);
    TransmitRegAdrs[1] = (uint8_t)(TempAdrs & 0xFF);

    cs_low();
    transfer_complete = false;
    HAL_SPI_Transmit_IT(&hspi5, TransmitRegAdrs, sizeof(TransmitRegAdrs));
    while (!transfer_complete) {}
    transfer_complete = false;
    HAL_SPI_Receive_IT(&hspi5, Rxdata, sizeof(Rxdata));
    while (!transfer_complete) {}
    cs_high();

    Rdataout = Rxdata[0] << 8 | Rxdata[1];
    return Rdataout;
}


//======================================================================//
/***********   AD9153 INIT  ***********/
void AD9153Init(void) {
    //# 1. Reset and initialize the AD9153 device
    AD9153_Reset_Sequence();

    //# 2. Enable the AD9153 and perform initial setup
    AD9153_Enable_Sequence();

    //# 3. If version check is successful, proceed with setup
    if (pid == 0x9153a) {
        printf("Version of Metering IC ===== %x\r\n", (unsigned int)pid);
        printf("<-------- Metering Okay -------->\r\n");

       //# 4. Perform configuration of the AD9153 registers
        AD9153_Configure();
        WatchDogRefresh();

        //# 5. Set up gain values and thresholds
        AD9153_Set_Gains_And_Thresholds();

        //# 6. Clear all interrupts
        AD9153_Clear_Interrupts();

        //# 7. Perform Voltage and Current Calibration
        VoltageCurrent_Calibration();
        HAL_Delay(50);
    }
    else {
        printf("<----- Metering SPI Communication Error ! ----->");
        Connector1.chargerstate = Faulted;
        Chrg1State.StateFlags |= DATAREADY;
        EvStatus.MeterStatus = Faulted;
    }
        WatchDogRefresh();
}
//======================================================================//
/***********   AD9153 Reset Sequence  ***********/
static void AD9153_Reset_Sequence(void) {
    Ad9153rst();
    HAL_Delay(200);
    cs_low();
    HAL_Delay(200);
    Ad9153En();
	WatchDogRefresh();
    HAL_Delay(200);
    cs_high();
    HAL_Delay(500);
    Ad9153rst();
    HAL_Delay(200);
    cs_low();
	WatchDogRefresh();
    HAL_Delay(200);
    Ad9153En();
    HAL_Delay(200);
    cs_high();
    HAL_Delay(500);
	WatchDogRefresh();
}
//======================================================================//
/***********   Enable Measurements and Check Version  ***********/
static void AD9153_Enable_Sequence(void) {
    AD9153Write16(Run, ADE9153A_RUN_ON);  // Enable measurements of ADCs
    HAL_Delay(100);
    pid = AD9153Read32(VERSION_PRODUCT);  // Read product version
}


//======================================================================//
/***********   AD9153 Configuration CT  ***********/
static void AD9153_Configure(void) {
    // Configure various AD9153 settings
    AD9153Write16(AI_PGAGAIN, 0x4);                // Configure PGA gain for Channel A
    AD9153Write32(BI_PGAGAIN, 0);                  // Channel B Gain set to 1
    AD9153Write32(CT_PHASE_DELAY, 0xFFE97889);     // Set Channel B Phase delay
    AD9153Write32(CT_CORNER, 1288464);
    AD9153Write32(CONFIG0, 0);                      // Set INTEN_BI for digital integrator on CT
    AD9153Write16(CONFIG1, ADE9153A_CONFIG1);
    AD9153Write16(CONFIG2, ADE9153A_CONFIG2);
    AD9153Write16(CONFIG3, ADE9153A_CONFIG3);
    AD9153Write16(ACCMODE, SELFREQ_50Hz | VARACC_SACC);
    AD9153Write32(VLEVEL, ADE9153A_VLEVEL);
    AD9153Write16(ZX_CFG, ADE9153A_ZX_CFG);
    AD9153Write32(Mask, ADE9153A_MASK);
    AD9153Write32(ACT_NL_LVL, ADE9153A_ACT_NL_LVL);
    AD9153Write32(REACT_NL_LVL, ADE9153A_REACT_NL_LVL);
    AD9153Write32(APP_NL_LVL, ADE9153A_APP_NL_LVL);
    AD9153Write16(COMPMODE, ADE9153A_COMPMODE);
    AD9153Write32(VDIV_RSMALL, ADE9153A_VDIV_RSMALL);
    AD9153Write16(EP_CFG, ADE9153A_EP_CFG);
    AD9153Write16(EGY_TIME, ADE9153A_EGY_TIME);
    AD9153Write16(TEMP_CFG, ADE9153A_TEMP_CFG);
}


/***********   AD9153 Configuration SHUNT  ***********/

//static void AD9153_Configure(void){
//	AD9153Write16(AI_PGAGAIN, ADE9153A_AI_PGAGAIN);
//	AD9153Write32(CONFIG0,ADE9153A_CONFIG0);
//	AD9153Write16(CONFIG1,ADE9153A_CONFIG1);
//	AD9153Write16(CONFIG2,ADE9153A_CONFIG2);
//	AD9153Write16(CONFIG3,ADE9153A_CONFIG3);
//	AD9153Write16(ACCMODE,ADE9153A_ACCMODE);
//	AD9153Write32(VLEVEL,ADE9153A_VLEVEL);
//	AD9153Write16(ZX_CFG,ADE9153A_ZX_CFG);
//	AD9153Write32(REG_MASK,ADE9153A_MASK);
//	AD9153Write32(ACT_NL_LVL,ADE9153A_ACT_NL_LVL);
//	AD9153Write32(REACT_NL_LVL,ADE9153A_REACT_NL_LVL);
//	AD9153Write32(APP_NL_LVL,ADE9153A_APP_NL_LVL);
//	AD9153Write16(COMPMODE,ADE9153A_COMPMODE);
//	AD9153Write32(VDIV_RSMALL,ADE9153A_VDIV_RSMALL);
//	AD9153Write16(EP_CFG,ADE9153A_EP_CFG);
//	AD9153Write16(EGY_TIME,ADE9153A_EGY_TIME);
//	AD9153Write16(TEMP_CFG,ADE9153A_TEMP_CFG);
//	AD9153Write32(AIGAIN,(uint32_t)(-268435456));
//
//}

//======================================================================//
/***********   Set Gains and Thresholds  ***********/
static void AD9153_Set_Gains_And_Thresholds(void) {
    // Set manual gain values
    AD9153Write32(AVGAIN, AVGAIN_Manual);
    uint32_t BIgain = GetBIGain();
    uint32_t AIgain = GetAIGain();
    AD9153Write32(BIGAIN, BIgain);
    AD9153Write32(AIGAIN, AIgain);
    AD9153Write32(APGAIN, (uint32_t)-268435456);  // Set manual gain value for AIGAIN
    // Set threshold values
    AD9153Write32(SWELL_LVL, GetTHValue(250));
    AD9153Write32(DIP_LVL, GetTHValue(150));
    AD9153Write16(SWELL_CYC, 5);
    AD9153Write16(DIP_CYC, 5);
    AD9153Write32(OI_LVL, GetTHValue(6));  // Overcurrent threshold
}
//======================================================================//
/***********   Clear Interrupts  ***********/
static void AD9153_Clear_Interrupts(void) {
    AD9153Write32(Status, AD9153Read32(Status));  // Clear all interrupts
}

//======================================================================//
/*****/
EvcStatus Data;
static void VoltageCurrent_Calibration(void){

	Data.Voltage_calibration = AVGAIN_Manual;
	Data.Current_calibration = GetBIGain();

}
//======================================================================//
/**************  AD9153 Metering ******************/
void ReadEnergyRegs(EnergyRegs *Data)
{
    int32_t tempReg;
    float tempValue;

    tempReg = (int32_t) (AD9153Read32(AWATTHR_HI));
    Data->ActiveEnergyReg = tempReg; tempValue = (float)tempReg;
    tempValue = (float)((tempValue * CAL_ENERGY_CC )/ 1000000000);
    EvStatus.meterconsume = tempValue; //Energy in kWhr
    tempValue = (float)((tempValue * CAL_ENERGY_CC )/ 1000);
    Data->ActiveEnergyValue = tempValue;                //Energy in mWhr



    tempReg = (int32_t) (AD9153Read32(AFVARHR_HI));
    Data->FundReactiveEnergyReg = tempReg; tempValue = (float)tempReg;
    tempValue = (float)((tempValue * CAL_ENERGY_CC )/ 1000);
    Data->FundReactiveEnergyValue = tempValue;          //Energy in mVARhr

    tempReg = (int32_t) (AD9153Read32(AVAHR_HI));
    Data->ApparentEnergyReg = tempReg; tempValue = (float)tempReg;
    tempValue = (float)((tempValue * CAL_ENERGY_CC )/ 1000);
    Data->ApparentEnergyValue = tempValue;              //Energy in mVAhr
}
//======================================================================//
void ReadPowerRegs(PowerRegs *Data)
{
    int32_t tempReg;
    float tempValue;

    tempReg = (int32_t) (AD9153Read32(AWATT));
    Data->ActivePowerReg = tempReg; tempValue = (float)tempReg;
    tempValue = (float)(tempValue * CAL_POWER_CC / 1000);
    Data->ActivePowerValue = tempValue;                 //Power in mW

    //# calculate the power value in the watt
    EvStatus.PowervalInWatt = tempValue / 1000.0f;
    if (EvStatus.PowervalInWatt < 0) {
        EvStatus.PowervalInWatt *= -1;
    }

    tempReg = (int32_t) (AD9153Read32(AFVAR));
    Data->FundReactivePowerReg = tempReg; tempValue = (float)tempReg;
    tempValue = (float)(tempValue * CAL_POWER_CC / 1000);
    Data->FundReactivePowerValue = tempValue;           //Power in mVAR

    tempReg = (int32_t) (AD9153Read32(AVA));
    Data->ApparentPowerReg = tempReg; tempValue = (float)tempReg;
    tempValue = (float)(tempValue * CAL_POWER_CC / 1000);
    Data->ApparentPowerValue = tempValue;               //Power in mVA
}
//======================================================================//
void ReadRMSRegs(RMSRegs *Data)
{
    int32_t tempReg;
    float tempValue;
    tempReg = (int32_t) (AD9153Read32(BIRMS));
    Data->CurrentRMSReg = tempReg;   tempValue = (float)tempReg;
    tempValue = (float)(tempValue / 1000);  //RMS in mA
    Data->CurrentRMSValue = tempValue;

    /*SHUNT*/
/*
    int32_t tempReg;
    float tempValue;
    tempReg = (int32_t) (AD9153Read32(AIRMS));
    Data->CurrentRMSReg = tempReg;   tempValue = (float)tempReg;
    tempValue = (float)(tempValue / 1000);  //RMS in mA
    Data->CurrentRMSValue = tempValue*CAL_IRMS_CC/1000;
*/

    tempReg = (int32_t) (AD9153Read32(AVRMS));
    Data->VoltageRMSReg = tempReg;  tempValue = (float)tempReg;
    tempValue = (float)(tempValue  / 1000);     //RMS in mV
    Data->VoltageRMSValue = tempValue;

    tempReg = (int32_t) (AD9153Read32(AIRMS));
    tempValue = (float)tempReg;
    tempValue = (float)(tempValue / 1000);  //RMS in mA
    Data->CHACurrent = tempValue;
}
//======================================================================//
void ReadHalfRMSRegs(HalfRMSRegs *Data)
{
    int32_t tempReg;
    float tempValue;

    tempReg = (int32_t) (AD9153Read32(AIRMS_OC));
    Data->HalfCurrentRMSReg = tempReg; tempValue = (float)tempReg;
    tempValue = (float)(tempValue * CAL_IRMS_CC / 1000);    //Half-RMS in mA
    Data->HalfCurrentRMSValue = tempValue;

    tempReg = (int32_t) (AD9153Read32(AVRMS_OC));
    Data->HalfVoltageRMSReg = tempReg; tempValue = (float)tempReg;
    tempValue = (float)(tempValue * CAL_VRMS_CC / 1000);    //Half-RMS in mV
    Data->HalfVoltageRMSValue = tempValue;
}
//======================================================================//
void ReadPQRegs(PQRegs *Data)
{
    int32_t tempReg;
    uint16_t temp;
    float mulConstant;
    float tempValue;

    tempReg = (int32_t)(AD9153Read32(APF)); //Read PF register
    Data->PowerFactorReg = tempReg;
    tempValue = (float)tempReg / (float)134217728;//120518041;//134217728; //120518041; //120518041;//Calculate PF
    if(tempValue >= 1){ tempValue = 1.00; }
    Data->PowerFactorValue = tempValue;

    tempReg = (int32_t) (AD9153Read32(APERIOD)); //Read PERIOD register
    Data->PeriodReg = tempReg;
    tempValue = (float)(4000 * 65536) / (float)(tempReg + 1); //Calculate Frequency
    Data->FrequencyValue = tempValue;

    temp = AD9153Read16(ACCMODE); //Read frequency setting register
    if((temp & 0x0010) > 0){
        mulConstant = (float)0.02109375;  //multiplier constant for 60Hz system
    }else{
        mulConstant = (float)0.017578125; //multiplier constant for 50Hz system
    }

    tempReg = (int16_t )(AD9153Read16(ANGL_AV_AI)); //Read ANGLE register
    Data->AngleReg_AV_AI = tempReg; tempValue = (float)tempReg;
    tempValue = (float)(tempValue * mulConstant);  //Calculate Angle in degrees
    Data->AngleValue_AV_AI = tempValue;
}
//======================================================================//
void ReadAcalRegs(AcalRegs *Data)
{
    int32_t tempReg;
    float tempValue;

    tempReg = (int32_t) (AD9153Read32(MS_ACAL_AICC)); //Read AICC register
    Data->AcalAICCReg = tempReg;
    tempValue = (float)tempReg / (float)2048; //Calculate Conversion Constant (CC)
    Data->AICC = tempValue;
    tempReg = (int32_t) (AD9153Read32(MS_ACAL_AICERT)); //Read AICERT register
    Data->AcalAICERTReg = tempReg;

    tempReg = (int32_t) (AD9153Read32(MS_ACAL_AVCC)); //Read AVCC register
    Data->AcalAVCCReg = tempReg;
    tempValue = (float)tempReg / (float)2048; //Calculate Conversion Constant (CC)
    Data->AVCC = tempValue;
    tempReg = (int32_t) (AD9153Read32(MS_ACAL_AVCERT)); //Read AICERT register
    Data->AcalAVCERTReg = tempReg;

}
//======================================================================//
/*
Description: Start auto-calibration on the respective channel
Input: -
Output: Did it start correctly?
*/
uint8_t StartAcal_AINormal()
{
    uint32_t ready = 0;
    int waitTime = 0;
    ready = AD9153Read32(MS_STATUS_CURRENT);                //Read system ready bit
    while((ready & 0x00000001) == 0)
    {
        if(waitTime > 11){ return false; } HAL_Delay(100);  waitTime++;
    }
    AD9153Write32(MS_ACAL_CFG, 0x00000013);
    return true;
}
//======================================================================//
uint8_t StartAcal_AITurbo()
{
    uint32_t ready = 0;
    int waitTime = 0;

    while((ready & 0x00000001) == 0)
    {
        ready = AD9153Read32(MS_STATUS_CURRENT);        //Read system ready bit
        if(waitTime > 15){ return false;  } HAL_Delay(100); waitTime++;
    }
    AD9153Write32(MS_ACAL_CFG, 0x00000017);
    return true;
}
//======================================================================//
uint8_t StartAcal_AV()
{
    uint32_t ready = 0;
    int waitTime = 0;

    while((ready & 0x00000001) == 0)
    {
        ready = AD9153Read32(MS_STATUS_CURRENT);        //Read system ready bit
        if(waitTime > 15){ return false;  } HAL_Delay(100); waitTime++;
    }
    AD9153Write32(MS_ACAL_CFG, 0x00000043);
    return true;
}
//======================================================================//
void StopAcal()
{
    AD9153Write32(MS_ACAL_CFG, 0x00000000);
}
//======================================================================//
void ApplyAcal(float AICC, float AVCC)
{
    int32_t AIg;
    int32_t AVg;

    AIg = (int32_t)((AICC / (CAL_IRMS_CC * 1000) - 1) * 134217728);
    AVg = (int32_t)((AVCC / (CAL_VRMS_CC * 1000) - 1) * 134217728);

    AD9153Write32(AIGAIN, (uint32_t)AIg);
    AD9153Write32(AVGAIN, (uint32_t) AVg);
}

/*
Description: Starts a new acquisition cycle. Waits for constant time and returns register value and temperature in Degree Celsius
Input:  Structure name
Output: Register reading and temperature value in Degree Celsius
*/
//======================================================================//
void  ReadTemperature(Temperature * Data)
{
    uint32_t trim;
    uint16_t gain;
    uint16_t offset;
    uint16_t tempReg;
    float tempValue;

    AD9153Write16(TEMP_CFG,ADE9153A_TEMP_CFG);//Start temperature acquisition cycle
    //HAL_Delay(10); //HAL_Delay of 2ms. Increase HAL_Delay if TEMP_TIME is changed

    trim = AD9153Read32(TEMP_TRIM);
    gain = (trim & 0xFFFF);  //Extract 16 LSB
    offset = (uint16_t) ((trim >> 16) & 0xFFFF); //Extract 16 MSB
    tempReg = AD9153Read16(TEMP_RSLT);  //Read Temperature result register
	tempValue = ((float)offset / 32.00) - ((float)tempReg * (float)gain/(float)131072);

    Data->TemperatureReg = tempReg;
    Data->TemperatureVal = tempValue - 1000;
}
//======================================================================//
uint32_t GetBIGain(void)
{
    double iGain = (((0.01341105 * 2500)/RBURDEN) - 1)*134217728;
    return (uint32_t)iGain;
}
//======================================================================//
uint32_t GetAIGain(void)
{
    double RStrip = 0.2;
    double iGain = (((0.01341105)/RStrip * 32) - 1)*134217728;
    return (uint32_t)iGain;
}
//======================================================================//
uint32_t GetTHValue(double inputValue)
{
    double thlvl = 0.03125*inputValue*1000000;
    return (uint32_t)thlvl;
}

//======================================================================//
uint16_t TimerCounter = 0;
void ReadEnergyData(void){

    static float tcurrentval = 0;
    static float tvoltageval = 0;
    static float tpfval = 0;
    static uint16_t ttempval = 0;
    static uint8_t avgcnt = 0;
    static float LastusedPowerval = 0;
    static uint32_t Ad9153statausreg = 0;


    Ad9153statausreg = AD9153Read32(Status);
   if(Ad9153statausreg & 0x100){ ReadEnergyRegs(&energyVals);}
   AD9153Write32(Status,Ad9153statausreg);
  /*-------------------------------------------------------------------*/
   if(EvStatus.MeterStatus == stsMeterStart){
    if(EvStatus.TotalpowerConsume != LastusedPowerval){
    	LastusedPowerval = EvStatus.TotalpowerConsume;
    	SavePowerUsed(EvStatus.TotalpowerConsume);
    }
   }
   /*-------------------------------------------------------------------*/

    HAL_RTC_GetTime(&hrtc, &Time, RTC_FORMAT_BIN);
    ReadPowerRegs(&powerVals);
    ReadRMSRegs(&rmsVals);
    ReadPQRegs(&pqVals);
    ReadTemperature(&tempVal);

    // Convert raw readings
    EvStatus.Temperature = tempVal.TemperatureVal;

    float RmsVoltageval   = rmsVals.VoltageRMSValue / 1000.0f;
    float RmsCurrentval   = rmsVals.CurrentRMSValue / 1000.0f;

    EvStatus.RMSvoltage   = RmsVoltageval;
    EvStatus.RMScurrent   = RmsCurrentval;
    EvStatus.PowerFactorvalue = pqVals.PowerFactorValue;

    // Accumulate for averaging
    tcurrentval += EvStatus.RMScurrent;
    tvoltageval += EvStatus.RMSvoltage;
    tpfval      += EvStatus.PowerFactorvalue;
    ttempval    += EvStatus.Temperature;

    avgcnt++;



    if(avgcnt >= 4)
    {
        avgcnt = 0;

        // --- Apply averaging ---
        float avgCurrent = tcurrentval / 4.0f;   // Raw average
        float avgVoltage = tvoltageval / 4.0f;

        // --- Format Precision ---
        EvStatus.MeterCurrent = (float)((int)(avgCurrent * 100.0f)) / 100.0f;
        EvStatus.MeterVoltage = (float)((int)(avgVoltage * 10000.0f)) / 10000.0f;
        EvStatus.Meterpowerfactor = (tpfval / 4.0f) * -1.0f;
        EvStatus.RealTimePowerPower = EvStatus.MeterVoltage * EvStatus.MeterCurrent;

        if(EvStatus.RealTimePowerPower < 0)
            EvStatus.RealTimePowerPower = -EvStatus.RealTimePowerPower;

        tcurrentval = 0;
        tvoltageval = 0;
        tpfval = 0;
        ttempval = 0;
    }







      //# Metering Calibration with transformer


/*
        if(avgcnt >= 4)
        {
            avgcnt = 0;

            // --- Apply averaging ---
            float avgCurrent = tcurrentval / 4.0f;   // Raw average
            float avgVoltage = tvoltageval / 4.0f;
            float correctedVoltage = (avgVoltage * 4.65f) + 33.7f;

            // --- Format Precision ---
            EvStatus.MeterCurrent = (float)((int)(avgCurrent * 100.0f)) / 100.0f;
            EvStatus.MeterVoltage = (float)((int)(correctedVoltage * 10000.0f)) / 10000.0f;
            EvStatus.Meterpowerfactor = (tpfval / 4.0f) * -1.0f;
            EvStatus.RealTimePowerPower = EvStatus.MeterVoltage * EvStatus.MeterCurrent;

            if(EvStatus.RealTimePowerPower < 0)
                EvStatus.RealTimePowerPower = -EvStatus.RealTimePowerPower;

            tcurrentval = 0;
            tvoltageval = 0;
            tpfval = 0;
            ttempval = 0;
        }

*/







    // ---------------------------------------------
    Connector1.ACcurrent = MeterData.ACcurrent;
    Connector1.ACvoltage = MeterData.ACvoltage;
    Connector1.current   = MeterData.ACcurrent;

    /*--------------------------------------------------------------------------------------------------*/
#if MeterDebug
        printf("\nTime: %02d:%02d:%02d",
               Time.Hours, Time.Minutes, Time.Seconds);
        printf("Temperature: %.2f °C\n\r", tempVal.TemperatureVal);
        printf("Voltage: %.2f V\n\r", EvStatus.MeterVoltage);
        printf("Current: %.2f A\n\r", EvStatus.MeterCurrent);
        printf("Power Factor: %.2f\n\r", EvStatus.PowerFactorvalue);
#endif
     CounterMeterData = 0;
     WatchDogRefresh();
}
//======================================================================//
float CalculateEnergyAmountToPay(float kwh_used, float rate_per_kwh)
{
    /*--------------------Energy used Pay------------------------*/
	float amount = kwh_used * rate_per_kwh;
    amount = (float)((int)(amount * 100.0f)) / 100.0f;
    return amount;
}


//======================================================================//
void WaitSec(uint32_t secs)
{
    uint32_t stick ,gTick = HAL_GetTick();
    stick = HAL_GetTick();  secs *= 1000;
    while((HAL_GetTick() - gTick) < secs)
    {
        if((HAL_GetTick() - stick) >= 1000){   stick = HAL_GetTick();   }
    }
}

void doAutoCalibration(void){

	long Igain = -167642190;
	long Vgain = 0;
    printf("<--------------- Calibrating Metering Please Wait  -------->\n\r");
    HAL_Delay(250);
    StartAcal_AV(); WaitSec(40); StopAcal();
    HAL_Delay(50); ReadAcalRegs(&acalVals);
    AD9153Write32(AIGAIN,(uint32_t)Igain);
    AD9153Write32(AVGAIN, (uint32_t)Vgain);
    HAL_Delay(250);
    printf("<--------------- Calibration Complete -------------------->\n\r");
}


static void SavePowerUsed(float value)
{
    uint8_t buffer[4];     // float is 4 bytes
    float readBack = 0.0f;

    memcpy(buffer, &value, sizeof(float));
    if(!ExtfErase(0x20, powerUsedCntAddr2))
    {
        printf("Erase failed at 0x%lX\r\n", (unsigned long)powerUsedCntAddr2);
        return;
    }
    ExtfWrite(buffer, powerUsedCntAddr2, sizeof(float));
    ExtfRead(buffer, powerUsedCntAddr2, sizeof(float));
    memcpy(&readBack, buffer, sizeof(float));


    memcpy(buffer, &value, sizeof(float));
    if(!ExtfErase(0x20, powerUsedCntAddr1))
    {
        printf("Erase failed at 0x%lX\r\n", (unsigned long)powerUsedCntAddr1);
        return;
    }
    ExtfWrite(buffer, powerUsedCntAddr1, sizeof(float));
    ExtfRead(buffer, powerUsedCntAddr1, sizeof(float));
    memcpy(&readBack, buffer, sizeof(float));

#if MeterDebug
    printf("Saved value: %.4f | Read back: %.4f\r\n", value, readBack);
#endif
}




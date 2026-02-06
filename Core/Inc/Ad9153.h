/*
 * Ad9153.h
 *
 *  Created on: Oct 1, 2024
 *      Author: Ankit
 */

#ifndef AD9153_H_
#define AD9153_H_

#include"main.h"


/* --Phase A current gain adjust. --*/
#define AIGAIN    0x000


/* --Phase A phase correction factor. --*/
#define APHASECAL    0x001


/* --Phase A voltage gain adjust. --*/
#define AVGAIN    0x002


/* --Phase A current rms offset for filter-based AIRMS calculation. --*/
#define AIRMS_OS    0x003


/* --Phase A voltage rms offset for filter-based AVRMS calculation. --*/
#define AVRMS_OS    0x004


/* --Phase A power gain adjust for AWATT, AVA, and AFVAR calculations. --*/
#define APGAIN    0x005


/* --Phase A total active power offset correction for AWATT calculation. --*/
#define AWATT_OS    0x006


/* --Phase A fundamental reactive power offset correction for AFVAR calculation.--*/
#define AFVAR_OS    0x007


/* --Phase A voltage rms offset for fast rms, AVRMS_OC calculation. --*/
#define AVRMS_OC_OS    0x008


/* --Phase A current rms offset for fast rms, AIRMS_OC calculation. --*/
#define AIRMS_OC_OS    0x009


/* --Phase B current gain adjust. --*/
#define BIGAIN    0x010


/* --Phase B correction factor. --*/
#define BPHASECAL    0x011


/* --Phase B current rms offset for filter-based BIRMS calculation. --*/
#define BIRMS_OS    0x013


/* --Phase B current rms offset for fast rms, BIRMS_OC calculation. --*/
#define BIRMS_OC_OS    0x019


/* --DSP configuration register. --*/
#define CONFIG0    0x020


/* --Nominal phase voltage rms used in the calculation of apparent
power, AVA, when the VNOMA_EN bit is set in the CONFIG0 register.--*/
#define VNOM    0x021


/* --Value used in the digital integrator algorithm. If the integrator is
turned on, with INTEN_BI equal to 1 in the CONFIG0 register, it is
recommended to leave this register at the default value.--*/
#define DICOEFF    0x022


/* --PGA gain for Current Channel B ADC. --*/
#define BI_PGAGAIN    0x023


/* --mSure autocalibration configuration register. --*/
#define MS_ACAL_CFG    0x030


/* --User input Current Channel A CC value for mSure initialization and
threshold calculation.--*/
#define MS_AICC_USER    0x045


/* --User input Current Channel B CC value for mSure initialization and
threshold calculation.--*/
#define MS_BICC_USER    0x046


/* --User input Voltage Channel CC value for mSure initialization and
threshold calculation.--*/
#define MS_AVCC_USER    0x047


/* --Phase delay of the CT used on Current Channel B. This register is
in 5.27 format and expressed in degrees.--*/
#define CT_PHASE_DELAY    0x049


/* --Corner frequency of the CT. This value is calculated from the
CT_PHASE_DELAY value.--*/
#define CT_CORNER    0x04A


/* --This register holds the resistance value, in Ω, of the small resistor
in the resistor divider.--*/
#define VDIV_RSMALL    0x04C


/* --Instantaneous Current Channel A waveform processed by the DSP
at 4 kSPS.--*/
#define AI_WAV    0x200


/* --Instantaneous voltage channel waveform processed by the DSP
at 4 kSPS.--*/
#define AV_WAV    0x201


/* --Phase A filter-based current rms value updated at 4 kSPS. --*/
#define AIRMS    0x202


/* --Phase A filter-based voltage rms value updated at 4 kSPS. --*/
#define AVRMS    0x203


/* --Phase A low-pass filtered total active power updated at 4 kSPS. --*/
#define AWATT    0x204


/* --Phase A total apparent power updated at 4 kSPS. --*/
#define AVA    0x206


/* --Phase A fundamental reactive power updated at 4 kSPS. --*/
#define AFVAR    0x207


/* --Phase A power factor updated at 1.024 sec. --*/
#define APF    0x208


/* --Phase A current fast rms calculation; one cycle rms updated every
half cycle.--*/
#define AIRMS_OC    0x209


/* --Phase A voltage fast rms calculation; one cycle rms updated every
half cycle.--*/
#define AVRMS_OC    0x20A


/* --Instantaneous Phase B Current Channel waveform processed by
the DSP at 4 kSPS.--*/
#define BI_WAV    0x210


/* --Phase B filter-based current rms value updated at 4 kSPS. --*/
#define BIRMS    0x212


/* --Phase B Current fast rms calculation; one cycle rms updated every
half cycle.--*/
#define BIRMS_OC    0x219


/* --Current Channel A mSure CC estimation from autocalibration. --*/
#define MS_ACAL_AICC    0x220


/* --Current Channel A mSure certainty of autocalibration. --*/
#define MS_ACAL_AICERT    0x221


/* --Current Channel B mSure CC estimation from autocalibration. --*/
#define MS_ACAL_BICC    0x222


/* --Current Channel B mSure certainty of autocalibration. --*/
#define MS_ACAL_BICERT    0x223


/* --Voltage channel mSure CC estimation from autocalibration. --*/
#define MS_ACAL_AVCC    0x224


/* --Voltage channel mSure certainty of autocalibration. --*/
#define MS_ACAL_AVCERT    0x225


/* --The MS_STATUS_CURRENT register contains bits that reflect the
present state of the mSure system.--*/
#define MS_STATUS_CURRENT    0x240


/* --This register indicates the version of the ADE9153B DSP after the
user writes run = 1 to start measurements.--*/
#define VERSION_DSP    0x241


/* --This register indicates the version of the product being used. --*/
#define VERSION_PRODUCT    0x242


/* --Phase A accumulated total active power, updated after PWR_TIME
4 kSPS samples.--*/
#define AWATT_ACC    0x39D


/* --Phase A accumulated total active energy, least significant bits
(LSBs). Updated according to the settings in the EP_CFG and
EGY_TIME registers.--*/
#define AWATTHR_LO    0x39E


/* --Phase A accumulated total active energy, most significant bits
(MSBs). Updated according to the settings in the EP_CFG and
EGY_TIME registers.--*/
#define AWATTHR_HI    0x39F


/* --Phase A accumulated total apparent power, updated after
PWR_TIME 4 kSPS samples.--*/
#define AVA_ACC    0x3B1


/* --Phase A accumulated total apparent energy, LSBs. Updated
according to the settings in the EP_CFG and EGY_TIME registers.--*/
#define AVAHR_LO    0x3B2


/* --Phase A accumulated total apparent energy, MSBs. Updated
according to the settings in the EP_CFG and EGY_TIME registers.--*/
#define AVAHR_HI    0x3B3


/* --Phase A accumulated fundamental reactive power. Updated after
PWR_TIME 4 kSPS samples.--*/
#define AFVAR_ACC    0x3BB


/* --Phase A accumulated fundamental reactive energy, LSBs. Updated
according to the settings in the EP_CFG and EGY_TIME registers.--*/
#define AFVARHR_LO    0x3BC


/* --Phase A accumulated fundamental reactive energy, MSBs. Updated
according to the settings in the EP_CFG and EGY_TIME registers.--*/
#define AFVARHR_HI    0x3BD


/* --Accumulated positive total active power from the AWATT register;
updated after PWR_TIME 4 kSPS samples.--*/
#define PWATT_ACC    0x3EB


/* --Accumulated negative total active power from the AWATT
register; updated after PWR_TIME 4 kSPS samples.--*/
#define NWATT_ACC    0x3EF


/* --Accumulated positive fundamental reactive power from the
AFVAR register, updated after PWR_TIME 4 kSPS samples.--*/
#define PFVAR_ACC    0x3F3


/* --Accumulated negative fundamental reactive power from the
AFVAR register, updated after PWR_TIME 4 kSPS samples.--*/
#define NFVAR_ACC    0x3F7


/* --Current peak register. --*/
#define IPEAK    0x400


/* --Voltage peak register. --*/
#define VPEAK    0x401


/* --Tier 1 interrupt status register. --*/
#define Status    0x402


/* --Tier 1 interrupt enable register. --*/
#define Mask    0x405


/* --Overcurrent RMS_OC detection threshold level. --*/
#define OI_LVL    0x409


/* --Phase A overcurrent RMS_OC value. If overcurrent detection on this
channel is enabled with OIA_EN in the CONFIG3 register and
AIRMS_OC is greater than the OILVL threshold, this value is updated.--*/
#define OIA    0x40A


/* --Phase B overcurrent RMS_OC value. See the OIA description. --*/
#define OIB    0x40B


/* ----*/
#define USER_PERIOD    0x40E


/* --Register used in the algorithm that computes the fundamental
reactive power.--*/
#define VLEVEL    0x40F


/* --Voltage RMS_OC dip detection threshold level. --*/
#define DIP_LVL    0x410


/* --Phase A voltage RMS_OC value during a dip condition. --*/
#define DIPA    0x411


/* --Voltage RMS_OC swell detection threshold level. --*/
#define SWELL_LVL    0x414


/* --Phase A voltage RMS_OC value during a swell condition. --*/
#define SWELLA    0x415


/* --Line period on the Phase A voltage. --*/
#define APERIOD    0x418


/* --No load threshold in the total active power datapath. --*/
#define ACT_NL_LVL    0x41C


/* --No load threshold in the fundamental reactive power datapath. --*/
#define REACT_NL_LVL    0x41D


/* --No load threshold in the total apparent power datapath. --*/
#define APP_NL_LVL    0x41E


/* --Phase no load register. --*/
#define PHNOLOAD    0x41F


/* --Sets the maximum output rate from the digital to frequency
converter of the total active power for the CF calibration pulse
output. It is recommended to leave this at WTHR = 0x00100000.--*/
#define WTHR    0x420


/* --See WTHR. It is recommended to leave this at VARTHR = 0x00100000. --*/
#define VARTHR    0x421


/* --See WTHR. It is recommended to leave this value at VATHR =
0x00100000.--*/
#define VATHR    0x422


/* --This register holds the data read or written during the last 32-bit
transaction on the SPI port.--*/
#define LAST_DATA_32    0x423


/* --Set to 0xE5 for CT_PHASE_DELAY measurement; otherwise, the
value must be 0xE4.--*/
#define CT_PHASE_MEAS    0x424


/* --CF calibration pulse width configuration register. --*/
#define CF_LCFG    0x425


/* --Temperature sensor gain and offset, calculated during the
manufacturing process.--*/
#define TEMP_TRIM    0x471


/* --Chip identification, 32 MSBs. --*/
#define CHIP_ID_HI    0x472


/* --Chip identification, 32 LSBs. --*/
#define CHIP_ID_LO    0x473


/* --Write this register to 1 to start the measurements. --*/
#define Run    0x480


/* --Configuration Register 1. --*/
#define CONFIG1    0x481


/* --Time between positive to negative zero crossings on Phase A
voltage and current.--*/
#define ANGL_AV_AI    0x485


/* --Time between positive to negative zero crossings on Phase A and
Phase B currents.--*/
#define ANGL_AI_BI    0x488


/* --Voltage RMS_OC dip detection cycle configuration. --*/
#define DIP_CYC    0x48B


/* --Voltage RMS_OC swell detection cycle configuration. --*/
#define SWELL_CYC    0x48C


/* --CFx configuration register. --*/
#define CFMODE    0x490


/* --Computation mode register. Set this register to 0x0005. --*/
#define COMPMODE    0x491


/* --Accumulation mode register. --*/
#define ACCMODE    0x492
#define SELFREQ_50Hz    0
#define SELFREQ_60Hz    0x10
#define VARACC_SACC     0
#define VARACC_AACC     4
#define VARACC_PACC     8
#define VARACC_NACC     0xC

/* --Configuration Register 3 for configuration of power quality settings. --*/
#define CONFIG3    0x493


/* --CF1 denominator register. --*/
#define CF1DEN    0x494


/* --CF2 denominator register. --*/
#define CF2DEN    0x495


/* --Zero-crossing timeout configuration register. --*/
#define ZXTOUT    0x498


/* --Voltage channel zero-crossing threshold register. --*/
#define ZXTHRSH    0x499


/* --Zero-crossing detection configuration register. --*/
#define ZX_CFG    0x49A


/* --Power sign register. --*/
#define PHSIGN    0x49D


/* --This register holds the CRC of the configuration registers. --*/
#define CRC_RSLT    0x4A8


/* --The register holds the 16-bit CRC of the data sent out on the MOSI/RX
pin during the last SPI register read.--*/
#define CRC_SPI    0x4A9


/* --This register holds the data read or written during the last 16-bit
transaction on the SPI port. When using UART, this register holds
the lower 16 bits of the last data read or write.--*/
#define LAST_DATA_16    0x4AC


/* --This register holds the address and the read/write operation
request (CMD_HDR) for the last transaction on the SPI port.--*/
#define LAST_CMD    0x4AE


/* --Configuration Register 2. This register controls the high-pass filter
(HPF) corner and the user period select--*/
#define CONFIG2    0x4AF


/* --Energy and power accumulation configuration. --*/
#define EP_CFG    0x4B0


/* --Power update time configuration. --*/
#define PWR_TIME    0x4B1


/* --Energy accumulation update time configuration. --*/
#define EGY_TIME    0x4B2


/* --This register forces an update of the CRC of configuration registers. --*/
#define CRC_FORCE    0x4B4


/* --Temperature sensor configuration register. --*/
#define TEMP_CFG    0x4B6


/* --Temperature measurement result. --*/
#define TEMP_RSLT    0x4B7


/* --This register configures the PGA gain for Current Channel A. --*/
#define AI_PGAGAIN    0x4B9


/* --This register enables the configuration lock feature. --*/
#define WR_LOCK    0x4BF


/* --The Tier 2 status register for the autocalibration mSure system
related interrupts. Any bit set in this register causes the
corresponding bit in the status register to be set. This register is
cleared on a read and all bits are reset. If a new status bit arrives
on the same clock on which the read occurs, the new status bit
remains set; in this way, no status bit is missed.--*/
#define MS_STATUS_IRQ    0x4C0


/* --Tier 2 status register for power quality event related interrupts.
See the MS_STATUS_IRQ description.--*/
#define EVENT_STATUS    0x4C1


/* --Tier 2 status register for chip error related interrupts. See the
MS_STATUS_IRQ description.--*/
#define CHIP_STATUS    0x4C2


/* --This register switches the UART Baud rate between 4800 Baud
and 115,200 Baud. Writing a value of 0x0052 sets the Baud rate to
115,200 Baud; any other value maintains a Baud rate of 4800.--*/
#define UART_BAUD_SWITCH    0x4DC


/* --Version of the ADE9153B IC. --*/
#define Version    0x4FE


/* --SPI burst read accessible registers organized functionally. See AI_WAV. --*/
#define AI_WAV_1    0x600


/* --SPI burst read accessible registers organized functionally. See
AV_WAV.--*/
#define AV_WAV_1    0x601


/* --SPI burst read accessible registers organized functionally. See BI_WAV. --*/
#define BI_WAV_1    0x602


/* --SPI burst read accessible registers organized functionally. See AIRMS. --*/
#define AIRMS_1    0x604


/* --SPI burst read accessible registers organized functionally. See BIRMS. --*/
#define BIRMS_1    0x605


/* --SPI burst read accessible registers organized functionally. See AVRMS. --*/
#define AVRMS_1    0x606


/* --SPI burst read accessible registers organized functionally. See AWATT. --*/
#define AWATT_1    0x608


/* --SPI burst read accessible registers organized functionally. See AFVAR. --*/
#define AFVAR_1    0x60A


/* --SPI burst read accessible registers organized functionally. See AVA. --*/
#define AVA_1    0x60C


/* --SPI burst read accessible registers organized functionally. See APF. --*/
#define APF_1    0x60E


/* --SPI burst read accessible registers organized by phase. See AI_WAV. --*/
#define AI_WAV_2    0x610


/* --SPI burst read accessible registers organized by phase. See AV_WAV. --*/
#define AV_WAV_2    0x611


/* --SPI burst read accessible registers organized by phase. See AIRMS. --*/
#define AIRMS_2    0x612


/* --SPI burst read accessible registers organized by phase. See AVRMS. --*/
#define AVRMS_2    0x613


/* --SPI burst read accessible registers organized by phase. See AWATT. --*/
#define AWATT_2    0x614


/* --SPI burst read accessible registers organized by phase. See AVA. --*/
#define AVA_2    0x615


/* --SPI burst read accessible registers organized by phase. See AFVAR. --*/
#define AFVAR_2    0x616


/* --SPI burst read accessible registers organized by phase. See APF. --*/
#define APF_2    0x617


/* --SPI burst read accessible registers organized by phase. See BI_WAV. --*/
#define BI_WAV_2    0x618


/* --SPI burst read accessible registers organized by phase. See BIRMS--*/
#define BIRMS_2   0x61A

/* --Tier 1 interrupt enable register. --*/
#define REG_MASK    0x405



/* Configuration Registers */
#define ADE9153A_AI_PGAGAIN 0x000C      /*Signal on IAN, current channel gain=16x  -> 0x000A , gain=32x -> 0x000C */
#define ADE9153A_CONFIG0 0x00000000     /*Datapath settings at default*/
#define ADE9153A_CONFIG1 0x0300         /*Chip settings at default*/
#define ADE9153A_CONFIG2 0x0C00         /*High-pass filter corner, fc=0.625Hz*/
#define ADE9153A_CONFIG3 0x0002         /*Peak and overcurrent settings*/
#define ADE9153A_ACCMODE 0x0010         /*Energy accumulation modes, Bit 4, 0 for 50Hz, 1 for 60Hz*/

#define ADE9153A_VLEVEL 0x002C11E8      /*Assuming Vnom=1/2 of fullscale*/
#define ADE9153A_ZX_CFG 0x0000          /*ZX low-pass filter select*/
#define ADE9153A_MASK 0x40000000        /*Enable EGYRDY interrupt 0x00000100*/

#define ADE9153A_ACT_NL_LVL 0x000033C8
#define ADE9153A_REACT_NL_LVL 0x000033C8
#define ADE9153A_APP_NL_LVL 0x000033C8

/* Constant Definitions */
#define ADE9153A_RUN_ON 0x0001          /*DSP On*/

#define ADE9153A_COMPMODE 0x0005        /*Initialize for proper operation*/

#define ADE9153A_VDIV_RSMALL 0x03E8     /*Small resistor on board is 1kOhm=0x3E8*/

/* Energy Accumulation Settings */
#define ADE9153A_EP_CFG 0x0003          /*Energy accumulation configuration*/
#define ADE9153A_EGY_TIME 0x0F9F        /*Accumulate energy for 4000 samples*/

/* Temperature Sensor Settings */
#define ADE9153A_TEMP_CFG 0x000C        /*Temperature sensor configuration*/

/* Ideal Calibration Values for ADE9153A Shield Based on Sensor Values */
//#define CAL_IRMS_CC     1.676385    // (uA/code) // 1.676385 // 0.838190
#define CAL_IRMS_CC     0.838316    // (uA/code)
#define CAL_VRMS_CC     13.41105    // (uV/code)
#define CAL_POWER_CC    1508.743    // (uW/code) Applicable for Active, reactive and apparent power
#define CAL_ENERGY_CC   0.858307    // (uWhr/xTHR_HI code)Applicable for Active, reactive and apparent energy
/*------------------------- Manual Calibration ----------------------------------------------------------------*/
#define AVGAIN_Manual   1811582986 // -> (((CAL_VRMS_CC * (R19+R20+R21+R22+R23))/1000)-1)*134217728
#define RBURDEN   9.89 // -> ((0.01341105*2500)/Rburden-1)*134217728
/*-----------------------------------------------------------*/



/*===============================================================================================*/
/*                            AD9153 Initialization Prototypes                                   */
/*===============================================================================================*/

static void AD9153_Reset_Sequence(void);
static void AD9153_Enable_Sequence(void);
static void AD9153_Configure(void);
static void AD9153_Set_Gains_And_Thresholds(void);
static void AD9153_Clear_Interrupts(void);
static void VoltageCurrent_Calibration(void);
static void SavePowerUsed(float value);
/****** Function & Prototypes  **********/
uint32_t GetBIGain(void);
uint32_t GetAIGain(void);
uint32_t GetTHValue(double inputValue);





/**************************************************************************
 Data Structures
 **************************************************************************/

typedef struct  {
    int32_t ActiveEnergyReg;
    int32_t FundReactiveEnergyReg;
    int32_t ApparentEnergyReg;
    float ActiveEnergyValue;
    float FundReactiveEnergyValue;
    float ApparentEnergyValue;
} EnergyRegs ;

typedef struct  {
    int32_t ActivePowerReg;
    float ActivePowerValue;
    int32_t FundReactivePowerReg;
    float FundReactivePowerValue;
    int32_t ApparentPowerReg;
    float ApparentPowerValue;
} PowerRegs;

typedef struct  {
    int32_t CurrentRMSReg;
    float CurrentRMSValue;
    float CHACurrent;
    int32_t VoltageRMSReg;
    float VoltageRMSValue;
} RMSRegs;

typedef struct  {
    int32_t HalfCurrentRMSReg;
    float HalfCurrentRMSValue;
    int32_t HalfVoltageRMSReg;
    float HalfVoltageRMSValue;
} HalfRMSRegs;

typedef struct  {
    int32_t PowerFactorReg;
    float PowerFactorValue;
    int32_t PeriodReg;
    float FrequencyValue;
    int32_t AngleReg_AV_AI;
    float AngleValue_AV_AI;
} PQRegs;

typedef struct  {
    int32_t AcalAICCReg;
    float AICC;
    int32_t AcalAICERTReg;
    int32_t AcalAVCCReg;
    float AVCC;
    int32_t AcalAVCERTReg;
} AcalRegs;

typedef struct  {
    uint16_t TemperatureReg;
    float TemperatureVal;
} Temperature ;


/***/

typedef struct {
	double Voltage_calibration;
	double Current_calibration;
}EvcStatus;

/****/
typedef enum { false = 0, true } bool;



//# Bool's Flag
_Bool transfer_complete = false;  // SPI transmission complete flag




#endif /* AD9153_H_ */

/*
 * EEPROM&Config.c
 *
 *  Created on: Nov 25, 2024
 *      Author: ANKIT
 */


#include"main.h"
#include "Variable.h"
#include "EEPROM.h"
#include"ChargerData.h"

meter_val meter_vals;

uint8_t EEPROMReadData[128];
uint8_t EEPROMWriteData[100];


void SetDefaultEEPROmConfiguration(void);

/*-----------------------------------------------------------------------------------*/

uint16_t bytestowrite (uint16_t size, uint16_t offset)
{
	if ((size+offset)<PAGE_SIZE) return size;
	else return PAGE_SIZE-offset;
}

/*-----------------------------------------------------------------------------------*/
void EEPROMRead(uint8_t * udbuff, uint8_t ReadAddress, uint16_t size)
{
 uint8_t Status;
 Status = HAL_I2C_Mem_Read(&hi2c2,0xA0,ReadAddress,I2C_MEMADD_SIZE_8BIT,udbuff,size,3000);
 if(Status == 0) {printf("<----  Address = %u, DATA = %s ---->\n",ReadAddress,udbuff);}
 else {printf("<----  DATA Not Found ---->\n");}
}

/*-----------------------------------------------------------------------------------*/
void EEPROMWrite(uint8_t * udbuff, uint8_t WrtAddress, uint16_t size)
{
 uint16_t i = 0 , ns = 0; uint8_t wbuf[8], wrp = WrtAddress;
 for(i = 0; i < size; i++)
 {
	 wbuf[ns] = udbuff[i]; ns++; wrp++;
	 if(!(wrp & 0x7))
	 {
		 HAL_I2C_Mem_Write(&hi2c2,0xA0,WrtAddress,I2C_MEMADD_SIZE_8BIT,wbuf,ns,1000); HAL_Delay(15);
		 ns = 0; WrtAddress = wrp;
	 }
 }
 if(ns > 0)
 {
	 HAL_I2C_Mem_Write(&hi2c2,0xA0,WrtAddress,I2C_MEMADD_SIZE_8BIT,wbuf,ns,1000); HAL_Delay(15);
 }
}

/*-----------------------------------------------------------------------------------*/
void EEPROM_Erase (uint16_t Address,uint16_t size)
{
	uint8_t data[size];  /*create a buffer to store the reset values*/
	memset(data,0xff,size);
	EEPROMWrite(data, Address , size);  /*write the data to the EEPROM*/
}

/*----------------------------------------------------------------------------------*/
void Init_EEPROM(void)
{
	TypeDefEEPROMConfig *pkt;
//	char logdata[256] = "\0";

	EEPROM_Read(3, 5, EEPROMReadData, sizeof(EEPROMConfiguration)); HAL_Delay(15);     // Read Data From EEPROM
    pkt=(TypeDefEEPROMConfig *)EEPROMReadData;
    EEPROMConfiguration = *pkt;

	if (EEPROMConfiguration.EEPROMConfVern != EEPROMConfigVersion)
	{
		printf("<---- Update Default EEPROM Configuration ---->\n");
		SetDefaultEEPROmConfiguration();
	}
	else
	{
		LocalEEPROMConfiguration.TotalMeterValue = EEPROMConfiguration.TotalMeterValue;

		printf("<---- EEPROM: LocalEEPROMConfiguration.M1_TMV = %.1f ---->\n",LocalEEPROMConfiguration.TotalMeterValue);
        meter_vals.mt_1 = EEPROMConfiguration.TotalMeterValue;

	}

	//## Save the EEPROM DATA


//	printf("\n<---- CalibrationKeyDetectionCount = %d ---->\n",EEPROMConfiguration.CalibrationKeyDetectionCount);
//	printf("<---- M1_CalibrationCount          = %d ---->\n",EEPROMConfiguration.M1_CalibrationCount);
//	printf("<---- Pricing                      = %d ---->\n",EEPROMConfiguration.Costing);
//	printf("<---- Reset Count                  = %d ---->\n",EEPROMConfiguration.ResetCount);   // Reset Counter
//	printf("<---- Fault Count                  = %d ---->\n",EEPROMConfiguration.FaultCount);   // Fault Counter
//	printf("<---- Reboot Count                 = %d ---->\n",EEPROMConfiguration.RebootCount);   // Reboot Counter
//	printf("<---- Firmware Update Count        = %d ---->\n",EEPROMConfiguration.FirmwareUpdateCount);   // Firmware Update Counter
//	printf("<---- StatusNotification Interval  = %u ---->\n",EEPROMConfiguration.DefaultInterval);   // Firmware Update Counter
//
//	sprintf(logdata,"CalibrationKeyDetectionCount = %d",EEPROMConfiguration.CalibrationKeyDetectionCount);  UpdateLogInSDCard((char *)logdata);
//	sprintf(logdata,"M1_CalibrationCount          = %d",EEPROMConfiguration.M1_CalibrationCount);           UpdateLogInSDCard((char *)logdata);
//	sprintf(logdata,"Pricing                      = %d",EEPROMConfiguration.Costing);                       UpdateLogInSDCard((char *)logdata);
//	sprintf(logdata,"Reset Count                  = %d",EEPROMConfiguration.ResetCount);                    UpdateLogInSDCard((char *)logdata);
//	sprintf(logdata,"Fault Count                  = %d",EEPROMConfiguration.FaultCount);                    UpdateLogInSDCard((char *)logdata);
//	sprintf(logdata,"Reboot Count                 = %d",EEPROMConfiguration.RebootCount);                   UpdateLogInSDCard((char *)logdata);
//	sprintf(logdata,"Firmware Update Count        = %d",EEPROMConfiguration.FirmwareUpdateCount);           UpdateLogInSDCard((char *)logdata);
//	sprintf(logdata,"StatusNotification Interval  = %u",EEPROMConfiguration.DefaultInterval);               UpdateLogInSDCard((char *)logdata);
//
//	PrimWebSock.OcppPrt = EEPROMConfiguration.P_OCPP_Ver;
//	SecWebSock.OcppPrt = EEPROMConfiguration.S_OCPP_Ver;
//
//	UpdateRebootCounter();
}


/*---------------------------------------------------------------------------------------------*/
void EEPROM_Write (uint16_t page, uint16_t offset, uint8_t *data, uint16_t size)
{
	uint16_t paddrposition = log(PAGE_SIZE)/log(2);

	uint16_t startPage = page;
	uint16_t endPage = page + ((size+offset)/PAGE_SIZE);
	uint16_t numofpages = (endPage-startPage) + 1;
	uint16_t pos=0;

	for (uint16_t i=0; i<numofpages; i++)
	{
		uint16_t MemAddress = startPage<<paddrposition | offset;
		uint16_t bytesremaining = bytestowrite(size, offset);

		HAL_I2C_Mem_Write(&hi2c2, EEPROM_ADDR, MemAddress, 2, &data[pos], bytesremaining, 1000);

		startPage += 1;  offset=0; size = size-bytesremaining;  pos += bytesremaining;

		HAL_Delay (5);
	}
}


/*------------------------------------------------------------------------------------------------*/
/*-----------------------------------------------------------------------------------*/
void EEPROM_Read (uint16_t page, uint16_t offset, uint8_t *data, uint16_t size)
{
	uint16_t paddrposition = log(PAGE_SIZE)/log(2);

	uint16_t startPage = page;
	uint16_t endPage = page + ((size+offset)/PAGE_SIZE);

	uint16_t numofpages = (endPage-startPage) + 1;
	uint16_t pos=0;

	for (uint16_t i=0; i<numofpages; i++)
	{
		uint16_t MemAddress = startPage<<paddrposition | offset;
		uint16_t bytesremaining = bytestowrite(size, offset);
		HAL_I2C_Mem_Read(&hi2c2, EEPROM_ADDR, MemAddress, 2, &data[pos], bytesremaining, 1000);
		startPage += 1; offset=0; size = size-bytesremaining; pos += bytesremaining;
	}
}

/*-----------------------------------------------------------------------------------*/
/*-----------------------------------------------------------------------------------*/
uint8_t UpdateOtherConfiguration(void)
{

	memset(EEPROMWriteData,0x00,sizeof(EEPROMWriteData));
	memcpy(EEPROMWriteData,&EEPROMConfiguration,sizeof(EEPROMConfiguration));

	memcpy(EEPROMWriteData,&EEPROMConfiguration,sizeof(EEPROMConfiguration));
	EEPROM_Write(3, 5, EEPROMWriteData, sizeof(EEPROMConfiguration));    // Write Data IN EEPROM   Page->3, Offset->5
	printf("<---- EEPROM Configuration Updated ----->\n");
	EEPROM_Read(3, 5, EEPROMReadData, sizeof(EEPROMConfiguration)); HAL_Delay(15);   // Read Data From EEPROM
	return 0;
}

/*-----------------------------------------------------------------------------------*/
/*-----------------------------------------------------------------------------------*/
void UpdateHardResetCounter(void)
{
	EEPROMConfiguration.ResetCount++;
	UpdateOtherConfiguration();
}
/*<----------------------------------------------------------------------------------->*/
/*<----------------------------------------------------------------------------------->*/

uint8_t ReadEEPROMConfiguration(void)
{
	TypeDefEEPROMConfig *pkt;
	EEPROM_Read(3, 5, EEPROMReadData, sizeof(EEPROMConfiguration)); HAL_Delay(15);     // Read Data From EEPROM
    pkt=(TypeDefEEPROMConfig *)EEPROMReadData;
    EEPROMConfiguration = *pkt;

    return 0;
}
/*-----------------------------------------------------------------------------------*/
/*-----------------------------------------------------------------------------------*/
void SetDefaultEEPROmConfiguration(void)
{
	EEPROMConfiguration.CalibrationKeyDetectionCount = 0;
	EEPROMConfiguration.Meter_CalibrationCount = 0;

	EEPROMConfiguration.EEPROMConfVern = EEPROMConfigVersion;   // Version
	EEPROMConfiguration.Dummy_2 = 0;
	EEPROMConfiguration.P_OCPP_Ver = 0;
	EEPROMConfiguration.S_OCPP_Ver = 0;
	EEPROMConfiguration.Dummy_5 = 0;
	EEPROMConfiguration.Dummy_7 = 0;
	/*********************************************************************************/
	EEPROMConfiguration.FlagReg.WebBasicAuth = 0;
	EEPROMConfiguration.FlagReg.WIFIEnable = SET;
	EEPROMConfiguration.FlagReg.GSMEnable = 0;
	EEPROMConfiguration.FlagReg.ETHEnable = 0;
	EEPROMConfiguration.FlagReg.D1Enable = 0;
	EEPROMConfiguration.FlagReg.D2Enable = 0;
	EEPROMConfiguration.FlagReg.D3Enable = 0;
	EEPROMConfiguration.FlagReg.D4Enable = 0;
	/*********************************************************************************/
	EEPROMConfiguration.GSMAcknowledgeTimeout = 2;  // 2 Seconds
	EEPROMConfiguration.CH1CurrentLimit = 80;
	EEPROMConfiguration.Costing = 0;  // Price
	EEPROMConfiguration.Dummy_11 = 0;
	EEPROMConfiguration.ResetCount = 0; // Reset Counter
	EEPROMConfiguration.FaultCount = 0; // Fault counter
	EEPROMConfiguration.RebootCount = 0; // Reboot counter
	EEPROMConfiguration.FirmwareUpdateCount = 0; // firmware update counter

	EEPROMConfiguration.Dummy_16 = 0;  // Total meter value
	EEPROMConfiguration.Dummy_17 = 123456789;
	EEPROMConfiguration.TxnId_ra = 0;
	EEPROMConfiguration.OTAState = 0;
	EEPROMConfiguration.OtaFlag = 0;
	EEPROMConfiguration.DoorFault = 0;
	EEPROMConfiguration.WireFault = 0;

	EEPROMConfiguration.Dummy_19 = 0;  // Meter 1 Calibration Value
//	EEPROMConfiguration.Dummy_20 = 0;  // Meter 2 Calibration Value
	EEPROMConfiguration.Dummy_21 = 0;
	EEPROMConfiguration.DefaultInterval = 30;

	EEPROMConfiguration.TotalMeterValue = 0;

	UpdateOtherConfiguration();
}

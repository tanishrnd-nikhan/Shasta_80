/*
 * EEPROM.h
 *
 *  Created on: Nov 25, 2024
 *      Author: Administrator
 */

#ifndef INCLUDES_EEPROM_H_
#define INCLUDES_EEPROM_H_

#include"stdio.h"
#include"main.h"
#include"string.h"

extern I2C_HandleTypeDef hi2c2;

extern uint8_t EEPROMReadData[128];
extern uint8_t EEPROMWriteData[100];

typedef struct
{
	float mt_1;
 }meter_val;
extern meter_val meter_vals;

// EEPROM ADDRESS (8bits)
#define EEPROM_ADDR 0xA0
// Define the Page Size and number of pages
#define PAGE_SIZE 64     // in Bytes
#define PAGE_NUM  512    // number of pages
#define EEPROMConfigVersion	0x06

/* Function & it's Prototypes */
void EEPROM_Read (uint16_t page, uint16_t offset, uint8_t *data, uint16_t size);
uint8_t UpdateOtherConfiguration(void);
uint8_t ReadEEPROMConfiguration(void);
void UpdateHardResetCounter(void);


#endif /* INCLUDES_EEPROM_H_ */

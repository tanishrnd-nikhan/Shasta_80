/*
 * ChargerData.c
 *
 *  Created on: Dec 9, 2024
 *      Author: Ankit
 */


#include"main.h"
#include"ChargerData.h"

Chrgerinfo Connector1 = {0};
uint8_t RS485PacketCounter = 0,
		RFID1PacketCounter = 0,
		RFID2PacketCounter = 0,
		RFID1_Status = 0,
		RFID2_Status = 0;



/***** Function & Prototype's ******/
static HAL_StatusTypeDef write_command(etCommand cmd);
static HAL_StatusTypeDef read_2bytes_crc(uint16_t *data);
static HAL_StatusTypeDef check_crc(uint8_t *data, uint8_t crc);
static float calc_temp(uint16_t raw);
static float calc_humi(uint16_t raw);



/*------------------------------------------------------------------------------------------------
              Main function to read temperature and humidity using SHTC3 sensor
------------------------------------------------------------------------------------------------*/
HAL_StatusTypeDef SHTC3_GetTempHumi(uint16_t *temp, uint16_t *humi)
{
    HAL_StatusTypeDef ret;
    uint16_t rawTemp, rawHumi;

    // Wake up the sensor (required if in sleep mode)
    ret = write_command(WAKEUP);
    HAL_Delay(1); // Datasheet recommends 240us delay, 1ms is safe

    // Send measurement command to start sensing (temperature first, clock stretching enabled)
    ret |= write_command(MEAS_T_RH_CLOCKSTR);
    HAL_Delay(15); // Max measurement time = ~12.1ms, add margin

    // Read temperature and humidity raw data (each 2 bytes + 1 CRC)
    ret |= read_2bytes_crc(&rawTemp);
    ret |= read_2bytes_crc(&rawHumi);

    // Put sensor to sleep to save power
    ret |= write_command(SLEEP);

    // Convert raw data to human-readable float values (°C and %RH)
    if (ret == HAL_OK) {
        *temp = calc_temp(rawTemp);
        *humi = calc_humi(rawHumi);
    }

    return ret;
}

/* ------------------------------------------------------------------------------------------------
         Sends a 16-bit command to SHTC3 over I2C (e.g., wakeup, sleep, measure)
 ------------------------------------------------------------------------------------------------*/
static HAL_StatusTypeDef write_command(etCommand cmd)
{
    // Split 16-bit command into two 8-bit bytes (MSB first)
    uint8_t buf[2] = { cmd >> 8, cmd & 0xFF };
    return HAL_I2C_Master_Transmit(&hi2c2, SHTC3_I2C_ADDRESS, buf, 2, HAL_MAX_DELAY);
}

/*------------------------------------------------------------------------------------------------
       Reads 2 bytes of data and a CRC byte, checks the CRC, and returns the 16-bit result
------------------------------------------------------------------------------------------------*/
static HAL_StatusTypeDef read_2bytes_crc(uint16_t *data)
{
    uint8_t buf[3]; // 2 data bytes + 1 CRC byte

    // Read from sensor
    HAL_StatusTypeDef ret = HAL_I2C_Master_Receive(&hi2c2, SHTC3_I2C_ADDRESS, buf, 3, HAL_MAX_DELAY);
    if (ret != HAL_OK) return ret;

    // Validate data with CRC
    if (check_crc(buf, buf[2]) != HAL_OK)
        return HAL_ERROR;

    // Combine high and low byte into one 16-bit value
    *data = (buf[0] << 8) | buf[1];
    return HAL_OK;
}

/*------------------------------------------------------------------------------------------------
         Verifies CRC of 2-byte data using the SHTC3 algorithm (polynomial 0x31)
------------------------------------------------------------------------------------------------*/
HAL_StatusTypeDef check_crc(uint8_t *data, uint8_t crc)
{
    uint8_t crc_calc = 0xFF; // Initial value

    // Process each of the two data bytes
    for (uint8_t i = 0; i < 2; i++) {
        crc_calc ^= data[i];
        for (uint8_t bit = 0; bit < 8; bit++) {
            if (crc_calc & 0x80)
                crc_calc = (crc_calc << 1) ^ CRC_POLYNOMIAL;
            else
                crc_calc <<= 1;
        }
    }

    // Return success if CRC matches
    return (crc == crc_calc) ? HAL_OK : HAL_ERROR;
}

/*------------------------------------------------------------------------------------------------
           Converts raw temperature value to °C using formula from datasheet
------------------------------------------------------------------------------------------------*/
float calc_temp(uint16_t raw)
{
    // Convert raw to Celsius
    float tempC = 175.0f * (float)raw / 65536.0f - 45.0f;

    // Convert Celsius to Fahrenheit
    return (tempC * 9.0f / 5.0f) + 32.0f;
}

/*------------------------------------------------------------------------------------------------
        Converts raw humidity value to %RH using formula from datasheet
------------------------------------------------------------------------------------------------*/
float calc_humi(uint16_t raw)
{
    // Formula: RH = 100 * raw / (2^16)
    return 100.0f * (float)raw / 65536.0f;
}

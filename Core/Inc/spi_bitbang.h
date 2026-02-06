/**
 ******************************************************************************
 * @file           : spi_bitbang.h
 * @brief          : Bit-banging SPI implementation for STM32H743/753
 * @author         : Your Name
 * @date           : December 2025
 ******************************************************************************
 * @attention
 *
 * This implementation provides software-based SPI communication using GPIO
 * bit-banging. Supports both master and slave modes.
 *
 ******************************************************************************
 */

#ifndef SPI_BITBANG_H
#define SPI_BITBANG_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32h7xx_hal.h"
#include <stdint.h>
#include <stdbool.h>

/* Exported types ------------------------------------------------------------*/

/**
 * @brief SPI Clock Polarity
 */
typedef enum {
    SPI_BB_CPOL_LOW  = 0,  /**< Clock idle state is LOW */
    SPI_BB_CPOL_HIGH = 1   /**< Clock idle state is HIGH */
} SPI_BB_CPOL_t;

/**
 * @brief SPI Clock Phase
 */
typedef enum {
    SPI_BB_CPHA_1EDGE = 0, /**< Data sampled on first clock edge */
    SPI_BB_CPHA_2EDGE = 1  /**< Data sampled on second clock edge */
} SPI_BB_CPHA_t;

/**
 * @brief SPI Bit Order
 */
typedef enum {
    SPI_BB_MSB_FIRST = 0,  /**< MSB transmitted first */
    SPI_BB_LSB_FIRST = 1   /**< LSB transmitted first */
} SPI_BB_BitOrder_t;

/**
 * @brief SPI Mode
 */
typedef enum {
    SPI_BB_MODE_MASTER = 0, /**< Master mode */
    SPI_BB_MODE_SLAVE  = 1  /**< Slave mode */
} SPI_BB_Mode_t;

/**
 * @brief SPI Bit-bang Configuration Structure
 */
typedef struct {
    GPIO_TypeDef *sck_port;        /**< SCK GPIO port */
    uint16_t      sck_pin;         /**< SCK GPIO pin */
    
    GPIO_TypeDef *mosi_port;       /**< MOSI GPIO port */
    uint16_t      mosi_pin;        /**< MOSI GPIO pin */
    
    GPIO_TypeDef *miso_port;       /**< MISO GPIO port */
    uint16_t      miso_pin;        /**< MISO GPIO pin */
    
    GPIO_TypeDef *cs_port;         /**< CS GPIO port (optional for master) */
    uint16_t      cs_pin;          /**< CS GPIO pin (optional for master) */
    
    SPI_BB_CPOL_t      cpol;       /**< Clock polarity */
    SPI_BB_CPHA_t      cpha;       /**< Clock phase */
    SPI_BB_BitOrder_t  bit_order;  /**< Bit order */
    SPI_BB_Mode_t      mode;       /**< Master or slave mode */
    
    uint32_t delay_us;             /**< Delay in microseconds (for clock timing) */
} SPI_BB_Config_t;

/**
 * @brief SPI Bit-bang Handle Structure
 */
typedef struct {
    SPI_BB_Config_t config;        /**< Configuration */
    bool            initialized;   /**< Initialization flag */
} SPI_BB_Handle_t;

/* Exported constants --------------------------------------------------------*/

/* SPI Mode definitions (CPOL/CPHA combinations) */
#define SPI_BB_MODE_0  (SPI_BB_CPOL_LOW  | (SPI_BB_CPHA_1EDGE << 1))
#define SPI_BB_MODE_1  (SPI_BB_CPOL_LOW  | (SPI_BB_CPHA_2EDGE << 1))
#define SPI_BB_MODE_2  (SPI_BB_CPOL_HIGH | (SPI_BB_CPHA_1EDGE << 1))
#define SPI_BB_MODE_3  (SPI_BB_CPOL_HIGH | (SPI_BB_CPHA_2EDGE << 1))

/* Exported macro ------------------------------------------------------------*/

/* Exported functions --------------------------------------------------------*/

/**
 * @brief Initialize bit-banging SPI
 * @param hspi: Pointer to SPI bit-bang handle
 * @retval Status (true = success, false = failure)
 */
bool SPI_BB_Init(SPI_BB_Handle_t *hspi);

/**
 * @brief De-initialize bit-banging SPI
 * @param hspi: Pointer to SPI bit-bang handle
 * @retval Status (true = success, false = failure)
 */
bool SPI_BB_DeInit(SPI_BB_Handle_t *hspi);

/**
 * @brief Transmit single byte
 * @param hspi: Pointer to SPI bit-bang handle
 * @param data: Data byte to transmit
 * @retval Received byte
 */
uint8_t SPI_BB_TransmitReceive(SPI_BB_Handle_t *hspi, uint8_t data);

/**
 * @brief Transmit multiple bytes
 * @param hspi: Pointer to SPI bit-bang handle
 * @param tx_data: Pointer to transmit buffer
 * @param rx_data: Pointer to receive buffer (can be NULL)
 * @param length: Number of bytes to transfer
 * @retval Status (true = success, false = failure)
 */
bool SPI_BB_TransmitReceiveBuffer(SPI_BB_Handle_t *hspi, 
                                   const uint8_t *tx_data,
                                   uint8_t *rx_data,
                                   uint16_t length);

/**
 * @brief Transmit only (no receive)
 * @param hspi: Pointer to SPI bit-bang handle
 * @param tx_data: Pointer to transmit buffer
 * @param length: Number of bytes to transmit
 * @retval Status (true = success, false = failure)
 */
bool SPI_BB_Transmit(SPI_BB_Handle_t *hspi, const uint8_t *tx_data, uint16_t length);

/**
 * @brief Receive only (transmit dummy bytes)
 * @param hspi: Pointer to SPI bit-bang handle
 * @param rx_data: Pointer to receive buffer
 * @param length: Number of bytes to receive
 * @retval Status (true = success, false = failure)
 */
bool SPI_BB_Receive(SPI_BB_Handle_t *hspi, uint8_t *rx_data, uint16_t length);

/**
 * @brief Set CS pin LOW (chip select)
 * @param hspi: Pointer to SPI bit-bang handle
 * @retval None
 */
void SPI_BB_CS_Low(SPI_BB_Handle_t *hspi);

/**
 * @brief Set CS pin HIGH (chip deselect)
 * @param hspi: Pointer to SPI bit-bang handle
 * @retval None
 */
void SPI_BB_CS_High(SPI_BB_Handle_t *hspi);

/**
 * @brief Change SPI mode (CPOL/CPHA)
 * @param hspi: Pointer to SPI bit-bang handle
 * @param cpol: Clock polarity
 * @param cpha: Clock phase
 * @retval None
 */
void SPI_BB_SetMode(SPI_BB_Handle_t *hspi, SPI_BB_CPOL_t cpol, SPI_BB_CPHA_t cpha);

#ifdef __cplusplus
}
#endif

#endif /* SPI_BITBANG_H */

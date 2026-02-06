/**
 ******************************************************************************
 * @file           : spi_bitbang.c
 * @brief          : Bit-banging SPI implementation for STM32H743/753
 * @author         : Your Name
 * @date           : December 2025
 ******************************************************************************
 */

/* Includes ------------------------------------------------------------------*/
#include "spi_bitbang.h"

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/

/* GPIO helper macros */
#define GPIO_PIN_SET(port, pin)     ((port)->BSRR = (pin))
#define GPIO_PIN_RESET(port, pin)   ((port)->BSRR = ((uint32_t)(pin) << 16U))
#define GPIO_PIN_READ(port, pin)    (((port)->IDR & (pin)) != 0U)

/* Private variables ---------------------------------------------------------*/
/* Private function prototypes -----------------------------------------------*/
static inline void delay_cycles(uint32_t cycles);
static void spi_bb_delay(SPI_BB_Handle_t *hspi);
static void gpio_init_master(SPI_BB_Handle_t *hspi);
static void gpio_init_slave(SPI_BB_Handle_t *hspi);

/* Private functions ---------------------------------------------------------*/

/**
 * @brief Inline delay function using CPU cycles
 * @param cycles: Number of cycles to delay
 * @retval None
 */
static inline void delay_cycles(uint32_t cycles)
{
    while (cycles--) {
        __NOP();
    }
}

/**
 * @brief Delay function for SPI timing
 * @param hspi: Pointer to SPI bit-bang handle
 * @retval None
 */
static void spi_bb_delay(SPI_BB_Handle_t *hspi)
{
    if (hspi->config.delay_us > 0) {
        /* For STM32H7 running at 480MHz, approximate delay */
        /* Adjust multiplier based on actual CPU frequency */
        uint32_t cycles = hspi->config.delay_us * (SystemCoreClock / 1000000U) / 4U;
        delay_cycles(cycles);
    }
}

/**
 * @brief Initialize GPIO for master mode
 * @param hspi: Pointer to SPI bit-bang handle
 * @retval None
 */
static void gpio_init_master(SPI_BB_Handle_t *hspi)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    /* Configure SCK as output */
    GPIO_InitStruct.Pin = hspi->config.sck_pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(hspi->config.sck_port, &GPIO_InitStruct);
    
    /* Configure MOSI as output */
    GPIO_InitStruct.Pin = hspi->config.mosi_pin;
    HAL_GPIO_Init(hspi->config.mosi_port, &GPIO_InitStruct);
    
    /* Configure MISO as input */
    GPIO_InitStruct.Pin = hspi->config.miso_pin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(hspi->config.miso_port, &GPIO_InitStruct);
    
    /* Configure CS as output if specified */
    if (hspi->config.cs_port != NULL) {
        GPIO_InitStruct.Pin = hspi->config.cs_pin;
        GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
        GPIO_InitStruct.Pull = GPIO_NOPULL;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
        HAL_GPIO_Init(hspi->config.cs_port, &GPIO_InitStruct);
        
        /* Set CS high (inactive) */
        GPIO_PIN_SET(hspi->config.cs_port, hspi->config.cs_pin);
    }
    
    /* Set initial clock state based on CPOL */
    if (hspi->config.cpol == SPI_BB_CPOL_LOW) {
        GPIO_PIN_RESET(hspi->config.sck_port, hspi->config.sck_pin);
    } else {
        GPIO_PIN_SET(hspi->config.sck_port, hspi->config.sck_pin);
    }
}

/**
 * @brief Initialize GPIO for slave mode
 * @param hspi: Pointer to SPI bit-bang handle
 * @retval None
 */
static void gpio_init_slave(SPI_BB_Handle_t *hspi)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    /* Configure SCK as input */
    GPIO_InitStruct.Pin = hspi->config.sck_pin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    HAL_GPIO_Init(hspi->config.sck_port, &GPIO_InitStruct);
    
    /* Configure MOSI as input */
    GPIO_InitStruct.Pin = hspi->config.mosi_pin;
    HAL_GPIO_Init(hspi->config.mosi_port, &GPIO_InitStruct);
    
    /* Configure MISO as output */
    GPIO_InitStruct.Pin = hspi->config.miso_pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(hspi->config.miso_port, &GPIO_InitStruct);
    
    /* Configure CS as input if specified */
    if (hspi->config.cs_port != NULL) {
        GPIO_InitStruct.Pin = hspi->config.cs_pin;
        GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
        GPIO_InitStruct.Pull = GPIO_PULLUP;
        HAL_GPIO_Init(hspi->config.cs_port, &GPIO_InitStruct);
    }
}

/* Exported functions --------------------------------------------------------*/

/**
 * @brief Initialize bit-banging SPI
 */
bool SPI_BB_Init(SPI_BB_Handle_t *hspi)
{
    if (hspi == NULL) {
        return false;
    }
    
    /* Initialize GPIO based on mode */
    if (hspi->config.mode == SPI_BB_MODE_MASTER) {
        gpio_init_master(hspi);
    } else {
        gpio_init_slave(hspi);
    }
    
    hspi->initialized = true;
    return true;
}

/**
 * @brief De-initialize bit-banging SPI
 */
bool SPI_BB_DeInit(SPI_BB_Handle_t *hspi)
{
    if (hspi == NULL || !hspi->initialized) {
        return false;
    }
    
    /* Deinitialize GPIO pins */
    HAL_GPIO_DeInit(hspi->config.sck_port, hspi->config.sck_pin);
    HAL_GPIO_DeInit(hspi->config.mosi_port, hspi->config.mosi_pin);
    HAL_GPIO_DeInit(hspi->config.miso_port, hspi->config.miso_pin);
    
    if (hspi->config.cs_port != NULL) {
        HAL_GPIO_DeInit(hspi->config.cs_port, hspi->config.cs_pin);
    }
    
    hspi->initialized = false;
    return true;
}

/**
 * @brief Transmit and receive single byte (Master mode)
 */
uint8_t SPI_BB_TransmitReceive(SPI_BB_Handle_t *hspi, uint8_t data)
{
    uint8_t rx_data = 0;
    uint8_t bit_mask;
    
    if (hspi == NULL || !hspi->initialized) {
        return 0;
    }
    
    /* Only master mode supported for this function */
    if (hspi->config.mode != SPI_BB_MODE_MASTER) {
        return 0;
    }
    
    /* Determine bit order */
    if (hspi->config.bit_order == SPI_BB_MSB_FIRST) {
        bit_mask = 0x80;
    } else {
        bit_mask = 0x01;
    }
    
    /* Transfer 8 bits */
    for (uint8_t i = 0; i < 8; i++) {
        /* CPHA = 0: Sample on first edge, setup on second edge */
        /* CPHA = 1: Setup on first edge, sample on second edge */
        
        if (hspi->config.cpha == SPI_BB_CPHA_1EDGE) {
            /* Setup data before clock edge */
            if (data & bit_mask) {
                GPIO_PIN_SET(hspi->config.mosi_port, hspi->config.mosi_pin);
            } else {
                GPIO_PIN_RESET(hspi->config.mosi_port, hspi->config.mosi_pin);
            }
            
            spi_bb_delay(hspi);
            
            /* First clock edge - sample */
            if (hspi->config.cpol == SPI_BB_CPOL_LOW) {
                GPIO_PIN_SET(hspi->config.sck_port, hspi->config.sck_pin);
            } else {
                GPIO_PIN_RESET(hspi->config.sck_port, hspi->config.sck_pin);
            }
            
            spi_bb_delay(hspi);
            
            /* Sample MISO */
            if (GPIO_PIN_READ(hspi->config.miso_port, hspi->config.miso_pin)) {
                rx_data |= bit_mask;
            }
            
            /* Second clock edge */
            if (hspi->config.cpol == SPI_BB_CPOL_LOW) {
                GPIO_PIN_RESET(hspi->config.sck_port, hspi->config.sck_pin);
            } else {
                GPIO_PIN_SET(hspi->config.sck_port, hspi->config.sck_pin);
            }
            
        } else { /* CPHA = 1 */
            /* First clock edge - setup */
            if (hspi->config.cpol == SPI_BB_CPOL_LOW) {
                GPIO_PIN_SET(hspi->config.sck_port, hspi->config.sck_pin);
            } else {
                GPIO_PIN_RESET(hspi->config.sck_port, hspi->config.sck_pin);
            }
            
            /* Setup data after first clock edge */
            if (data & bit_mask) {
                GPIO_PIN_SET(hspi->config.mosi_port, hspi->config.mosi_pin);
            } else {
                GPIO_PIN_RESET(hspi->config.mosi_port, hspi->config.mosi_pin);
            }
            
            spi_bb_delay(hspi);
            
            /* Second clock edge - sample */
            if (hspi->config.cpol == SPI_BB_CPOL_LOW) {
                GPIO_PIN_RESET(hspi->config.sck_port, hspi->config.sck_pin);
            } else {
                GPIO_PIN_SET(hspi->config.sck_port, hspi->config.sck_pin);
            }
            
            spi_bb_delay(hspi);
            
            /* Sample MISO */
            if (GPIO_PIN_READ(hspi->config.miso_port, hspi->config.miso_pin)) {
                rx_data |= bit_mask;
            }
        }
        
        /* Shift bit mask */
        if (hspi->config.bit_order == SPI_BB_MSB_FIRST) {
            bit_mask >>= 1;
        } else {
            bit_mask <<= 1;
        }
    }
    
    return rx_data;
}

/**
 * @brief Transmit and receive buffer
 */
bool SPI_BB_TransmitReceiveBuffer(SPI_BB_Handle_t *hspi,
                                   const uint8_t *tx_data,
                                   uint8_t *rx_data,
                                   uint16_t length)
{
    if (hspi == NULL || !hspi->initialized || tx_data == NULL || length == 0) {
        return false;
    }
    
    for (uint16_t i = 0; i < length; i++) {
        uint8_t received = SPI_BB_TransmitReceive(hspi, tx_data[i]);
        if (rx_data != NULL) {
            rx_data[i] = received;
        }
    }
    
    return true;
}

/**
 * @brief Transmit only
 */
bool SPI_BB_Transmit(SPI_BB_Handle_t *hspi, const uint8_t *tx_data, uint16_t length)
{
    return SPI_BB_TransmitReceiveBuffer(hspi, tx_data, NULL, length);
}

/**
 * @brief Receive only
 */
bool SPI_BB_Receive(SPI_BB_Handle_t *hspi, uint8_t *rx_data, uint16_t length)
{
    if (hspi == NULL || !hspi->initialized || rx_data == NULL || length == 0) {
        return false;
    }
    
    uint8_t dummy = 0xFF;
    for (uint16_t i = 0; i < length; i++) {
        rx_data[i] = SPI_BB_TransmitReceive(hspi, dummy);
    }
    
    return true;
}

/**
 * @brief Set CS pin LOW
 */
void SPI_BB_CS_Low(SPI_BB_Handle_t *hspi)
{
    if (hspi != NULL && hspi->config.cs_port != NULL) {
        GPIO_PIN_RESET(hspi->config.cs_port, hspi->config.cs_pin);
    }
}

/**
 * @brief Set CS pin HIGH
 */
void SPI_BB_CS_High(SPI_BB_Handle_t *hspi)
{
    if (hspi != NULL && hspi->config.cs_port != NULL) {
        GPIO_PIN_SET(hspi->config.cs_port, hspi->config.cs_pin);
    }
}

/**
 * @brief Change SPI mode
 */
void SPI_BB_SetMode(SPI_BB_Handle_t *hspi, SPI_BB_CPOL_t cpol, SPI_BB_CPHA_t cpha)
{
    if (hspi != NULL) {
        hspi->config.cpol = cpol;
        hspi->config.cpha = cpha;
        
        /* Update clock idle state */
        if (hspi->config.mode == SPI_BB_MODE_MASTER) {
            if (cpol == SPI_BB_CPOL_LOW) {
                GPIO_PIN_RESET(hspi->config.sck_port, hspi->config.sck_pin);
            } else {
                GPIO_PIN_SET(hspi->config.sck_port, hspi->config.sck_pin);
            }
        }
    }
}

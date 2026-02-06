/*
 * ChargeByte.c
 *
 *  Created on: Jan 12, 2026
 *      Author: ankit
 */


#include"ChargeByte.h"


SPI_BB_Handle_t hspi_bb;


uint8_t SecCount = 0;
uint8_t mySpiRxBuffer[SPI_Rx_Tx_Buffer_Size];
uint8_t mySpiTxBuffer[SPI_Rx_Tx_Buffer_Size];
uint8_t txbuffer[SPI_Rx_Tx_Buffer_Size], rxbuffer[SPI_Rx_Tx_Buffer_Size];

uint8_t state = 0;
uint16_t Value = 0;
uint16_t AvailSpace = 0;
uint16_t SIGNATURE = 0;
uint8_t SendAgainCount = 0;
uint8_t msgcount = 0;
uint16_t availBytes;

const uint8_t MAC_BROADCAST[6] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
const uint8_t myMAC[6] = {0xFE, 0x01, 0x2C, 0x2D, 0x6D, 0xBD};

uint16_t myethtransmitbufferLen = 0, mySpiDataSize = 0;
uint8_t myethtransmitbuffer[256];
uint8_t Cmd = 1;




// Default NMK and NID for SLAC (as per ISO 15118-3)
const uint8_t DEFAULT_NMK[16] = {
    0x50, 0xD3, 0xE4, 0x93, 0x3F, 0x85, 0x5B, 0x70,
    0x40, 0x78, 0x4D, 0xF8, 0x15, 0xAA, 0x8D, 0xB7
};
const uint8_t DEFAULT_NID[7] = {
		0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07
    //0xB0, 0xF2, 0xE6, 0x95, 0x66, 0x6B, 0x03
};

const uint8_t HP_MGMT_DST[6] = {0x00, 0xB0, 0x52, 0x00, 0x00, 0x01};




static inline uint16_t be16(uint16_t x)
{
    return (uint16_t)((x << 8) | (x >> 8));
}



uint16_t ByteSwap16(uint16_t value)
{
    return ((value & 0xFF) << 8) | ((value >> 8) & 0xFF);
}


void Y1CSLOW(void)
{
    SPI_BB_CS_Low(&hspi_bb);
}


void Y1CSHIGH(void)
{
    SPI_BB_CS_High(&hspi_bb);
}


void ExitRun0Mode(void) {/* Empty - just to satisfy linker */}


/**
 * @brief Bit-bang SPI Send/Receive replacement
 */
uint8_t QCA7005_SPI_Send(uint8_t *wdata, uint8_t *rdata, uint16_t size)
{
    // Clear receive buffer
    memset(rdata, 0x00, size);

    // Perform bit-bang SPI transaction
    if (SPI_BB_TransmitReceiveBuffer(&hspi_bb, wdata, rdata, size)) {
        return 1;  // Success
    }
    printf("<--- SPI Trans Not OK --->\n");
    return 0;  // Failed
}

/**
 * @brief Bit-bang 8-bit register read
 */
uint16_t qcaspi_read_register16_8bit(uint16_t reg)
{
    uint16_t cmd = QCA7K_SPI_READ | QCA7K_SPI_INTERNAL | reg;
    uint8_t tx[4];
    uint8_t rx[4];

    // Command: high byte first, then low
    tx[0] = (uint8_t)(cmd >> 8);
    tx[1] = (uint8_t)(cmd & 0xFF);
    tx[2] = 0x00;  // Dummy bytes to clock out data
    tx[3] = 0x00;
/*    printf("TX: %02X %02X %02X %02X\n", tx[0], tx[1], tx[2], tx[3]);*/
    Y1CSLOW();
    SPI_BB_TransmitReceiveBuffer(&hspi_bb, tx, rx, 4);
    Y1CSHIGH();
/*    printf("RX: %02X %02X %02X %02X\n", rx[0], rx[1], rx[2], rx[3]);*/

    // Data is in rx[2..3] (MSB first)
    uint16_t data = ((uint16_t)rx[2] << 8) | rx[3];

/*    printf("QCA7005[0x%04X] = 0x%04X (bitbang)\n", reg, data);*/
    return data;
}

/**
 * @brief Bit-bang 8-bit register write
 */
void qcaspi_write_register16_8bit(uint16_t reg, uint16_t value)
{
    uint16_t cmd = QCA7K_SPI_WRITE | QCA7K_SPI_INTERNAL | reg;
    uint8_t tx[4];

    // Command
    tx[0] = (uint8_t)(cmd >> 8);
    tx[1] = (uint8_t)(cmd & 0xFF);

    // Data
    tx[2] = (uint8_t)(value >> 8);
    tx[3] = (uint8_t)(value & 0xFF);

    Y1CSLOW();
    SPI_BB_Transmit(&hspi_bb, tx, 4);
    Y1CSHIGH();

    printf("WRITE QCA7005[0x%04X] = 0x%04X (bitbang)\n", reg, value);
}

/**
 * @brief Bit-bang 16-bit register read (if you need it)
 */
uint16_t qcaspi_read_register16_16bit(uint16_t reg)
{
    uint16_t tx[2];
    uint16_t rx[2];
    uint8_t tx_bytes[4];
    uint8_t rx_bytes[4];

    // 1st word: command (READ + INTERNAL + address)
    tx[0] = QCA7K_SPI_READ | QCA7K_SPI_INTERNAL | reg;
    // 2nd word: dummy
    tx[1] = 0x0000;

    // Convert to bytes (big-endian)
    tx_bytes[0] = (tx[0] >> 8) & 0xFF;
    tx_bytes[1] = tx[0] & 0xFF;
    tx_bytes[2] = (tx[1] >> 8) & 0xFF;
    tx_bytes[3] = tx[1] & 0xFF;

    Y1CSLOW();
    SPI_BB_TransmitReceiveBuffer(&hspi_bb, tx_bytes, rx_bytes, 4);
    Y1CSHIGH();

    // rx[1] contains the data
    uint16_t data = ((uint16_t)rx_bytes[2] << 8) | rx_bytes[3];

    printf("QCA7005[0x%04X] = 0x%04X (16bit bitbang)\n", reg, data);
    return data;
}

/**
 * @brief Bit-bang 16-bit register write (if you need it)
 */
void qcaspi_write_register16_16bit(uint16_t reg, uint16_t value)
{
    uint16_t tx[2];
    uint8_t tx_bytes[4];

    // 1st word: command
    tx[0] = QCA7K_SPI_WRITE | QCA7K_SPI_INTERNAL | reg;
    // 2nd word: data
    tx[1] = value;

    // Convert to bytes
    tx_bytes[0] = (tx[0] >> 8) & 0xFF;
    tx_bytes[1] = tx[0] & 0xFF;
    tx_bytes[2] = (tx[1] >> 8) & 0xFF;
    tx_bytes[3] = tx[1] & 0xFF;

    Y1CSLOW();
    SPI_BB_Transmit(&hspi_bb, tx_bytes, 4);
    Y1CSHIGH();

    printf("WRITE QCA7005[0x%04X] = 0x%04X (16bit bitbang)\n", reg, value);
}

// Keep your existing function selector
uint16_t qcaspi_read_register16(uint16_t reg)
{
#if defined(QCA_SPI_16BIT)
    return qcaspi_read_register16_16bit(reg);
#else
    return qcaspi_read_register16_8bit(reg);
#endif
}

void qcaspi_write_register16(uint16_t reg, uint16_t value)
{
#if defined(QCA_SPI_16BIT)
    qcaspi_write_register16_16bit(reg, value);
#else
    qcaspi_write_register16_8bit(reg, value);
#endif
}

/**
 * @brief Bit-bang buffer read
 */
uint16_t qcaspi_read_buffer(uint8_t *buffer, uint16_t max_length)
{
    uint16_t bytes_available;
    uint16_t bytes_to_read;
    uint16_t tx_cmd;
    uint8_t tx_bytes[2];

    // Check available bytes
    bytes_available = qcaspi_read_register16(SPI_REG_RDBUF_BYTE_AVA);

    if (bytes_available == 0 || bytes_available == 0xFFFF) {
        return 0;
    }

    bytes_to_read = (bytes_available < max_length) ? bytes_available : max_length;

    // Prepare read command
    tx_cmd = QCA7K_SPI_READ | QCA7K_SPI_EXTERNAL;
    tx_bytes[0] = (tx_cmd >> 8) & 0xFF;
    tx_bytes[1] = tx_cmd & 0xFF;

    Y1CSLOW();

    // Send command
    SPI_BB_Transmit(&hspi_bb, tx_bytes, 2);

    // Read data
    SPI_BB_Receive(&hspi_bb, buffer, bytes_to_read);

    Y1CSHIGH();

    printf("QCA7005 read_buffer %d bytes (bitbang)\n", bytes_to_read);
    return bytes_to_read;
}

/**
 * @brief Bit-bang buffer write
 */
bool qcaspi_write_buffer(uint8_t *buffer, uint16_t length)
{
    uint16_t space_available;
    uint16_t tx_cmd;
    uint8_t tx_bytes[2];

    // Check available space
    space_available = qcaspi_read_register16(SPI_REG_WRBUF_SPC_AVA);

    if (space_available < length) {
        printf("ERROR: Buffer full (need %d, have %d)\n", length, space_available);
        return false;
    }

    // Prepare write command
    tx_cmd = QCA7K_SPI_WRITE | QCA7K_SPI_EXTERNAL;
    tx_bytes[0] = (tx_cmd >> 8) & 0xFF;
    tx_bytes[1] = tx_cmd & 0xFF;

    Y1CSLOW();

    // Send command
    SPI_BB_Transmit(&hspi_bb, tx_bytes, 2);

    Y1CSHIGH();

    Y1CSLOW();

    // Send data
    SPI_BB_Transmit(&hspi_bb, buffer, length);

    Y1CSHIGH();

    printf("QCA7005 write_buffer %d bytes (bitbang)\n", length);
    return true;
}

/**
 * @brief Bit-bang external frame send (16-bit mode)
 */
void QCA7005_SendExternalFrame_16bit(uint8_t module, const uint8_t *eth_data, uint16_t eth_len)
{
    uint16_t tx_cmd;
    uint8_t frame_buffer[256];
    uint16_t frame_idx = 0;

    printf("\n=== Sending External Frame (16-bit bitbang) ===\n");
    printf("Ethernet data length: %u bytes\n", eth_len);

    // Check available space
    uint16_t space_avail = qcaspi_read_register16(SPI_REG_WRBUF_SPC_AVA);
    uint16_t total_size = eth_len + 10;  // SOF(4) + LEN(2) + RSVD(2) + data + EOF(2)

    if (space_avail < total_size) {
        printf("ERROR: Not enough space. Need %u, have %u\n", total_size, space_avail);
        return;
    }

    printf("TX buffer space: %u bytes\n", space_avail);

    // STEP 1: Write BFR_SIZE
    qcaspi_write_register16(SPI_REG_BFR_SIZE, total_size);

    // STEP 2: Build frame
    frame_buffer[frame_idx++] = 0xAA;
    frame_buffer[frame_idx++] = 0xAA;
    frame_buffer[frame_idx++] = 0xAA;
    frame_buffer[frame_idx++] = 0xAA;
    frame_buffer[frame_idx++] = (eth_len & 0xFF);
    frame_buffer[frame_idx++] = ((eth_len >> 8) & 0xFF);
    frame_buffer[frame_idx++] = 0x00;
    frame_buffer[frame_idx++] = 0x00;
    memcpy(&frame_buffer[frame_idx], eth_data, eth_len);
    frame_idx += eth_len;
    frame_buffer[frame_idx++] = 0x55;
    frame_buffer[frame_idx++] = 0x55;

    // Pad to even number
    if (frame_idx % 2 != 0) {
        frame_buffer[frame_idx++] = 0x00;
    }
/*
    printf("\nFrame hex dump:\n");
    for (uint16_t i = 0; i < frame_idx; i++) {
        printf("%02X ", frame_buffer[i]);
        if ((i + 1) % 16 == 0) printf("\n");
    }

    printf("Total frame size: %u bytes\n", frame_idx);
*/

    // STEP 3: Send EXTERNAL WRITE command
    tx_cmd = QCA7K_SPI_WRITE | QCA7K_SPI_EXTERNAL | 0x0000;
    uint8_t cmd_bytes[2];
    cmd_bytes[0] = (tx_cmd >> 8) & 0xFF;
    cmd_bytes[1] = tx_cmd & 0xFF;

    Y1CSLOW();

    // Send command
    SPI_BB_Transmit(&hspi_bb, cmd_bytes, 2);

    // Send frame data
    SPI_BB_Transmit(&hspi_bb, frame_buffer, frame_idx);

    Y1CSHIGH();

    printf("Frame sent successfully (bitbang)\n");

    // Verify
    HAL_Delay(10);
    uint16_t space_after = qcaspi_read_register16(SPI_REG_WRBUF_SPC_AVA);
    printf("TX buffer after: %u bytes (used: %d)\n", space_after, space_avail - space_after);
}

/**
 * @brief Bit-bang external frame receive (16-bit mode)
 */
void spiQCA7005ReceiveEthFrame_16bit(uint8_t module)
{
    uint16_t len;
    uint16_t tx_cmd;

    printf("\n=== Receiving External Frame (16-bit bitbang) ===\n");

    // Check available bytes
    len = qcaspi_read_register16(SPI_REG_RDBUF_BYTE_AVA);
    printf("Available RX bytes: %u\n", len);

    if (len == 0 || len == 0xFFFF) {
        printf("No data available\n");
        return;
    }

    if (len > SPI_Rx_Tx_Buffer_Size - 4) {
        len = SPI_Rx_Tx_Buffer_Size - 4;
    }

    // Pad to even number
    if (len % 2 != 0) {
        len++;
    }

    // Write BFR_SIZE
    qcaspi_write_register16(SPI_REG_BFR_SIZE, len);

    // Read data
    memset(mySpiRxBuffer, 0x00, sizeof(mySpiRxBuffer));

    tx_cmd = QCA7K_SPI_READ | QCA7K_SPI_EXTERNAL | 0x0000;
    uint8_t cmd_bytes[2];
    cmd_bytes[0] = (tx_cmd >> 8) & 0xFF;
    cmd_bytes[1] = tx_cmd & 0xFF;

    Y1CSLOW();

    // Send read command
    SPI_BB_Transmit(&hspi_bb, cmd_bytes, 2);

    // Receive data
    SPI_BB_Receive(&hspi_bb, mySpiRxBuffer, len);

    Y1CSHIGH();

    printf("Received %u bytes:\n", len);
    for (uint16_t i = 0; i < (len < 64 ? len : 64); i++) {
        printf("%02X ", mySpiRxBuffer[i]);
        if ((i + 1) % 16 == 0) printf("\n");
    }
    printf("\n");

    // Parse frame (existing code continues...)
    int start = -1;
    for (uint16_t i = 0; i + 4 <= len; i++) {
        if (mySpiRxBuffer[i]     == 0xAA &&
            mySpiRxBuffer[i + 1] == 0xAA &&
            mySpiRxBuffer[i + 2] == 0xAA &&
            mySpiRxBuffer[i + 3] == 0xAA) {
            start = i;
            printf("Found preamble at offset %d\n", start);
            break;
        }
    }

    if (start < 0) {
        printf("No preamble found\n");
        return;
    }

    if (start + 6 > len) {
        printf("Frame too short\n");
        return;
    }

    uint16_t frame_len = mySpiRxBuffer[start + 4] | (mySpiRxBuffer[start + 5] << 8);
    printf("Frame length: %u bytes\n", frame_len);

    if (start + 8 + frame_len > len) {
        printf("Frame length exceeds received data\n");
        return;
    }

    uint8_t *frame = &mySpiRxBuffer[start + 8];

    if (frame_len >= 14) {
        uint16_t eth_type = (frame[12] << 8) | frame[13];

        printf("DST MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
               frame[0], frame[1], frame[2], frame[3], frame[4], frame[5]);
        printf("SRC MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
               frame[6], frame[7], frame[8], frame[9], frame[10], frame[11]);
        printf("EtherType: 0x%04X\n", eth_type);

        if (eth_type == 0x88E1 && frame_len >= 20) {
            uint8_t mmv = frame[14];
            uint16_t mmtype = (frame[16] << 8) | frame[15];

            printf("MMV: 0x%02X\n", mmv);
            printf("MMTYPE: 0x%04X\n", mmtype);

            if (mmtype == 0x6009) {
                printf("✓✓✓ CM_SET_KEY.CNF RECEIVED! ✓✓✓\n");
            } else if (mmtype == 0x6008) {
                printf("CM_SET_KEY.REQ (echo?)\n");
            }
        }
    }
}
void Test_All_SPI_Modes(void)
{
    printf("\n=== Testing All SPI Modes ===\n");

    // Mode 0: CPOL=0, CPHA=0
    printf("\n--- Testing Mode 0 ---\n");
    SPI_BB_SetMode(&hspi_bb, SPI_BB_CPOL_LOW, SPI_BB_CPHA_1EDGE);
    HAL_Delay(100);
    uint16_t sig0 = qcaspi_read_register16(SPI_REG_SIGNATURE);

    // Mode 1: CPOL=0, CPHA=1
    printf("\n--- Testing Mode 1 ---\n");
    SPI_BB_SetMode(&hspi_bb, SPI_BB_CPOL_LOW, SPI_BB_CPHA_2EDGE);
    HAL_Delay(100);
    uint16_t sig1 = qcaspi_read_register16(SPI_REG_SIGNATURE);

    // Mode 2: CPOL=1, CPHA=0
    printf("\n--- Testing Mode 2 ---\n");
    SPI_BB_SetMode(&hspi_bb, SPI_BB_CPOL_HIGH, SPI_BB_CPHA_1EDGE);
    HAL_Delay(100);
    uint16_t sig2 = qcaspi_read_register16(SPI_REG_SIGNATURE);

    // Mode 3: CPOL=1, CPHA=1
    printf("\n--- Testing Mode 3 ---\n");
    SPI_BB_SetMode(&hspi_bb, SPI_BB_CPOL_HIGH, SPI_BB_CPHA_2EDGE);
    HAL_Delay(100);
    uint16_t sig3 = qcaspi_read_register16(SPI_REG_SIGNATURE);

    printf("\n=== Results ===\n");
    printf("Mode 0: 0x%04X %s\n", sig0, (sig0 == 0xAA55 || sig0 == 0x5AA5) ? "✓✓✓" : "");
    printf("Mode 1: 0x%04X %s\n", sig1, (sig1 == 0xAA55 || sig1 == 0x5AA5) ? "✓✓✓" : "");
    printf("Mode 2: 0x%04X %s\n", sig2, (sig2 == 0xAA55 || sig2 == 0x5AA5) ? "✓✓✓" : "");
    printf("Mode 3: 0x%04X %s\n", sig3, (sig3 == 0xAA55 || sig3 == 0x5AA5) ? "✓✓✓" : "");
}
/**
 * @brief Read MAC address from QCA7005
 */
void QCA7005_Read_MAC_Address(void)
{
    uint8_t mac[6];

    printf("\n=== Reading QCA7005 MAC Address ===\n");

    // MAC address is stored in registers 0x00E0 to 0x00E5 (6 bytes)
    // Read as three 16-bit registers

    // Register 0x00E0: MAC[1:0] (LSB first)
    uint16_t mac_low = qcaspi_read_register16(0x00E0);
    HAL_Delay(10);

    // Register 0x00E2: MAC[3:2]
    uint16_t mac_mid = qcaspi_read_register16(0x00E2);
    HAL_Delay(10);

    // Register 0x00E4: MAC[5:4]
    uint16_t mac_high = qcaspi_read_register16(0x00E4);
    HAL_Delay(10);

    // Extract MAC bytes (little-endian order)
    mac[0] = (mac_low & 0xFF);          // LSB
    mac[1] = (mac_low >> 8) & 0xFF;
    mac[2] = (mac_mid & 0xFF);
    mac[3] = (mac_mid >> 8) & 0xFF;
    mac[4] = (mac_high & 0xFF);
    mac[5] = (mac_high >> 8) & 0xFF;    // MSB

    // Print MAC address
    printf("\n");
    printf("========================================\n");
    printf("  QCA7005 MAC ADDRESS\n");
    printf("========================================\n");
    printf("MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
           mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

    // Validate MAC address
    bool all_zero = true;
    bool all_ones = true;

    for (int i = 0; i < 6; i++) {
        if (mac[i] != 0x00) all_zero = false;
        if (mac[i] != 0xFF) all_ones = false;
    }

    if (all_zero) {
        printf("Status: ⚠ Invalid (all zeros)\n");
    } else if (all_ones) {
        printf("Status: ⚠ Invalid (all ones)\n");
    } else {
        printf("Status: ✓ Valid MAC Address\n");

        // Check if it's a Qualcomm OUI
        if (mac[0] == 0x00 && mac[1] == 0xB0 && mac[2] == 0x52) {
            printf("Vendor: Qualcomm Atheros\n");
        }
    }

    printf("========================================\n\n");
}
/**
 * @brief Read MAC address using external buffer method
 */
void QCA7005_Read_MAC_External(void)
{
    uint16_t i = 0;

    printf("\n=== Reading MAC Address (External Method) ===\n");

    memset(mySpiTxBuffer, 0x00, sizeof(mySpiTxBuffer));
    memset(mySpiRxBuffer, 0x00, sizeof(mySpiRxBuffer));

    // Build read internal register command
    // Command: 0x0E (Read Internal Register)
    // Address: 0x00E0 (MAC Address base)
    // Length: 6 bytes (MAC is 6 bytes)

    mySpiTxBuffer[i++] = 0x0E;      // Read Internal Register command
    mySpiTxBuffer[i++] = 0x00;      // Address MSB
    mySpiTxBuffer[i++] = 0xE0;      // Address LSB (0x00E0 = MAC Address)
    mySpiTxBuffer[i++] = 0x06;      // Read 6 bytes

    Y1CSLOW();
    HAL_Delay(1);

    // Command echo (4 bytes) + MAC data (6 bytes) = 10 bytes total
    QCA7005_SPI_Send(mySpiTxBuffer, mySpiRxBuffer, 10);

    HAL_Delay(1);
    Y1CSHIGH();

    // MAC starts at byte 4 (after command echo)
    uint8_t mac[6];
    mac[0] = mySpiRxBuffer[4];
    mac[1] = mySpiRxBuffer[5];
    mac[2] = mySpiRxBuffer[6];
    mac[3] = mySpiRxBuffer[7];
    mac[4] = mySpiRxBuffer[8];
    mac[5] = mySpiRxBuffer[9];

    printf("\n");
    printf("========================================\n");
    printf("  QCA7005 MAC ADDRESS (External Method)\n");
    printf("========================================\n");
    printf("MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
           mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

    // Validate
    bool all_zero = true;
    bool all_ones = true;

    for (int i = 0; i < 6; i++) {
        if (mac[i] != 0x00) all_zero = false;
        if (mac[i] != 0xFF) all_ones = false;
    }

    if (!all_zero && !all_ones) {
        printf("Status: ✓ Valid MAC Address\n");
    } else {
        printf("Status: ⚠ Invalid MAC\n");
    }

    printf("========================================\n\n");
}
/**
 * @brief Read complete QCA7005 device information
 */
void QCA7005_Read_Device_Info(void)
{
    printf("\n");
    printf("================================================\n");
    printf("     QCA7005 COMPLETE DEVICE INFORMATION\n");
    printf("================================================\n");

    // 1. Signature
    printf("\n--- Signature ---\n");
    uint16_t sig = qcaspi_read_register16(SPI_REG_SIGNATURE);
    printf("Signature: 0x%04X %s\n", sig, (sig == 0xAA55) ? "✓" : "✗");
    HAL_Delay(50);

    // 2. Device ID
    printf("\n--- Device ID ---\n");
    uint16_t dev_id_low = qcaspi_read_register16(0x0000);
    HAL_Delay(50);
    uint16_t dev_id_high = qcaspi_read_register16(0x0002);
    HAL_Delay(50);

    uint8_t revision = dev_id_low & 0xFF;
    uint8_t product = (dev_id_low >> 8) & 0xFF;
    uint8_t family = dev_id_high & 0xFF;
    uint8_t vendor = (dev_id_high >> 8) & 0xFF;

    printf("Revision: 0x%02X\n", revision);
    printf("Product:  0x%02X\n", product);
    printf("Family:   0x%02X ", family);
    if (family == 0x05) printf("(QCA7005) ✓\n");
    else printf("(Unknown)\n");

    printf("Vendor:   0x%02X ", vendor);
    if (vendor == 0x51) printf("(Qualcomm) ✓\n");
    else printf("(Unknown)\n");

    // 3. MAC Address
    printf("\n--- MAC Address ---\n");
    uint16_t mac_low = qcaspi_read_register16(0x00E0);
    HAL_Delay(50);
    uint16_t mac_mid = qcaspi_read_register16(0x00E2);
    HAL_Delay(50);
    uint16_t mac_high = qcaspi_read_register16(0x00E4);
    HAL_Delay(50);

    uint8_t mac[6];
    mac[0] = (mac_low & 0xFF);
    mac[1] = (mac_low >> 8) & 0xFF;
    mac[2] = (mac_mid & 0xFF);
    mac[3] = (mac_mid >> 8) & 0xFF;
    mac[4] = (mac_high & 0xFF);
    mac[5] = (mac_high >> 8) & 0xFF;

    printf("MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
           mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

    // 4. Buffer Status
    printf("\n--- Buffer Status ---\n");
    uint16_t tx_space = qcaspi_read_register16(SPI_REG_WRBUF_SPC_AVA);
    HAL_Delay(50);
    uint16_t rx_avail = qcaspi_read_register16(SPI_REG_RDBUF_BYTE_AVA);
    HAL_Delay(50);

    printf("TX Space Available: %u bytes\n", tx_space);
    printf("RX Bytes Available: %u bytes\n", rx_avail);

    // 5. SPI Configuration
    printf("\n--- SPI Configuration ---\n");
    uint16_t spi_config = qcaspi_read_register16(SPI_REG_SPI_CONFIG);
    HAL_Delay(50);
    printf("SPI Config: 0x%04X\n", spi_config);

    printf("\n================================================\n\n");
}
/**
 * @brief Build CM_SET_KEY.REQ frame
 * @param buf: Output buffer for the complete frame
 * @param src_mac: Source MAC address (your station)
 * @param nid: Network ID (7 bytes)
 * @param nmk: Network Membership Key (16 bytes)
 * @param cco_cap: CCo capability (0x00 = station, 0x02 = CCo capable)
 * @return Frame length in bytes
 */
uint16_t build_cm_set_key_req_frame(uint8_t *buf,
                                    const uint8_t src_mac[6],
                                    const uint8_t nid[7],
                                    const uint8_t nmk[16],
                                    uint8_t cco_cap)
{
    uint8_t *p = buf;

    // ============ Ethernet Header ============
    memcpy(p, HP_MGMT_DST, 6);     // DST: 00:B0:52:00:00:01
    p += 6;
    memcpy(p, src_mac, 6);          // SRC: Your MAC
    p += 6;
    *p++ = (ETH_TYPE_HOMEPLUG_MME >> 8) & 0xFF;  // EtherType MSB (0x88)
    *p++ = (ETH_TYPE_HOMEPLUG_MME & 0xFF);       // EtherType LSB (0xE1)

    // ============ HomePlug MME Header ============
    *p++ = 0x01;                    // MMV (Management Message Version)
    *p++ = (MMTYPE_CM_SET_KEY_REQ & 0xFF);       // MMTYPE LSB (0x08)
    *p++ = (MMTYPE_CM_SET_KEY_REQ >> 8) & 0xFF;  // MMTYPE MSB (0x60)
    *p++ = 0x00;                    // FMI (Fragmentation Management Info)
    *p++ = 0x00;

    // ============ CM_SET_KEY.REQ Payload ============
    *p++ = 0x01;                    // KeyType = NMK

    // MyNonce (4 bytes) = 0x00000000
    memset(p, 0x00, 4);
    p += 4;

    // YourNonce (4 bytes) = 0x00000000
    memset(p, 0x00, 4);
    p += 4;

    *p++ = 0x04;                    // PID = HLE protocol (0x04)

    // PRN (Protocol Run Number) - 2 bytes, little-endian
    *p++ = 0x00;
    *p++ = 0x00;

    *p++ = 0x00;                    // PMN (Protocol Message Number)
    *p++ = cco_cap;                 // CCoCap (0x00 = station, 0x02 = CCo capable)

    // NID (Network ID) - 7 bytes
    memcpy(p, nid, 7);
    p += 7;

    *p++ = 0x01;                    // NewEKS = NMK

    // NMK (Network Membership Key) - 16 bytes
    memcpy(p, nmk, 16);
    p += 16;
    *p++ = 0x00;
    *p++ = 0x00;
    *p++ = 0x00;

    uint16_t frame_len = (uint16_t)(p - buf);

    printf("\n=== CM_SET_KEY.REQ Frame Built ===\n");
    printf("Frame length: %u bytes\n", frame_len);
    printf("DST MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
           buf[0], buf[1], buf[2], buf[3], buf[4], buf[5]);
    printf("SRC MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
           buf[6], buf[7], buf[8], buf[9], buf[10], buf[11]);
    printf("EtherType: 0x%04X\n", (buf[12] << 8) | buf[13]);
    printf("MMTYPE: 0x%04X\n", (buf[15] << 8) | buf[14]);

    return frame_len;
}

/**
 * @brief Parse CM_SET_KEY.CNF frame
 * @param frame: Pointer to Ethernet frame (starting after SOF/length)
 * @param frame_len: Length of Ethernet frame
 * @return true if valid CM_SET_KEY.CNF, false otherwise
 */
bool parse_cm_set_key_cnf(const uint8_t *frame, uint16_t frame_len)
{
    if (frame_len < 14 + 4 + 18) {  // Eth header + MME header + minimum CNF payload
        printf("Frame too short for CM_SET_KEY.CNF\n");
        return false;
    }

    // Check EtherType
    uint16_t eth_type = (frame[12] << 8) | frame[13];
    if (eth_type != ETH_TYPE_HOMEPLUG_MME) {
        printf("Not a HomePlug MME frame (EtherType: 0x%04X)\n", eth_type);
        return false;
    }

    // Check MMType
    uint8_t mmv = frame[14];
    uint16_t mmtype = (frame[16] << 8) | frame[15];  // Little-endian

    printf("\n=== Parsing HomePlug MME ===\n");
    printf("MMV: 0x%02X\n", mmv);
    printf("MMTYPE: 0x%04X\n", mmtype);

    if (mmtype == MMTYPE_CM_SET_KEY_CNF) {
        // Parse CNF payload
        const uint8_t *payload = &frame[18];  // Skip Eth header (14) + MME header (4)

        uint8_t result = payload[0];

        printf("\n✓✓✓ CM_SET_KEY.CNF RECEIVED! ✓✓✓\n");
        printf("Result: 0x%02X (%s)\n", result,
               result == CM_SET_KEY_SUCCESS ? "SUCCESS" : "FAILURE");

        printf("MyNonce: %02X %02X %02X %02X\n",
               payload[1], payload[2], payload[3], payload[4]);
        printf("YourNonce: %02X %02X %02X %02X\n",
               payload[5], payload[6], payload[7], payload[8]);
        printf("PID: 0x%02X\n", payload[9]);
        printf("PRN: 0x%04X\n", (payload[11] << 8) | payload[10]);
        printf("PMN: 0x%02X\n", payload[12]);
        printf("CCoCap: 0x%02X\n", payload[13]);

        return (result == CM_SET_KEY_SUCCESS);
    }
    else if (mmtype == MMTYPE_CM_SET_KEY_REQ) {
        printf("Received CM_SET_KEY.REQ (echo?)\n");
        return false;
    }
    else {
        printf("Unknown MMTYPE: 0x%04X\n", mmtype);
        return false;
    }
}

/**
 * @brief Send CM_SET_KEY.REQ via QCA7005
 * @param module: Module identifier (not used currently)
 */
void QCA7005_Send_CM_SET_KEY_REQ(uint8_t module)
{
    uint8_t eth_frame[128];
    uint16_t frame_len;

    printf("\n========================================\n");
    printf("    SENDING CM_SET_KEY.REQ\n");
    printf("========================================\n");

    // Build the frame
    frame_len = build_cm_set_key_req_frame(eth_frame,
                                          myMAC,
                                          DEFAULT_NID,
                                          DEFAULT_NMK,
                                          0x00);  // Station mode

    // Print frame hex dump
/*
    printf("\nFrame hex dump:\n");
    for (uint16_t i = 0; i < frame_len; i++) {
        printf("%02X ", eth_frame[i]);
        if ((i + 1) % 16 == 0) printf("\n");
    }
    printf("\n");
*/

    // Send via QCA7005
    QCA7005_SendExternalFrame_16bit(module, eth_frame, frame_len);

    printf("CM_SET_KEY.REQ sent successfully\n");
    printf("========================================\n\n");
}
uint8_t NMK[16]; // Network Key. Will be initialized with a random key on each session.
uint8_t NID[] = {1, 2, 3, 4, 5, 6, 7}; // a default network ID. MSB bits 6 and 7 need to be 0.
uint8_t myMac[6]; // the MAC of the EVSE (derived from the esp32s3's MAC).
void setNmkAt(uint16_t index) {
    // sets the Network Membership Key (NMK) at a certain position in the transmit buffer
    for (uint8_t i=0; i<16; i++) txbuffer[index+i] = NMK[i]; // NMK
}


/**/

/*void randomizeNmk() {
    // randomize the Network Membership Key (NMK)
    for (uint8_t i=0; i<16; i++) NMK[i] = random(256); // NMK
}*/

void composeSetKey() {

    memset(txbuffer, 0x00, 60);  // clear buffer
    txbuffer[0]=0x00; // Destination MAC
    txbuffer[1]=0xB0;
    txbuffer[2]=0x52;
    txbuffer[3]=0x00;
    txbuffer[4]=0x00;
    txbuffer[5]=0x01;
    setMacAt(myMac, 6);  // Source MAC
    txbuffer[12]=0x88; // Protocol HomeplugAV
    txbuffer[13]=0xE1;
    txbuffer[14]=0x01; // version
    txbuffer[15]=0x08; // CM_SET_KEY.REQ
    txbuffer[16]=0x60;
    txbuffer[17]=0x00; // frag_index
    txbuffer[18]=0x00; // frag_seqnum
    txbuffer[19]=0x01; // 0 key info type
                     // 20-23 my nonce (0x00 in spec!)
                     // 24-27 your nonce
    txbuffer[28]=0x04; // 9 nw info pid

    txbuffer[29]=0x00; // 10 info prn
    txbuffer[30]=0x00; // 11
    txbuffer[31]=0x00; // 12 pmn
    txbuffer[32]=0x00; // 13 CCo capability
/*    setNidAt(33);    // 14-20 nid  7 bytes from 33 to 39*/
                     // Network ID to be associated with the key distributed herein.
                     // The 54 LSBs of this field contain the NID (refer to Section 3.4.3.1). The
                     // two MSBs shall be set to 0b00.
    txbuffer[40]=0x01; // NewEKS. Table A.8 01 is NMK.
    setNmkAt(41);
}
void qcaspi_write_burst(uint8_t *src, uint32_t len) {
    uint16_t total_len;
    uint8_t buf[10];

    buf[0] = 0xAA;
	  buf[1] = 0xAA;
	  buf[2] = 0xAA;
	  buf[3] = 0xAA;
	  buf[4] = (uint8_t)((len >> 0) & 0xFF);
	  buf[5] = (uint8_t)((len >> 8) & 0xFF);
	  buf[6] = 0;
	  buf[7] = 0;

    total_len = len + 10;
    // Write nr of bytes to write to SPI_REG_BFR_SIZE
/*

    qcaspi_write_register(SPI_REG_BFR_SIZE, total_len);

*/
    //Serial.printf("Write buffer bytes sent: %u\n", total_len);

//    Serial.print("[TX] ");
//    for(int x=0; x< len; x++) Serial.printf("%02x ",src[x]);
//    Serial.printf("\n");

//    Y1CSLOW();
//    SPI_BB_TransmitReceiveBuffer(&hspi_bb, tx, rx, 4);
//    Y1CSHIGH();


//    digitalWrite(PIN_QCA700X_CS, LOW);
//    SPI.transfer16(QCA7K_SPI_WRITE | QCA7K_SPI_EXTERNAL);      // Write External
//    SPI.transfer(buf, 8);     // Header
//    SPI.transfer(src, len);   // Data
//    SPI.transfer16(0x5555);   // Footer
//    digitalWrite(PIN_QCA700X_CS, HIGH);
}
/**
 * @brief Check for CM_SET_KEY.CNF response
 * @param module: Module identifier
 * @param timeout_ms: Timeout in milliseconds
 * @return true if CNF received with success, false otherwise
 */
bool QCA7005_Wait_CM_SET_KEY_CNF(uint8_t module, uint32_t timeout_ms)
{
    uint32_t start_time = HAL_GetTick();

    printf("Waiting for CM_SET_KEY.CNF (timeout: %lu ms)...\n", timeout_ms);

    while ((HAL_GetTick() - start_time) < timeout_ms) {
        // Check for available data
        uint16_t rx_len = qcaspi_read_register16(SPI_REG_RDBUF_BYTE_AVA);

        if (rx_len > 0 && rx_len != 0xFFFF) {
            printf("\nData available: %u bytes\n", rx_len);

            // Receive the frame
            spiQCA7005ReceiveEthFrame_16bit(module);

            // Parse received data in mySpiRxBuffer
            // Find the frame start (after SOF)
            int start = -1;
            for (uint16_t i = 0; i + 4 <= rx_len; i++) {
                if (mySpiRxBuffer[i]     == 0xAA &&
                    mySpiRxBuffer[i + 1] == 0xAA &&
                    mySpiRxBuffer[i + 2] == 0xAA &&
                    mySpiRxBuffer[i + 3] == 0xAA) {
                    start = i;
                    break;
                }
            }

            if (start >= 0 && start + 8 < SPI_Rx_Tx_Buffer_Size) {
                uint16_t frame_len = mySpiRxBuffer[start + 4] |
                                    (mySpiRxBuffer[start + 5] << 8);
                uint8_t *frame = &mySpiRxBuffer[start + 8];

                if (parse_cm_set_key_cnf(frame, frame_len)) {
                    return true;  // Success!
                }
            }
        }

        HAL_Delay(50);  // Poll every 50ms
    }

    printf("Timeout waiting for CM_SET_KEY.CNF\n");
    return false;
}

/**
 * @brief Complete CM_SET_KEY sequence with retry logic
 * @param module: Module identifier
 * @param max_retries: Maximum number of retry attempts
 * @return true if successful, false otherwise
 */
bool QCA7005_CM_SET_KEY_Sequence(uint8_t module, uint8_t max_retries)
{
/*
    printf("\n╔════════════════════════════════════════╗\n");
    printf("║   CM_SET_KEY SEQUENCE STARTING         ║\n");
    printf("╚════════════════════════════════════════╝\n");
*/

    for (uint8_t attempt = 1; attempt <= max_retries; attempt++) {
        printf("\n--- Attempt %u of %u ---\n", attempt, max_retries);

        // Check buffer space
        uint16_t space = qcaspi_read_register16(SPI_REG_WRBUF_SPC_AVA);
        printf("TX buffer space: %u bytes\n", space);

        if (space < 128) {
            printf("Insufficient buffer space, waiting...\n");
            HAL_Delay(500);
            continue;
        }

        // Send CM_SET_KEY.REQ
        QCA7005_Send_CM_SET_KEY_REQ(module);

        // Wait for CM_SET_KEY.CNF
        if (QCA7005_Wait_CM_SET_KEY_CNF(module, 3000)) {
/*
            printf("\n╔════════════════════════════════════════╗\n");
            printf("║   ✓✓✓ CM_SET_KEY SUCCESSFUL! ✓✓✓    ║\n");
            printf("╚════════════════════════════════════════╝\n");
*/
            return true;
        }

/*        printf("Attempt %u failed, retrying...\n", attempt);*/
        HAL_Delay(500);
    }

/*
    printf("\n╔════════════════════════════════════════╗\n");
    printf("║   ✗✗✗ CM_SET_KEY FAILED! ✗✗✗         ║\n");
    printf("╚════════════════════════════════════════╝\n");
*/
    return false;
}


static void ChargeByteSpiInit(void){

	hspi_bb.config.sck_port  = GPIOB;
	hspi_bb.config.sck_pin   = GPIO_PIN_13;

	hspi_bb.config.mosi_port = GPIOB;
	hspi_bb.config.mosi_pin  = GPIO_PIN_15;

	hspi_bb.config.miso_port = GPIOB;
	hspi_bb.config.miso_pin  = GPIO_PIN_14;

	hspi_bb.config.cs_port   = GPIOB;
	hspi_bb.config.cs_pin    = GPIO_PIN_12;

	//  hspi_bb.config.cpol      = SPI_BB_CPOL_LOW;
	//  hspi_bb.config.cpha      = SPI_BB_CPHA_1EDGE;
	hspi_bb.config.cpol      = SPI_BB_CPOL_HIGH;  // ← Mode 3
	hspi_bb.config.cpha      = SPI_BB_CPHA_2EDGE;

	hspi_bb.config.bit_order = SPI_BB_MSB_FIRST;
	hspi_bb.config.mode      = SPI_BB_MODE_MASTER;
	hspi_bb.config.delay_us  = 0;

	if (SPI_BB_Init(&hspi_bb)) {
	    printf("ChargeByte Bit-bang SPI initialized successfully\n");
	} else {
	  printf("ChargeByte Bit-bang SPI initialization failed\n");
	}
	SecCount = 5;
	HAL_Delay(500);

}

static void ReadSigBitBang(void){

    /*printf("\n=== Testing Bit-bang SPI ===\n");*/

    // Read signature using bit-bang
    uint16_t sig_bb = qcaspi_read_register16(SPI_REG_SIGNATURE);

    if (sig_bb == 0xAA55 || sig_bb == 0x5AA5) {
        printf("✓ Bit-bang SPI working! Signature: 0x%04X\n", sig_bb);
    } else {
        printf("✗ Bit-bang SPI failed. Got: 0x%04X\n", sig_bb);
    }

}


static void ReadMAC_ChargeByte(void){

    _Bool success = QCA7005_CM_SET_KEY_Sequence(1, 1);  // 3 retry attempts

    if (success) {
        printf("Network key established successfully!\n");
        printf("Ready for SLAC protocol\n");
        state++;
    } else {
        printf("Failed to establish network key\n");
        state = 0;  // Reset or handle error
    }

}

static uint16_t lastTick_CP_pkt = 0;
void SendPkt_CP(void){
    if ((HAL_GetTick() - lastTick_CP_pkt >= 10) && (PilotState == Preparing))
    {
    	lastTick_CP_pkt = HAL_GetTick();
//    	QCA7005_SendExternalFrame_16bit(1,DEFAULT_NMK,16);

    }
}


void ChargeByteInit(void){

	ChargeByteSpiInit();
	ReadSigBitBang();
	ReadMAC_ChargeByte();

}





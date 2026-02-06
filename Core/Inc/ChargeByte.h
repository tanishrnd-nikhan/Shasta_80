/*
 * ChargeByte.h
 *
 *  Created on: Jan 12, 2026
 *      Author: ankit
 */

#ifndef INC_CHARGEBYTE_H_
#define INC_CHARGEBYTE_H_

#include "main.h"
#include"stdio.h"
#include "string.h"
#include "spi_bitbang.h"
#include <stdint.h>







//#define QCA_SPI_16BIT
#define YELLOWBEET_1    1
#define YELLOWBEET_2    2
#define SPI_Rx_Tx_Buffer_Size 2100

#define	SPI_REG_BFR_SIZE        0x0100
#define SPI_REG_WRBUF_SPC_AVA   0x0200
#define SPI_REG_RDBUF_BYTE_AVA  0x0300
#define SPI_REG_SPI_CONFIG      0x0400
#define SPI_REG_INTR_CAUSE      0x0C00
#define SPI_REG_INTR_ENABLE     0x0D00
#define SPI_REG_RDBUF_WATERMARK 0x1200
#define SPI_REG_WRBUF_WATERMARK 0x1300
#define SPI_REG_SIGNATURE       0x1A00
#define SPI_REG_ACTION_CTRL     0x1B00

// MMTypes
#define MMTYPE_CM_SET_KEY_REQ   0x6008
#define MMTYPE_CM_SET_KEY_CNF   0x6009

// Ethernet Type
#define ETH_TYPE_HOMEPLUG_MME   0x88E1
// Special HomePlug management destination MAC
#define HP_MGMT_MAC {0x00, 0xB0, 0x52, 0x00, 0x00, 0x01}

// Result codes
#define CM_SET_KEY_SUCCESS      0x00
#define CM_SET_KEY_FAILURE      0x01









typedef struct {
    uint8_t  key_type;       // 0x01 = NMK
    uint8_t  my_nonce[4];    // 0x00000000
    uint8_t  your_nonce[4];  // 0x00000000
    uint8_t  pid;            // 0x04 (HLE protocol)
    uint16_t prn;            // 0x0000
    uint8_t  pmn;            // 0x00
    uint8_t  cco_cap;        // CCo capability (station role)
    uint8_t  nid[7];         // Network ID
    uint8_t  new_eks;        // 0x01 = NMK
    uint8_t  nmk[16];        // New NMK
} cm_set_key_req_t;


typedef struct {
    uint8_t dst[6];
    uint8_t src[6];
    uint16_t eth_type;   // 0x88E1 = HomePlug MME
} eth_hdr_t;

typedef struct {
    uint8_t  mmv;        // Management Message Version (0x00)
    uint16_t mmtype;     // Management Message Type (e.g. 0x6008 = CM_SET_KEY.REQ)
    uint8_t  oui[3];     // 00:B0:52 (HomePlug / Qualcomm OUI)
} hp_mme_hdr_t;


#pragma pack(push, 1)
#pragma pack(pop)
#pragma pack(push, 1)

// CM_SET_KEY.CNF payload
typedef struct {
    uint8_t  result;         // 0x00 = Success, 0x01 = Failure
    uint8_t  my_nonce[4];    // Echo of original nonce
    uint8_t  your_nonce[4];  // Echo of original nonce
    uint8_t  pid;            // Protocol ID
    uint16_t prn;            // Protocol Run Number
    uint8_t  pmn;            // Protocol Message Number
    uint8_t  cco_cap;        // CCo capability
} cm_set_key_cnf_t;

#pragma pack(pop)






void Y1CSHIGH(void);
void Y1CSLOW(void);
void QCA7005_SendExternalFrame(uint8_t module, const uint8_t *data, uint16_t len);

void ChargeByteInit(void);



// Special HomePlug management destination MAC
static const uint8_t hp_mgmt_dst[6] = {0x00, 0xB0, 0x52, 0x00, 0x00, 0x01};

#define ETH_TYPE_HOMEPLUG_MME   0x88E1
#define MMTYPE_CM_SET_KEY_REQ   0x6008   // CM_SET_KEY.REQ


#define QCA7K_SPI_READ (1 << 15)                // MSB(15) of each command (16 bits) is the read(1) or write(0) bit.
#define QCA7K_SPI_WRITE (0 << 15)
#define QCA7K_SPI_INTERNAL (1 << 14)            // MSB(14) sets the Internal Registers(1) or Data Buffer(0)
#define QCA7K_SPI_EXTERNAL (0 << 14)






#endif /* INC_CHARGEBYTE_H_ */

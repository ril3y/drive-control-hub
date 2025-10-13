/**
 * @file crc8.h
 * @brief CRC8 Calculation Module
 * 
 * Implements CRC8 calculation per the Golf Cart CAN Protocol specification.
 * Uses polynomial 0x07 with initial value 0x00.
 */

#ifndef CRC8_H
#define CRC8_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/* CRC8 Configuration per protocol spec */
#define CRC8_POLYNOMIAL    0x07
#define CRC8_INITIAL_VALUE 0x00

/* CRC8 Instance for table-based optimization (optional) */
typedef struct {
    /* Lookup table for faster CRC calculation */
    uint8_t table[256];
    bool table_initialized;
    
    /* Statistics */
    uint32_t calculations_performed;
    
} crc8_t;

/* Function Prototypes */

/**
 * @brief Calculate CRC8 checksum (direct calculation)
 * @param data Pointer to data buffer
 * @param length Length of data in bytes
 * @return CRC8 checksum
 * 
 * @note This implements the exact algorithm from the protocol spec:
 *       Polynomial: 0x07, Initial value: 0x00
 */
uint8_t crc8_calculate(const uint8_t *data, size_t length);

/**
 * @brief Initialize CRC8 instance with lookup table
 * @param crc Pointer to CRC8 instance
 * 
 * @note This pre-calculates a lookup table for faster CRC calculation.
 *       Optional - you can use crc8_calculate() directly without this.
 */
void crc8_init(crc8_t *crc);

/**
 * @brief Calculate CRC8 using lookup table (faster)
 * @param crc Pointer to initialized CRC8 instance
 * @param data Pointer to data buffer
 * @param length Length of data in bytes
 * @return CRC8 checksum
 */
uint8_t crc8_calculate_fast(crc8_t *crc, const uint8_t *data, size_t length);

/**
 * @brief Verify CRC8 checksum
 * @param data Pointer to data buffer (including CRC byte at end)
 * @param length Total length including CRC byte
 * @return true if CRC is valid
 * 
 * @note Assumes CRC is the last byte of the data buffer
 */
bool crc8_verify(const uint8_t *data, size_t length);

/**
 * @brief Append CRC8 to data buffer
 * @param data Pointer to data buffer (must have space for CRC)
 * @param data_length Length of data (excluding CRC)
 * 
 * @note Buffer must have at least data_length + 1 bytes allocated
 */
void crc8_append(uint8_t *data, size_t data_length);

/**
 * @brief Self-test CRC8 implementation
 * @return true if all test vectors pass
 * 
 * @note Tests the CRC8 implementation against known test vectors
 */
bool crc8_self_test(void);

/**
 * @brief Get CRC8 for a single byte (useful for streaming)
 * @param crc Current CRC value
 * @param data Byte to process
 * @return Updated CRC value
 */
uint8_t crc8_update(uint8_t crc, uint8_t data);

#ifdef __cplusplus
}
#endif

#endif /* CRC8_H */
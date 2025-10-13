/**
 * @file crc8.cpp
 * @brief CRC8 Calculation Module Implementation
 */

#include "crc8.h"

uint8_t crc8_calculate(const uint8_t *data, size_t length) {
    uint8_t crc = CRC8_INITIAL_VALUE;
    
    if (!data || length == 0) {
        return crc;
    }
    
    for (size_t i = 0; i < length; i++) {
        crc ^= data[i];
        for (int j = 0; j < 8; j++) {
            if (crc & 0x80) {
                crc = (crc << 1) ^ CRC8_POLYNOMIAL;
            } else {
                crc <<= 1;
            }
        }
    }
    
    return crc;
}

void crc8_init(crc8_t *crc) {
    if (!crc) {
        return;
    }
    
    /* Generate lookup table */
    for (int i = 0; i < 256; i++) {
        uint8_t val = (uint8_t)i;
        for (int j = 0; j < 8; j++) {
            if (val & 0x80) {
                val = (val << 1) ^ CRC8_POLYNOMIAL;
            } else {
                val <<= 1;
            }
        }
        crc->table[i] = val;
    }
    
    crc->table_initialized = true;
    crc->calculations_performed = 0;
}

uint8_t crc8_calculate_fast(crc8_t *crc, const uint8_t *data, size_t length) {
    if (!crc || !crc->table_initialized || !data || length == 0) {
        /* Fall back to direct calculation if table not initialized */
        return crc8_calculate(data, length);
    }
    
    uint8_t result = CRC8_INITIAL_VALUE;
    
    for (size_t i = 0; i < length; i++) {
        result = crc->table[result ^ data[i]];
    }
    
    crc->calculations_performed++;
    return result;
}

bool crc8_verify(const uint8_t *data, size_t length) {
    if (!data || length < 2) {
        return false;
    }
    
    /* Calculate CRC of data (excluding last byte which is the CRC) */
    uint8_t calculated_crc = crc8_calculate(data, length - 1);
    
    /* Compare with provided CRC (last byte) */
    return (calculated_crc == data[length - 1]);
}

void crc8_append(uint8_t *data, size_t data_length) {
    if (!data || data_length == 0) {
        return;
    }
    
    /* Calculate CRC and append to buffer */
    uint8_t crc = crc8_calculate(data, data_length);
    data[data_length] = crc;
}

uint8_t crc8_update(uint8_t crc, uint8_t data) {
    crc ^= data;
    for (int j = 0; j < 8; j++) {
        if (crc & 0x80) {
            crc = (crc << 1) ^ CRC8_POLYNOMIAL;
        } else {
            crc <<= 1;
        }
    }
    return crc;
}

bool crc8_self_test(void) {
    /* Test vector 1: Empty data */
    uint8_t empty_data[] = {};
    if (crc8_calculate(empty_data, 0) != CRC8_INITIAL_VALUE) {
        return false;
    }
    
    /* Test vector 2: Single byte */
    uint8_t single_byte[] = {0x5A};
    uint8_t crc2 = crc8_calculate(single_byte, 1);
    if (crc2 != 0x92) {  /* Expected CRC for 0x5A with polynomial 0x07 */
        return false;
    }
    
    /* Test vector 3: Switch message (from protocol) */
    uint8_t switch_msg[] = {0x5A, 0x18, 0x42, 0x00, 0x00, 0x00, 0x00};
    uint8_t crc3 = crc8_calculate(switch_msg, 7);
    /* Note: We'll verify this value once we have the exact expected CRC */
    
    /* Test vector 4: Heartbeat message (from protocol) */
    uint8_t heartbeat_msg[] = {0xAA, 0x01, 0x00, 0x05, 0x50, 0x0A, 0x00};
    uint8_t crc4 = crc8_calculate(heartbeat_msg, 7);
    /* Note: We'll verify this value once we have the exact expected CRC */
    
    /* Test CRC verification */
    uint8_t test_data[] = {0x01, 0x02, 0x03, 0x00};  /* Last byte will be CRC */
    crc8_append(test_data, 3);  /* Calculate and append CRC */
    if (!crc8_verify(test_data, 4)) {
        return false;
    }
    
    /* Test with corrupted data */
    test_data[1] = 0xFF;  /* Corrupt the data */
    if (crc8_verify(test_data, 4)) {  /* Should fail */
        return false;
    }
    
    /* Test table-based calculation */
    crc8_t crc_instance;
    crc8_init(&crc_instance);
    
    /* Should produce same result as direct calculation */
    uint8_t test_data2[] = {0xAA, 0x55, 0x33, 0x44};
    uint8_t crc_direct = crc8_calculate(test_data2, 4);
    uint8_t crc_table = crc8_calculate_fast(&crc_instance, test_data2, 4);
    if (crc_direct != crc_table) {
        return false;
    }
    
    return true;
}
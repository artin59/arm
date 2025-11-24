#ifndef CRC_H
#define CRC_H

#include <stdint.h>
#include <stddef.h>

void crc_init(void);

uint32_t crc_calc(uint8_t *data, size_t n);

#endif

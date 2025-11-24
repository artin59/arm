#include "crc.h"

void crc_init(void) {

}

uint32_t crc_calc(uint8_t *data, size_t n) {
	uint32_t crc = 0xFFFFFFFF;
	while (n --) {
		uint8_t byte = *(data ++);
		crc ^= byte;
		for (int i = 7; i >= 0; i --) {
			crc = (crc >> 1) ^ (0xEDB88320 & (-(crc & 1)));
		}
	}
	return ~crc;
}

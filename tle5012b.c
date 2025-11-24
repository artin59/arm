#include "tle5012b.h"

#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include <string.h>
#include <stm32f3xx.h>

#include "spi.h"

static void spi_select(void) {
	spi_mode(SPI_3WIRE);

	GPIOC->BSRR = GPIO_BSRR_BR_14;
}

static void spi_deselect(void) {
	GPIOC->BSRR = GPIO_BSRR_BS_14;
}

void byteorder(uint16_t *data, int len) {
	for (int i = 0; i < len; i ++) {
		union {
			uint8_t u8[2];
			uint16_t u16;
		} u;
		u.u8[0] = (data[i] >> 8) & 0xff;
		u.u8[1] = data[i] & 0xff;
		data[i] = u.u16;
	}
}

static void tle5012b_update() {
	spi_select();
	for (volatile int i = 0; i < 100; i ++);
	spi_deselect();
}

// NOTE: len = 1 reads 1 register
// len > 1 reads len-1 registers then the safety word
static void tle5012b_read(uint8_t addr, uint16_t *buf, size_t len, bool upd) {
	// TODO: reinitializing spi is a hack
	// for some reason reading back incorrect data otherwise after 1st read
	// reinitializing spi seems to clear any "bad" data so every read is 1st
	spi_init();

	spi_select();

	uint16_t command = 0;
	command |= 1 << 15;
	command |= (addr & 0x3f) << 4;
	command |= ((len - 1) & 0xf);
	if (addr >= 0x05 && addr <= 0x11) {
		command |= 0xa << 11;
	}
	if (upd) {
		command |= 1 << 10;
	}

	byteorder(&command, 1);

	spi_transceive((uint8_t *) &command, NULL, 2);
	spi_transceive(NULL, (uint8_t *) buf, len * 2);

	byteorder(buf, len);

	spi_deselect();
}

static void tle5012b_write(uint8_t addr, const uint16_t *buf, size_t len) {
	if (len > 16) len = 16;

	spi_select();

	uint16_t command = 0;
	command |= (addr & 0x3f) << 4;
	command |= ((len - 1) & 0xf);
	if (addr >= 0x05 && addr <= 0x11) {
		command |= 0xa << 11;
	}

	uint16_t tmp[17];
	tmp[0] = command;
	memcpy(tmp + 1, buf, len * 2);

	byteorder(tmp, len + 1);

	spi_transceive((uint8_t *) tmp, NULL, (len + 1) * 2);

	spi_deselect();
}

void tle5012b_init(void) {
	GPIOC->MODER |= GPIO_MODER_MODER14_0;
	spi_deselect();
}

bool tle5012b_config(void) {
	uint16_t mod_1;
	tle5012b_read(0x06, &mod_1, 1, false);
	// Set FIR_MD to 0b01, tupd = 42.7us
	mod_1 = (mod_1 & (~0xC000)) | 0x4000;
	tle5012b_write(0x06, &mod_1, 1);

	uint16_t mod_2;
	tle5012b_read(0x08, &mod_2, 1, false);
	// Clear PREDICT and AUTOCAL, set scale to 1x
	mod_2 = (mod_2 & (~0x07) & (~0x7FF0)) | (0x080) << 4;
	tle5012b_write(0x08, &mod_2, 1);

	uint16_t mod_1_read;
	uint16_t mod_2_read;
	tle5012b_read(0x06, &mod_1_read, 1, false);
	tle5012b_read(0x08, &mod_2_read, 1, false);

	return (mod_1 == mod_1_read) && (mod_2 == mod_2_read);
}

void tle5012b_poll(struct tle5012b_data *data) {
	tle5012b_update();
	uint16_t buf[2];
	tle5012b_read(0x02, buf, 2, true);

	if (!(buf[1] & (1 << 12))) {
		data->position = NAN;
		return;
	}

	data->position = ((int16_t)(buf[0] << 1)) >> 1;
	data->position *= 2 * M_PI / (1 << 15);
}

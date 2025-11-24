#include "drv8320.h"

#include <stm32f3xx.h>

#include "spi.h"
#include "drv8320_regs.h"

static void spi_select(void) {
	spi_mode(SPI_4WIRE);

	GPIOB->BSRR = GPIO_BSRR_BR_12;
}

static void spi_deselect(void) {
	GPIOB->BSRR = GPIO_BSRR_BS_12;
}

static uint16_t register_manip(uint16_t val) {
	uint8_t tx[2];
	uint8_t rx[2];

	tx[0] = (val >> 8) & 0xff;
	tx[1] = val & 0xff;

	spi_select();

	spi_transceive(tx, rx, 2);

	spi_deselect();

	val = ((rx[0] & 0xff) << 8) | (rx[1] & 0xff);
	return val & 0x7ff;
}

static uint16_t register_write(uint8_t addr, uint16_t val) {
	uint16_t tx = 0;
	tx |= (addr & 0xf) << 11;
	tx |= val & 0x7ff;

	return register_manip(tx);
}

static uint16_t register_read(uint8_t addr) {
	uint16_t tx = 0x8000;
	tx |= (addr & 0xf) << 11;

	return register_manip(tx);
}

void drv8320_init(void) {
	GPIOA->MODER |= GPIO_MODER_MODER0_0;
	GPIOB->MODER |=	GPIO_MODER_MODER12_0;
	spi_deselect();

	drv8320_enable();
}

bool drv8320_config(void) {
	register_write(DRV8320_CTRL, DRV8320_CTRL_PWM_MODE_1PWM);

	if (register_read(DRV8320_CTRL) != DRV8320_CTRL_PWM_MODE_1PWM) {
		return false;
	}

	return true;
}

void drv8320_enable(void) {
	GPIOA->BSRR = GPIO_BSRR_BS_0;
}

void drv8320_disable(void) {
	GPIOA->BSRR = GPIO_BSRR_BR_0;
}

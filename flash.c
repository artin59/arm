#include "flash.h"

#include <stm32f3xx.h>

void flash_init(void) {

}

void flash_unlock(void) {
	FLASH->KEYR = 0x45670123;
	FLASH->KEYR = 0xCDEF89AB;
}

void flash_lock(void) {
	FLASH->CR |= FLASH_CR_LOCK;
}

bool flash_erase(void *address) {
	FLASH->CR = FLASH_CR_PER;

	FLASH->AR = (uint32_t) address;
	FLASH->CR = FLASH_CR_PER | FLASH_CR_STRT;

	while (FLASH->SR & FLASH_SR_BSY);
	if (!(FLASH->SR & FLASH_SR_EOP)) {
		FLASH->SR = FLASH_SR_EOP;
	}

	FLASH->CR = 0;

	return true;
}

bool flash_program(void *address, uint16_t *data, size_t len) {
	FLASH->CR = FLASH_CR_PG;

	volatile uint16_t *dest = address;
	for (size_t i = 0; i < len; i ++) {
		dest[i] = data[i];

		while (FLASH->SR & FLASH_SR_BSY);

		uint32_t sr = FLASH->SR;
		if (!(sr & FLASH_SR_EOP) || (sr & (~FLASH_SR_EOP))) {
			FLASH->SR = sr;
			FLASH->CR = 0;
			return false;
		}
	}

	FLASH->CR = 0;

	return true;
}

bool flash_check_lock(void) {
	return FLASH->CR & FLASH_CR_LOCK;
}

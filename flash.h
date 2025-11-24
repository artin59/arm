#ifndef FLASH_H
#define FLASH_H

#define FLASH_PAGE_SIZE 2048

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

void flash_init(void);

void flash_unlock(void);

void flash_lock(void);

bool flash_erase(void *address);

bool flash_program(void *address, uint16_t *data, size_t len);

bool flash_check_lock(void);

#endif

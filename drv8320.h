#ifndef DRV8320_H
#define DRV8320_H

#include <stdbool.h>

void drv8320_init(void);

bool drv8320_config(void);

void drv8320_enable(void);

void drv8320_disable(void);

#endif

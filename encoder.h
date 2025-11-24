#ifndef ENCODER_H
#define ENCODER_H

#include <stdint.h>
#include <stdbool.h>

enum encoder_dir {
	ENCODER_FORWARD,
	ENCODER_BACKWARD,
};

void encoder_init(void);

void encoder_enable(void);

void encoder_disable(void);

void encoder_direction(enum encoder_dir dir);

bool encoder_valid(void);

uint32_t encoder_count(void);

#endif

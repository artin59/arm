#ifndef OUTPUT_H
#define OUTPUT_H

#include <stdint.h>

#define OUTPUT_STEP_OFF 255
#define OUTPUT_STEP_UV 0
#define OUTPUT_STEP_UW 1
#define OUTPUT_STEP_VW 2
#define OUTPUT_STEP_VU 3
#define OUTPUT_STEP_WU 4
#define OUTPUT_STEP_WV 5

void output_init(void);

void output_set_duty_cycle(uint16_t duty_cycle);

uint16_t output_get_duty_cycle(void);

void output_step(uint8_t step);

uint8_t output_get_step(void);

#endif

#ifndef ADC_H
#define ADC_H

#include "board.h"

#define ADC_CURRENT_DCLINK 0
#define ADC_CURRENT_LOWSIDE 1

#define ADC_VREF 3.3f
#define ADC_BITS 12
#define ADC_MULT (ADC_VREF / ((float) (1 << ADC_BITS)))

#if BOARD == SPARKMAX
#define ADC_CURRENT_MODE ADC_CURRENT_DCLINK
#define ADC_CURRENT_OFFSET 0
#define ADC_CHANNEL_VOLTAGE 0
#define ADC_CHANNEL_CURRENT 1
#define ADC_CHANNEL_MOTOR_TEMP 2
#define ADC_CHANNELS 3
#elif BOARD == VROOM2
#define ADC_CURRENT_MODE ADC_CURRENT_LOWSIDE
#define ADC_CURRENT_OFFSET 1
#define ADC_CHANNEL_VOLTAGE 0
#define ADC_CHANNEL_CURRENT_U 1
#define ADC_CHANNEL_CURRENT_V 2
#define ADC_CHANNEL_CURRENT_W 3
#define ADC_CHANNEL_MOTOR_TEMP 4
#define ADC_CHANNELS 5
#endif

void adc_init(void);

void adc_trigger(void);

void adc_sample_periods(float periods[ADC_CHANNELS]);

#endif

#include "analog.h"

#include <math.h>

#include "adc.h"
#include "control.h"
#include "output.h"
#include "config.h"

static volatile uint16_t adc_data[ADC_CHANNELS];
static uint16_t filter_val[ADC_CHANNELS];

#if ADC_CURRENT_MODE == ADC_CURRENT_LOWSIDE
#define ADC_CHANNEL_CURRENT ADC_CHANNEL_CURRENT_U
#endif

void analog_handle_data(
		int channel,
		const volatile uint16_t *arr,
		int N,
		int stride) {

#if ADC_CURRENT_MODE == ADC_CURRENT_LOWSIDE
	if (channel == ADC_CHANNEL_CURRENT_U) {
		uint8_t step = output_get_step();
		switch (step) {
			case OUTPUT_STEP_VU:
			case OUTPUT_STEP_WU:
				break;
			default:
				return;
		}
		channel = ADC_CHANNEL_CURRENT;
	}

	if (channel == ADC_CHANNEL_CURRENT_V) {
		uint8_t step = output_get_step();
		switch (step) {
			case OUTPUT_STEP_UV:
			case OUTPUT_STEP_WV:
				break;
			default:
				return;
		}
		channel = ADC_CHANNEL_CURRENT;
	}

	if (channel == ADC_CHANNEL_CURRENT_W) {
		uint8_t step = output_get_step();
		switch (step) {
			case OUTPUT_STEP_UW:
			case OUTPUT_STEP_VW:
				break;
			default:
				return;
		}
		channel = ADC_CHANNEL_CURRENT;
	}
#endif

	uint32_t val = adc_data[channel];
	uint16_t a = filter_val[channel];

	for (int i = 0; i < N; i ++) {
		uint32_t sample = arr[i * stride];

		val = (val * (65535 - a)) / 65535;
		val += (sample * a) / 65535;
	}
	adc_data[channel] = val;
}

void analog_trigger(void) {
	struct control_msg msg;

	msg.type = CONTROL_MSG_ADC_INPUT_VOLTAGE;
	msg.adc_input_voltage = adc_data[ADC_CHANNEL_VOLTAGE];
	control_handle_msg(&msg);

	msg.type = CONTROL_MSG_ADC_OUTPUT_CURRENT;
	int32_t current = adc_data[ADC_CHANNEL_CURRENT];
#if ADC_CURRENT_OFFSET == 1
	current = current - (1 << (ADC_BITS - 1));
#endif

#if ADC_CURRENT_MODE == ADC_CURRENT_LOWSIDE
	current *= output_get_duty_cycle();
	current /= 65535;
#endif
	msg.adc_output_current = current;
	control_handle_msg(&msg);

	msg.type = CONTROL_MSG_ADC_MOTOR_TEMP;
	msg.adc_motor_temp = adc_data[ADC_CHANNEL_MOTOR_TEMP];
	control_handle_msg(&msg);
}

void analog_init(void) {
	for (int i = 0; i < ADC_CHANNELS; i ++) {
		adc_data[i] = 0;
	}

	float w = 2.0f * M_PI * config.adc_filter_hz;
	float sample_periods[ADC_CHANNELS];
	adc_sample_periods(sample_periods);

	for (int i = 0; i < ADC_CHANNELS; i ++) {
		float val = w * sample_periods[i];
		filter_val[i] = (val / (val + 1)) * 65535.0f;
	}
}

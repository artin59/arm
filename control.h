#ifndef CONTROL_H
#define CONTROL_H

#include <stdint.h>
#include <FreeRTOS.h>

enum control_msg_type {
	CONTROL_MSG_STOP,
	CONTROL_MSG_RAW_SETPOINT,
	CONTROL_MSG_VELOCITY_SETPOINT,
	CONTROL_MSG_POSITION_SETPOINT,
	CONTROL_MSG_ADC_INPUT_VOLTAGE,
	CONTROL_MSG_ADC_OUTPUT_CURRENT,
	CONTROL_MSG_ADC_MOTOR_TEMP,
};

struct telem_data {
	float voltage;
	float current;
	float temp;
};

struct control_msg {
	enum control_msg_type type;
	union {
		int16_t raw_setpoint;
		float float_setpoint;
		uint16_t adc_input_voltage;
		int32_t adc_output_current;
		uint16_t adc_motor_temp;
	};
};

void control_init(void);

void control_halt(void);

void control_handle_msg(const struct control_msg *msg);

void control_handle_msg_isr(
		const struct control_msg *msg,
		BaseType_t *task_woken);

#endif

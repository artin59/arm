#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>
#include <pid.h>

struct config_t {
	uint32_t config_ver;
	uint8_t can_id_type;
	uint8_t can_id_manu;
	uint8_t can_id_dev;
	uint8_t motor_type; // 0 - brushless, 1 - brushed
	float adc_input_voltage_scale;
	float adc_output_current_scale;
	float undervoltage_threshold_low;
	float undervoltage_threshold_high;
	float current_cutoff;
	float adc_filter_hz;
	uint8_t enc2_mode; // 0 - not used, 1 - optional, 2 - required
	uint8_t pid_enc; // 0 - disabled, 1 - enc, 2 - enc inverted, 3 - enc2, 4 - enc2 inverted
	uint8_t enc2_pwm_type; // 0 - REV through bore, 1 - TLE5012B
	uint8_t _res2;
	struct pid_params *pid_pos;
	struct pid_params *pid_vel;
};

extern struct config_t config;

#endif

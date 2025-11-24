#include "pid.h"

#include <math.h>

void pid_init(struct pid *pid, const struct pid_params *params) {
	if (!params) return;

	pid_reset(pid, params);
}

void pid_reset(struct pid *pid, const struct pid_params *params) {
	if (!params) return;

	(void) params;

	pid->value = 0;
	pid->setpoint = 0;
	pid->_integral = 0;
	pid->_last_error = NAN;
}

float pid_run(struct pid *pid, const struct pid_params *params) {
	if (!params) return NAN;

	float error = pid->setpoint - pid->value;
	float p = error * params->kp;

	pid->_integral += error;
	if (pid->_integral > params->limit) pid->_integral = params->limit;
	if (pid->_integral < -params->limit) pid->_integral = -params->limit;

	float i = pid->_integral * params->ki;

	float derivative = 0;
	if (!isnan(pid->_last_error)) {
		derivative = error - pid->_last_error;
	}
	pid->_last_error = error;

	float d = derivative * params->kd;

	float pidv = p + i + d;

	float ff = 0;
	if (fabs(derivative) < params->friction_ff_cutoff) {
		float scale = 1 - fabs(derivative) / params->friction_ff_cutoff;
		float amp = params->friction_ff_amp * scale;
		if (fabs(pidv) > params->friction_ff_deadband) {
			if (pidv > 0) ff = amp;
			else ff = -amp;
		}
	}

	return pidv + ff;
}

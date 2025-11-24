#ifndef PID_H
#define PID_H

// NOTE: this is a config struct, do not reorder members for compatibility
struct pid_params {
	float kp;
	float ki;
	float kd;
	float limit;
	float friction_ff_cutoff;
	float friction_ff_amp;
	float friction_ff_deadband;
};

struct pid {
	float value;
	float setpoint;
	float _integral;
	float _last_error;
};

void pid_init(struct pid *pid, const struct pid_params *params);

void pid_reset(struct pid *pid, const struct pid_params *params);

float pid_run(struct pid *pid, const struct pid_params *params);

#endif

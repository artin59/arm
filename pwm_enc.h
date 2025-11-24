#ifndef PWM_ENC_H
#define PWM_ENC_H

struct pwm_enc_data {
	float position; // radians
};

void pwm_enc_init(void);

void pwm_enc_poll(struct pwm_enc_data *data);

#endif

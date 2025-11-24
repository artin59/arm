#include "pwm_enc.h"
#include <stm32f3xx.h>
#include <math.h>
#include "config.h"

void pwm_enc_init(void) {
	RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
	RCC->APB2RSTR |= RCC_APB2RSTR_TIM1RST;
	RCC->APB2RSTR &= ~RCC_APB2RSTR_TIM1RST;

	GPIOA->MODER &=	(~GPIO_MODER_MODER8_Msk);
	GPIOA->MODER |=	GPIO_MODER_MODER8_1;
	GPIOA->AFR[1] |= 6 << GPIO_AFRH_AFRH0_Pos;

	TIM1->PSC = 2 - 1;
	TIM1->CCMR1 = TIM_CCMR1_CC1S_0 | TIM_CCMR1_CC2S_1;
	TIM1->CCER = TIM_CCER_CC2P | TIM_CCER_CC1E | TIM_CCER_CC2E;
	TIM1->SMCR = (0x5 << TIM_SMCR_TS_Pos) | (0x4 << TIM_SMCR_SMS_Pos);
	TIM1->CR1 |= TIM_CR1_CEN;
}

void pwm_enc_poll(struct pwm_enc_data *data) {
	(void) data;

	if (config.enc2_pwm_type == 0) {
		// TODO check validity and staleness of data
		uint32_t us = TIM1->CCR2 / 36;
		if (us < 1) us = 1;
		if (us > 1024) us = 1024;

		data->position = 2 * M_PI * (((float) us) - 1.0) / 1023.0;
	} else if (config.enc2_pwm_type == 1) {
		// Reading CCR1 and CCR2 is not atomic, but probably fine
		float duty = TIM1->CCR2 / TIM1->CCR1;
		if (duty < 0.04125 || duty > 0.95875) {
			data->position = NAN;
		} else {
			data->position = 2 * M_PI * (duty - 0.0625) / (0.9375 - 0.0625);
		}
	}
}

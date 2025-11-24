#include "encoder.h"

#include <stm32f3xx.h>

#include "board.h"
#include "config.h"
#include "output.h"

static volatile enum encoder_dir direction;

static volatile uint8_t enable;

static volatile bool valid;

static uint8_t prev_value;
static volatile uint32_t count;

static const int enc_table[8] = {
	0, 1, 3, 2, 5, 6, 4, 0
};

static void update_encoders(void) {
#if BOARD == SPARKMAX
	uint32_t pa_idr = GPIOA->IDR;
	uint32_t pb_idr = GPIOB->IDR;

	uint8_t enc =
		((pa_idr >> 15) & 1) |
		((pb_idr >> 3) & 1) << 1 |
		((pa_idr >> 9) & 1) << 2;
#elif BOARD == VROOM2
	uint32_t pa_idr = GPIOA->IDR;
	uint32_t pb_idr = GPIOB->IDR;

	uint8_t enc =
		((pb_idr >> 7) & 1) |
		((pb_idr >> 6) & 1) << 1 |
		((pa_idr >> 15) & 1) << 2;
#endif

	uint8_t step = 0;
	if (enable) {
		switch (config.motor_type) {
			case 0:
				switch (enc) {
					default:
					case 0:
					case 8:
						step = OUTPUT_STEP_OFF;
						break;
					case 5:
						step = OUTPUT_STEP_UW;
						break;
					case 4:
						step = OUTPUT_STEP_UV;
						break;
					case 6:
						step = OUTPUT_STEP_WV;
						break;
					case 2:
						step = OUTPUT_STEP_WU;
						break;
					case 3:
						step = OUTPUT_STEP_VU;
						break;
					case 1:
						step = OUTPUT_STEP_VW;
						break;
				}
				break;
			case 1:
				step = OUTPUT_STEP_UV;
				break;
			default:
				step = OUTPUT_STEP_OFF;
				break;
		}
	} else {
		step = OUTPUT_STEP_OFF;
	}

	if (step != OUTPUT_STEP_OFF && direction) {
		step = (step + 3) % 6;
	}

	output_step(step);

	bool _valid = enc != 0 && enc != 7;
	valid = _valid;

	if (_valid && prev_value != 0 && prev_value != 7) {
		int diff = enc_table[enc] - enc_table[prev_value];
		if (diff != 3 && diff != -3) {
			if (diff > 3) diff = diff - 6;
			if (diff < -3) diff = diff + 6;
			count -= diff;
		}
	}
	prev_value = enc;
}

static void irq_handler(void) {
#if BOARD == SPARKMAX
	EXTI->PR = EXTI_PR_PR3 | EXTI_PR_PR9 | EXTI_PR_PR15;
#elif BOARD == VROOM2
	EXTI->PR = EXTI_PR_PR6 | EXTI_PR_PR7 | EXTI_PR_PR15;
#endif
	update_encoders();
}

#if BOARD == SPARKMAX
void EXTI3_IRQHandler(void) {
	irq_handler();
}

void EXTI9_5_IRQHandler(void) {
	irq_handler();
}

void EXTI15_10_IRQHandler(void) {
	irq_handler();
}
#elif BOARD == VROOM2
void EXTI9_5_IRQHandler(void) {
	irq_handler();
}

void EXTI15_10_IRQHandler(void) {
	irq_handler();
}
#endif

void encoder_init(void) {
	direction = ENCODER_FORWARD;
	enable = 0;

#if BOARD == SPARKMAX
	SYSCFG->EXTICR[3] |= SYSCFG_EXTICR4_EXTI15_PA;
	SYSCFG->EXTICR[0] |= SYSCFG_EXTICR1_EXTI3_PB;
	SYSCFG->EXTICR[2] |= SYSCFG_EXTICR3_EXTI9_PA;

	EXTI->IMR |= EXTI_IMR_MR3 | EXTI_IMR_MR9 | EXTI_IMR_MR15;
	EXTI->RTSR |= EXTI_RTSR_TR3 | EXTI_RTSR_TR9 | EXTI_RTSR_TR15;
	EXTI->FTSR |= EXTI_FTSR_TR3 | EXTI_FTSR_TR9 | EXTI_FTSR_TR15;

	NVIC_SetPriority(EXTI3_IRQn, 8);
	NVIC_SetPriority(EXTI9_5_IRQn, 8);
	NVIC_SetPriority(EXTI15_10_IRQn, 8);

	NVIC_EnableIRQ(EXTI3_IRQn);
	NVIC_EnableIRQ(EXTI9_5_IRQn);
	NVIC_EnableIRQ(EXTI15_10_IRQn);
#elif BOARD == VROOM2
	SYSCFG->EXTICR[2] |= SYSCFG_EXTICR2_EXTI6_PB;
	SYSCFG->EXTICR[2] |= SYSCFG_EXTICR2_EXTI7_PB;
	SYSCFG->EXTICR[3] |= SYSCFG_EXTICR4_EXTI15_PA;

	EXTI->IMR |= EXTI_IMR_MR6 | EXTI_IMR_MR7 | EXTI_IMR_MR15;
	EXTI->RTSR |= EXTI_RTSR_TR6 | EXTI_RTSR_TR7 | EXTI_RTSR_TR15;
	EXTI->FTSR |= EXTI_FTSR_TR6 | EXTI_FTSR_TR7 | EXTI_FTSR_TR15;

	NVIC_SetPriority(EXTI9_5_IRQn, 8);
	NVIC_SetPriority(EXTI15_10_IRQn, 8);

	NVIC_EnableIRQ(EXTI9_5_IRQn);
	NVIC_EnableIRQ(EXTI15_10_IRQn);
#endif
}

void encoder_enable(void) {
	enable = 1;

	update_encoders();
}

void encoder_disable(void) {
	enable = 0;

	update_encoders();
}

void encoder_direction(enum encoder_dir dir) {
	direction = dir;

	update_encoders();
}

bool encoder_valid(void) {
	return valid;
}

uint32_t encoder_count(void) {
	return count;
}

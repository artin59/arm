#include "led.h"

#include <stm32f3xx.h>

#include "board.h"
#ifndef NO_RTOS
#include <FreeRTOS.h>
#include <task.h>

#define LED_TASK_PRIORITY 1
#define LED_TASK_STACK_SIZE configMINIMAL_STACK_SIZE + 16

static TaskHandle_t led_task;
static StaticTask_t led_task_tcb;
static StackType_t led_task_stack[LED_TASK_STACK_SIZE];
#endif

static volatile uint8_t led_state;

static const int blink_ticks[] = { 0, 1, 5, 10 };

static void led_set_raw(uint8_t color) {
#if BOARD == SPARKMAX
	GPIOC->ODR = ~(color & 7) << 13;
#elif BOARD == VROOM2
	GPIOA->BSRR = (color & LED_BLUE) ? GPIO_BSRR_BS_5 : GPIO_BSRR_BR_5;
	GPIOB->BSRR =
		((color & LED_RED) ? GPIO_BSRR_BS_10 : GPIO_BSRR_BR_10) |
		((color & LED_GREEN) ? GPIO_BSRR_BS_11 : GPIO_BSRR_BR_11);
#endif
}

static void led_loop(void) {
	static uint8_t counter = 0;

	uint8_t state = led_state;
	uint8_t color1 = (state) & 7;
	uint8_t color2 = (state >> 3) & 7;
	uint8_t speed = (state >> 6) & 3;

	if (speed == 0) {
		led_set_raw(color1);
		return;
	}

	if (counter < blink_ticks[speed]) {
		led_set_raw(color1);
	} else {
		led_set_raw(color2);
	}

	counter ++;
	if (counter >= 2 * blink_ticks[speed]) {
		counter = 0;
	}
}

#ifndef NO_RTOS
static void led_run(void *params) {
	(void) params;

	TickType_t prev_wake = xTaskGetTickCount();
	while (1) {
		led_loop();

		vTaskDelayUntil(&prev_wake, pdMS_TO_TICKS(100));
	}
}
#else
void TIM1_TRG_COM_TIM17_IRQHandler(void) {
	if (TIM17->SR & TIM_SR_UIF) {
		TIM17->SR = ~TIM_SR_UIF;

		led_loop();
	}
}
#endif

void led_set(uint8_t state) {
	led_state = state;
}

void led_init(void) {
	led_set_raw(LED_OFF);

#if BOARD == SPARKMAX
	GPIOC->OTYPER |=
		GPIO_OTYPER_OT_13 |
		GPIO_OTYPER_OT_14 |
		GPIO_OTYPER_OT_15;

	GPIOC->MODER |=
		GPIO_MODER_MODER13_0 |
		GPIO_MODER_MODER14_0 |
		GPIO_MODER_MODER15_0;
#elif BOARD == VROOM2
	GPIOA->MODER |= GPIO_MODER_MODER5_0;
	GPIOB->MODER |=	GPIO_MODER_MODER10_0 | GPIO_MODER_MODER11_0;
#endif

#ifndef NO_RTOS
	led_task = xTaskCreateStatic(
			led_run,
			"led",
			LED_TASK_STACK_SIZE,
			NULL,
			LED_TASK_PRIORITY,
			led_task_stack,
			&led_task_tcb);
#else
	RCC->APB2ENR |= RCC_APB2ENR_TIM17EN;
	RCC->APB2RSTR |= RCC_APB2RSTR_TIM17RST;
	RCC->APB2RSTR &= ~RCC_APB2RSTR_TIM17RST;

	TIM17->PSC = 719;
	TIM17->ARR = 9999;
	TIM17->DIER |= TIM_DIER_UIE;
	TIM17->CR1 |= TIM_CR1_CEN;

	NVIC_SetPriority(TIM1_TRG_COM_TIM17_IRQn, 14);
	NVIC_EnableIRQ(TIM1_TRG_COM_TIM17_IRQn);
#endif
}

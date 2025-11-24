#include "button.h"

#include <stm32f3xx.h>
#include <FreeRTOS.h>
#include <task.h>

#include "board.h"
#include "control.h"

#define BUTTON_TASK_PRIORITY 3
#define BUTTON_TASK_STACK_SIZE configMINIMAL_STACK_SIZE + 16

static TaskHandle_t button_task;
static StaticTask_t button_task_tcb;
static StackType_t button_task_stack[BUTTON_TASK_STACK_SIZE];

static void button_run(void *params) {
	(void) params;

	uint32_t prev_button = 0;

	TickType_t prev_wake = xTaskGetTickCount();
	while (1) {
#if BOARD == SPARKMAX
		uint32_t button = GPIOB->IDR & GPIO_IDR_1;
#elif BOARD == VROOM2
		uint32_t button = GPIOC->IDR & GPIO_IDR_13;
#endif

		if (button != prev_button) {
			prev_button = button;

			struct control_msg msg;

			if (button) {
				msg.type = CONTROL_MSG_RAW_SETPOINT;
				msg.raw_setpoint = 3000;
			} else {
				msg.type = CONTROL_MSG_STOP;
				msg.raw_setpoint = 0;
			}

			control_handle_msg(&msg);
		}

		vTaskDelayUntil(&prev_wake, 10);
	}
}

void button_init(void) {
	button_task = xTaskCreateStatic(
			button_run,
			"button",
			BUTTON_TASK_STACK_SIZE,
			NULL,
			BUTTON_TASK_PRIORITY,
			button_task_stack,
			&button_task_tcb);
}

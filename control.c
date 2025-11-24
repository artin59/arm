#include "control.h"

#include <math.h>
#include <stm32f3xx.h>
#include <FreeRTOS.h>
#include <task.h>
#include <queue.h>

#include "board.h"
#include "config.h"
#include "led.h"
#include "analog.h"
#include "output.h"
#include "encoder.h"
#include "message.h"
#include "ntc.h"
#include "adc.h"
#include "pid.h"

#if BOARD == SPARKMAX
#include "drv8320.h"
#endif

#if BOARD_ENC2 == BOARD_ENC2_TLE5012B
#include "tle5012b.h"
#endif

#if BOARD_ENC2 == BOARD_ENC2_PWM
#include "pwm_enc.h"
#endif

#define CONTROL_TASK_PRIORITY 3
#define CONTROL_TASK_STACK_SIZE configMINIMAL_STACK_SIZE + 64

#define CONTROL_QUEUE_LEN 32
#define CONTROL_QUEUE_SIZE (sizeof(struct control_msg) * CONTROL_QUEUE_LEN)

#define CONTROL_MSG_TIMEOUT pdMS_TO_TICKS(500)

#define LED_NO_INPUT_VOLTAGE (LED_BLINK_SLOW | LED_RED2 | LED_BLUE)
#define LED_GATE_DRIVER_FAULT (LED_BLINK_SLOW | LED_RED2 | LED_CYAN)
#define LED_NO_ENC2 (LED_BLINK_SLOW | LED_RED2 | LED_CYAN)
#define LED_ENCODER_FAULT (LED_BLINK_SLOW | LED_RED2 | LED_MAGENTA)
#define LED_PID_DISABLED (LED_BLINK_SLOW | LED_RED2 | LED_YELLOW)
#define LED_NO_SIGNAL (LED_BLINK_NORMAL | LED_CYAN)
#define LED_MOTOR_STOPPED (LED_SOLID | LED_CYAN)
#define LED_PID_FAULT (LED_BLINK_NORMAL | LED_RED2 | LED_CYAN)
#define LED_MOTOR_RUN (LED_BLINK_NORMAL | LED_GREEN)

static TaskHandle_t control_task;
static StaticTask_t control_task_tcb;
static StackType_t control_task_stack[CONTROL_TASK_STACK_SIZE];

static uint8_t control_queue_storage[CONTROL_QUEUE_SIZE];
static StaticQueue_t control_queue_buffer;
static QueueHandle_t control_queue;

enum mode_t {
	MODE_NO_INPUT_VOLTAGE,
	MODE_NO_SIGNAL,
	MODE_STOP,
	MODE_RAW,
	MODE_VELOCITY,
	MODE_POSITION,
};

static struct {
	enum mode_t mode;

	struct {
		int16_t raw;
		float vel;
		float pos;
	} setpoint;

	float input_voltage;
	float output_current;
	float motor_temp;
	bool no_input_voltage_lockout;
	float pid_last_enc;
	struct pid pid_vel;
	struct pid pid_pos;

#if BOARD == SPARKMAX
	bool drv8320_configured;
#endif

#if BOARD_ENC2 != BOARD_ENC2_NONE
	bool enc2_configured;
#endif

#if BOARD_ENC2 == BOARD_ENC2_TLE5012B
	struct tle5012b_data enc2;
#endif

#if BOARD_ENC2 == BOARD_ENC2_PWM
	struct pwm_enc_data enc2;
#endif

	TickType_t last_msg;
} state;

void TIM6_DAC_IRQHandler(void) {
	if (TIM6->SR & TIM_SR_UIF) {
		TIM6->SR = ~TIM_SR_UIF;

		BaseType_t task_woken = pdFALSE;
		vTaskNotifyGiveFromISR(control_task, &task_woken);
		portYIELD_FROM_ISR(task_woken);
	}
}

static void fault_stop(void) {
	output_set_duty_cycle(0);
	encoder_disable();
}

static void set_raw_output(uint16_t output) {
	if (state.output_current > config.current_cutoff) {
		output_set_duty_cycle(0);
	} else {
		output_set_duty_cycle(output);
	}
}

float clamp(float d, float min, float max) {
	float t = d < min ? min : d;
	return t > max ? max : t;
}

static void control_loop(void) {
	if (state.input_voltage < config.undervoltage_threshold_low) {
		state.no_input_voltage_lockout = true;
	}

	if (state.input_voltage > config.undervoltage_threshold_high) {
		state.no_input_voltage_lockout = false;
	}

	if (state.no_input_voltage_lockout) {
#if BOARD == SPARKMAX
		state.drv8320_configured = false;
#endif

		led_set(LED_NO_INPUT_VOLTAGE);
		fault_stop();
		return;
	}

#if BOARD == SPARKMAX
	if (!state.drv8320_configured) {
		bool config = false;
		for (int i = 0; i < 10; i ++) {
			config = drv8320_config();

			if (config) break;
		}

		if (!config) {
			led_set(LED_GATE_DRIVER_FAULT);
			fault_stop();
			return;
		} else {
			state.drv8320_configured = true;
		}
	}
#endif

	if (!encoder_valid()) {
		fault_stop();
		led_set(LED_ENCODER_FAULT);
		return;
	}

	if (config.enc2_mode == 2 || config.pid_enc == 3 || config.pid_enc == 4) {
#if BOARD_ENC2 != BOARD_ENC2_NONE
		if (!state.enc2_configured || isnan(state.enc2.position)) {
#else
		if (true) {
#endif
			fault_stop();
			led_set(LED_NO_ENC2);
			return;
		}
	}

	TickType_t last_msg_diff = xTaskGetTickCount() - state.last_msg;
	if (last_msg_diff > CONTROL_MSG_TIMEOUT) {
		state.mode = MODE_NO_SIGNAL;
	}

	if (state.mode == MODE_NO_SIGNAL) {
		fault_stop();
		led_set(LED_NO_SIGNAL);
		return;
	}

	if (state.mode == MODE_STOP) {
		encoder_disable();
		output_set_duty_cycle(0);
		led_set(LED_MOTOR_STOPPED);
	}

	enum mode_t eff_mode = state.mode;

	float pid_enc_val = NAN;
	bool invert = false;
	switch (config.enc2_mode) {
		case 1:
			pid_enc_val = (int16_t) encoder_count();
			break;
		case 2:
			pid_enc_val = (int16_t) encoder_count();
			invert = true;
			break;
		case 3:
#if BOARD_ENC2 != BOARD_ENC2_NONE
			pid_enc_val = state.enc2.position;
			break;
#else
			led_set(LED_PID_DISABLED);
			fault_stop();
			return;
#endif
		case 4:
#if BOARD_ENC2 != BOARD_ENC2_NONE
			pid_enc_val = state.enc2.position;
			invert = true;
			break;
#else
			led_set(LED_PID_DISABLED);
			fault_stop();
			return;
#endif
	}

	if (eff_mode == MODE_POSITION) {
		if (config.pid_enc == 0 || !config.pid_pos) {
			led_set(LED_PID_DISABLED);
			fault_stop();
			return;
		}

		float pos = pid_enc_val;
		if (isnan(pos)) {
			led_set(LED_PID_FAULT);
			fault_stop();
			return;
		}

		state.pid_pos.value = pos;
		state.pid_pos.setpoint = state.setpoint.pos;
		float res = pid_run(&state.pid_pos, config.pid_pos);

		state.setpoint.raw = clamp(res, -32768, 32767);
		eff_mode = MODE_RAW;
	}

	if (eff_mode == MODE_VELOCITY) {
		if (config.pid_enc == 0 || !config.pid_vel) {
			led_set(LED_PID_DISABLED);
			fault_stop();
			return;
		}

		float vel = pid_enc_val - state.pid_last_enc;
		if (isnan(pid_enc_val)) {
			led_set(LED_PID_FAULT);
			fault_stop();
			return;
		} else if (isnan(vel)) {
			vel = 0;
		}

		state.pid_vel.value = vel;
		state.pid_vel.setpoint = state.setpoint.vel;
		float res = pid_run(&state.pid_vel, config.pid_vel);

		state.setpoint.raw = clamp(res, -32768, 32767);
		eff_mode = MODE_RAW;

		state.pid_last_enc = pid_enc_val;
	}

	if (eff_mode == MODE_RAW) {
		encoder_enable();

		if (invert) {
			if (state.setpoint.raw == -32768) {
				state.setpoint.raw = 32767;
			} else {
				state.setpoint.raw *= -1;
			}
		}

		if (state.setpoint.raw < 0) {
			if (state.setpoint.raw != -32768) {
				uint16_t val = -state.setpoint.raw;
				set_raw_output(val * 2);
			} else {
				set_raw_output(65535);
			}

			encoder_direction(ENCODER_BACKWARD);
		} else {
			uint16_t val = state.setpoint.raw;
			set_raw_output(val * 2);
			encoder_direction(ENCODER_FORWARD);
		}

		if (state.setpoint.raw != 0) {
			led_set(LED_MOTOR_RUN);
		} else {
			led_set(LED_MOTOR_STOPPED);
		}
	}
}

static void send_status(void) {
	struct telem_data data;

	data.voltage = state.input_voltage;
	data.current = state.output_current;
	data.temp = state.motor_temp;

	message_send_telemetry(&data);

	message_heartbeat(MESSAGE_MODE_NORMAL);
}

static void send_encoder(uint32_t encoder) {
	message_send_encoder(encoder);
}

#if BOARD_ENC2 != BOARD_ENC2_NONE
static void send_encoder2(float position) {
	message_send_encoder2(position);
}
#endif

static void handle_queue_msg(struct control_msg *msg) {
	switch (msg->type) {
		case CONTROL_MSG_STOP:
			state.mode = MODE_STOP;
			state.last_msg = xTaskGetTickCount();
			break;
		case CONTROL_MSG_RAW_SETPOINT:
			state.mode = MODE_RAW;
			state.setpoint.raw = msg->raw_setpoint;
			state.last_msg = xTaskGetTickCount();
			break;
		case CONTROL_MSG_VELOCITY_SETPOINT:
			state.mode = MODE_VELOCITY;
			state.setpoint.vel = msg->float_setpoint;
			state.last_msg = xTaskGetTickCount();
			break;
		case CONTROL_MSG_POSITION_SETPOINT:
			state.mode = MODE_POSITION;
			state.setpoint.pos = msg->float_setpoint;
			state.last_msg = xTaskGetTickCount();
			break;
		case CONTROL_MSG_ADC_INPUT_VOLTAGE:
			state.input_voltage = msg->adc_input_voltage;
			state.input_voltage *= ADC_MULT;
			state.input_voltage *= config.adc_input_voltage_scale;
			break;
		case CONTROL_MSG_ADC_OUTPUT_CURRENT:
			state.output_current = msg->adc_output_current;
			state.output_current *= ADC_MULT;
			state.output_current *= config.adc_output_current_scale;
			break;
		case CONTROL_MSG_ADC_MOTOR_TEMP: {
			float ntc_v = msg->adc_motor_temp;
			ntc_v = ntc_v * ADC_MULT / ADC_VREF;
			state.motor_temp = ntc_calc(ntc_v);
			break;
		}
	}
}

#if BOARD_ENC2 != BOARD_ENC2_NONE
static bool feq(float x, float y, float ep) {
	if (isnan(x) && isnan(y)) return true;
	if (isnan(x) || isnan(y)) return false;
	return fabs(x - y) <= ep;
}
#endif

static void send_data(void) {
	static TickType_t last_status = 0;
	static TickType_t last_encoder = 0;
	static uint32_t last_encoder_val = 0;

#if BOARD_ENC2 != BOARD_ENC2_NONE
	static TickType_t last_enc2 = 0;
	static float last_enc2_pos = 0;
#endif

	if (xTaskGetTickCount() - last_status > pdMS_TO_TICKS(1000)) {
		last_status = xTaskGetTickCount();
		send_status();
	}

	uint32_t enc = encoder_count();
	TickType_t tick_count = xTaskGetTickCount();
	TickType_t enc_time = tick_count - last_encoder;

	bool should_send = enc_time > pdMS_TO_TICKS(20) && enc != last_encoder_val;
	should_send = should_send || (enc_time > pdMS_TO_TICKS(1000));

	if (should_send) {
		last_encoder = tick_count;
		last_encoder_val = enc;
		send_encoder(enc);
	}

#if BOARD_ENC2 != BOARD_ENC2_NONE
	if (state.enc2_configured) {
		float enc2_pos = state.enc2.position;
		enc_time = tick_count - last_enc2;

		should_send = enc_time > pdMS_TO_TICKS(20) &&
			(!feq(enc2_pos, last_enc2_pos, 0.0005));
		should_send = should_send || (enc_time > pdMS_TO_TICKS(1000));

		if (should_send) {
			last_enc2 = tick_count;
			last_enc2_pos = enc2_pos;
			send_encoder2(enc2_pos);
		}
	}
#endif
}

static void control_run(void *params) {
	(void) params;

#if BOARD_ENC2 != BOARD_ENC2_NONE
	state.enc2_configured = false;
	state.enc2.position = NAN;
#endif

#if BOARD_ENC2 == BOARD_ENC2_TLE5012B
	state.enc2_configured = tle5012b_config();
#endif

#if BOARD_ENC2 == BOARD_ENC2_PWM
	state.enc2_configured = true;
#endif

	if (config.pid_vel) {
		pid_init(&state.pid_vel, config.pid_vel);
	}

	if (config.pid_pos) {
		pid_init(&state.pid_pos, config.pid_pos);
	}

	NVIC_EnableIRQ(TIM6_DAC_IRQn);

	while (1) {
		ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

		analog_trigger();

		struct control_msg msg;
		while (xQueueReceive(control_queue, &msg, 0) == pdTRUE) {
			handle_queue_msg(&msg);
		}

		control_loop();

		if (state.enc2_configured) {
#if BOARD_ENC2 == BOARD_ENC2_TLE5012B
			tle5012b_poll(&state.enc2);
#elif BOARD_ENC2 == BOARD_ENC2_PWM
			pwm_enc_poll(&state.enc2);
#endif
		}

#if BOARD_ENC2 == BOARD_ENC2_TLE5012B
		if (!state.enc2_configured || isnan(state.enc2.position)) {
			state.enc2_configured = tle5012b_config();
		}
#endif

		send_data();
	}
}

void control_halt(void) {
	vTaskSuspend(control_task);
	fault_stop();
}

void control_init(void) {
	RCC->APB1ENR |= RCC_APB1ENR_TIM6EN;
	RCC->APB1RSTR |= RCC_APB1RSTR_TIM6RST;
	RCC->APB1RSTR &= ~RCC_APB1RSTR_TIM6RST;

	TIM6->PSC = 71;
	TIM6->ARR = 999;
	TIM6->DIER |= TIM_DIER_UIE;
	TIM6->CR1 |= TIM_CR1_CEN;

	NVIC_SetPriority(TIM6_DAC_IRQn, 8);

	control_task = xTaskCreateStatic(
			control_run,
			"control",
			CONTROL_TASK_STACK_SIZE,
			NULL,
			CONTROL_TASK_PRIORITY,
			control_task_stack,
			&control_task_tcb);

	control_queue = xQueueCreateStatic(
			CONTROL_QUEUE_LEN,
			sizeof(struct control_msg),
			control_queue_storage,
			&control_queue_buffer);
}

void control_handle_msg(const struct control_msg *msg) {
	xQueueSend(control_queue, msg, portMAX_DELAY);
}

void control_handle_msg_isr(
		const struct control_msg *msg,
		BaseType_t *task_woken) {
	xQueueSendFromISR(control_queue, msg, task_woken);
}

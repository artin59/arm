#include "board.h"
#include "sys.h"
#include "led.h"
#include "button.h"
#include "adc.h"
#include "analog.h"
#include "spi.h"
#include "encoder.h"
#include "can.h"
#include "message.h"
#include "output.h"
#include "control.h"

#if BOARD == SPARKMAX
#include "drv8320.h"
#include "pwm_enc.h"
#endif

#if BOARD == VROOM2
#include "tle5012b.h"
#endif

int main(void) {
	sys_init();
	led_init();
	button_init();
	adc_init();
	analog_init();

#if BOARD == SPARKMAX
	spi_init();
	drv8320_init();
	pwm_enc_init();
#endif

#if BOARD == VROOM2
	spi_init();
	tle5012b_init();
#endif

	encoder_init();
	can_init();
	message_init();
	output_init();
	control_init();

	sys_start();

	while (1);
}

#ifndef ANALOG_H

#include <stdint.h>

void analog_init(void);

void analog_handle_data(
		int channel,
		const volatile uint16_t *arr,
		int N,
		int stride);

void analog_trigger(void);

#endif

#ifndef CAN_H
#define CAN_H

#include <stdbool.h>
#include <stdint.h>

struct can_msg {
	uint32_t identifier;
	uint8_t buf[8];
	uint8_t len;
};

void can_init(void);

void can_transmit(const struct can_msg *msg);

#ifdef NO_RTOS
bool can_receive(struct can_msg *msg);
#endif

#endif

#ifndef MESSAGE_H
#define MESSAGE_H

#include <stdint.h>

#define MESSAGE_MODE_BOOTING 0
#define MESSAGE_MODE_NORMAL 1
#define MESSAGE_MODE_BOOTLOADER 2

struct can_msg;
struct telem_data;

void message_init(void);

void message_handle(const struct can_msg *msg);

void message_send_telemetry(const struct telem_data *telem);

void message_send_encoder(uint32_t encoder);

void message_send_encoder2(float position);

void message_heartbeat(uint8_t mode);

#endif

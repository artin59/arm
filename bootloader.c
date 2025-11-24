#include <string.h>

#include "config.h"
#include "sys.h"
#include "led.h"
#include "crc.h"
#include "can.h"
#include "can_util.h"
#include "message.h"
#include "message_util.h"
#include "flash.h"

#define HEARTBEAT_INTERVAL 1000000
#define UNLOCK_KEY 0xC3B6A8E2

static struct config_t lconfig;

static int filter_msg(struct can_msg *msg, int class) {
	uint64_t ident = msg->identifier;
	if (CAN_IDENT_READ(TYPE, ident) != lconfig.can_id_type) return -1;
	if (CAN_IDENT_READ(MANU, ident) != lconfig.can_id_manu) return -1;
	if (CAN_IDENT_READ(DEVID, ident) != lconfig.can_id_dev) return -1;
	if (CAN_IDENT_READ(CLASS, ident) != (unsigned) class) return -1;
	return CAN_IDENT_READ(INDEX, ident);
}

static void send_msg(int class, int index, int len, const uint8_t *data) {
	struct can_msg msg;

	msg.identifier = 0;
	CAN_IDENT_SET(msg.identifier, TYPE, lconfig.can_id_type);
	CAN_IDENT_SET(msg.identifier, MANU, lconfig.can_id_manu);
	CAN_IDENT_SET(msg.identifier, DEVID, lconfig.can_id_dev);
	CAN_IDENT_SET(msg.identifier, CLASS, class);
	CAN_IDENT_SET(msg.identifier, INDEX, index);

	msg.len = len;
	memcpy(msg.buf, data, len);
	can_transmit(&msg);
}

static void idle(void) {
	static uint32_t start = 0;
	if (sys_get_time() - start > HEARTBEAT_INTERVAL) {
		message_heartbeat(MESSAGE_MODE_BOOTLOADER);
		int cnt = (sys_get_time() - start) / HEARTBEAT_INTERVAL;
		start += cnt * HEARTBEAT_INTERVAL;
	}
}

void bootloader(void) {
	crc_init();
	flash_init();

	led_set(LED_BLINK_FAST | LED_RED2 | LED_GREEN);

	uint16_t fbuf[128 / sizeof(uint16_t)];
	uint8_t *fbuf8 = (uint8_t *) fbuf;

	struct {
		void *addr;
		int operation; // 0 - none, 1 - program, 2 - erase
		int status; // 0 - in progress, 1 - complete, 2 - failed
	} progress;

	progress.addr = 0;
	progress.operation = 0;
	progress.status = 1;

	while (true) {
		struct can_msg msg;
		while (!can_receive(&msg)) {
			idle();
		}

		int index = filter_msg(&msg, CAN_CLASS_FLASH_DATA);
		if (index != -1) {
			memcpy(fbuf8 + (index << 3), msg.buf, 8);
			continue;
		}

		index = filter_msg(&msg, CAN_CLASS_SYSTEM);
		if (index == -1) continue;

		uint8_t data[8];

		if (index == CAN_INDEX_SYSTEM_RESET) {
			sys_reset();
		} else if (index == CAN_INDEX_SYSTEM_FLASH_CONFIG) {
			if (msg.len == 4) {
				if (read_u32(msg.buf) == UNLOCK_KEY) {
					flash_unlock();
				}
			}

			write_u16(data, FLASH_PAGE_SIZE);
			data[2] = flash_check_lock() ? 0 : 1;

			send_msg(
					CAN_CLASS_SYSTEM,
					CAN_INDEX_SYSTEM_FLASH_CONFIG,
					3,
					data);
		} else if (index == CAN_INDEX_SYSTEM_FLASH_PROGRAM) {
			if (flash_check_lock()) continue;
			if (msg.len != 8) continue;

			void *addr = (void *) read_u32(msg.buf);
			uint32_t msg_crc = read_u32(msg.buf + 4);
			uint32_t crc = crc_calc(fbuf8, sizeof(fbuf));

			if (crc != msg_crc) {
				progress.addr = addr;
				progress.operation = 1;
				progress.status = 2;
				continue;
			}

			size_t len = sizeof(fbuf) / sizeof(*fbuf);
			bool success = flash_program(addr, fbuf, len);

			progress.addr = addr;
			progress.operation = 1;
			progress.status = success ? 1 : 2;

			index = CAN_INDEX_SYSTEM_FLASH_PROGRESS;
		} else if (index == CAN_INDEX_SYSTEM_FLASH_ERASE) {
			if (flash_check_lock()) continue;
			void *addr = (void *) read_u32(msg.buf);

			bool success = flash_erase(addr);

			progress.addr = addr;
			progress.operation = 2;
			progress.status = success ? 1 : 2;

			index = CAN_INDEX_SYSTEM_FLASH_PROGRESS;
		}

		if (index == CAN_INDEX_SYSTEM_FLASH_PROGRESS) {
			write_u32(data, (uint32_t) progress.addr);
			data[4] = progress.operation;
			data[5] = progress.status;

			if (progress.status == 0) progress.status = 1;

			send_msg(
					CAN_CLASS_SYSTEM,
					CAN_INDEX_SYSTEM_FLASH_PROGRESS,
					6,
					data);
		}
	}
}

#define INIT_HEARTBEAT_INTERVAL 500000
#define BOOTLOADER_WAIT_DURATION 5000000

#define WAIT_CYCLES (BOOTLOADER_WAIT_DURATION / INIT_HEARTBEAT_INTERVAL)

int main(void) {
	lconfig = *((volatile struct config_t *) &config);

	sys_init();
	led_init();
	can_init();

	led_set(LED_BLINK_NORMAL | LED_YELLOW2 | LED_GREEN);

	sys_delay(1000000);
	uint32_t start = sys_get_time();
	for (uint32_t i = 0; i < WAIT_CYCLES; i ++) {
		message_heartbeat(MESSAGE_MODE_BOOTING);

		uint32_t next = (i + 1) * INIT_HEARTBEAT_INTERVAL;
		while (sys_get_time() - start < next) {
			struct can_msg msg;
			if (!can_receive(&msg)) continue;
			int index = filter_msg(&msg, CAN_CLASS_SYSTEM);
			if (index == CAN_INDEX_SYSTEM_BOOTLOADER) {
				bootloader();
			}
		}
	}

	sys_exec((void *) 0x8001000);
}

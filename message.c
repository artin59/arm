#include "message.h"

#ifndef NO_RTOS
#include "control.h"
#endif

#include "config.h"
#include "can.h"
#include "can_util.h"
#include "message_util.h"
#include "sys.h"
#include "board.h"

#ifndef NO_RTOS
void message_handle(const struct can_msg *msg) {
	if (CAN_IDENT_READ(TYPE, msg->identifier) != config.can_id_type) return;
	if (CAN_IDENT_READ(MANU, msg->identifier) != config.can_id_manu) return;
	if (CAN_IDENT_READ(DEVID, msg->identifier) != config.can_id_dev) return;

	int class = CAN_IDENT_READ(CLASS, msg->identifier);
	int index = CAN_IDENT_READ(INDEX, msg->identifier);

	if (class == CAN_CLASS_CONTROL) {
		if (index == CAN_INDEX_CONTROL_STOP) {
			if (msg->len != 0) return;

			struct control_msg cmsg;
			cmsg.type = CONTROL_MSG_STOP;
			control_handle_msg(&cmsg);
		} else if (index == CAN_INDEX_CONTROL_RAW) {
			if (msg->len != 2) return;
			int val = read_i16(msg->buf);

			struct control_msg cmsg;
			cmsg.type = CONTROL_MSG_RAW_SETPOINT;
			cmsg.raw_setpoint = val;
			control_handle_msg(&cmsg);
		} else if (index == CAN_INDEX_CONTROL_VELOCITY || index == CAN_INDEX_CONTROL_POSITION) {
			if (msg->len != 4) return;
			float val = read_float(msg->buf);

			struct control_msg cmsg;
			switch (index) {
				case CAN_INDEX_CONTROL_VELOCITY:
					cmsg.type = CONTROL_MSG_VELOCITY_SETPOINT;
					break;
				case CAN_INDEX_CONTROL_POSITION:
					cmsg.type = CONTROL_MSG_POSITION_SETPOINT;
					break;
			}
			cmsg.float_setpoint = val;
			control_handle_msg(&cmsg);
		}
	} else if (class == CAN_CLASS_SYSTEM) {
		if (index == CAN_INDEX_SYSTEM_RESET) {
			control_halt();
			sys_reset();
		}
	}

	can_transmit(msg);
}

void message_send_telemetry(const struct telem_data *telem) {
	int base_ident = 0;
	CAN_IDENT_SET(base_ident, TYPE, config.can_id_type);
	CAN_IDENT_SET(base_ident, MANU, config.can_id_manu);
	CAN_IDENT_SET(base_ident, DEVID, config.can_id_dev);
	struct can_msg msg;

	msg.identifier = base_ident;
	CAN_IDENT_SET(msg.identifier, CLASS, CAN_CLASS_TELEM);
	CAN_IDENT_SET(msg.identifier, INDEX, CAN_INDEX_TELEM_VOLT_CURR);
	msg.len = 8;
	write_float(msg.buf, telem->voltage);
	write_float(msg.buf + 4, telem->current);
	can_transmit(&msg);

	msg.identifier = base_ident;
	CAN_IDENT_SET(msg.identifier, CLASS, CAN_CLASS_TELEM);
	CAN_IDENT_SET(msg.identifier, INDEX, CAN_INDEX_TELEM_TEMP);
	msg.len = 4;
	write_float(msg.buf, telem->temp);
	can_transmit(&msg);
}

void message_send_encoder(uint32_t encoder) {
	struct can_msg msg;
	msg.identifier = 0;
	CAN_IDENT_SET(msg.identifier, TYPE, config.can_id_type);
	CAN_IDENT_SET(msg.identifier, MANU, config.can_id_manu);
	CAN_IDENT_SET(msg.identifier, DEVID, config.can_id_dev);
	CAN_IDENT_SET(msg.identifier, CLASS, CAN_CLASS_TELEM);
	CAN_IDENT_SET(msg.identifier, INDEX, CAN_INDEX_TELEM_ENCODER);
	msg.len = 4;
	write_u32(msg.buf, encoder);
	can_transmit(&msg);
}

#if BOARD_ENC2 != BOARD_ENC2_NONE
void message_send_encoder2(float position) {
	struct can_msg msg;
	msg.identifier = 0;
	CAN_IDENT_SET(msg.identifier, TYPE, config.can_id_type);
	CAN_IDENT_SET(msg.identifier, MANU, config.can_id_manu);
	CAN_IDENT_SET(msg.identifier, DEVID, config.can_id_dev);
	CAN_IDENT_SET(msg.identifier, CLASS, CAN_CLASS_TELEM);
	CAN_IDENT_SET(msg.identifier, INDEX, CAN_INDEX_TELEM_ENCODER2);
	msg.len = 4;
	write_float(msg.buf, position);
	can_transmit(&msg);
}
#endif

#endif

void message_heartbeat(uint8_t mode) {
	struct can_msg msg;

	msg.identifier = 0;
	CAN_IDENT_SET(msg.identifier, TYPE, config.can_id_type);
	CAN_IDENT_SET(msg.identifier, MANU, config.can_id_manu);
	CAN_IDENT_SET(msg.identifier, DEVID, config.can_id_dev);
	CAN_IDENT_SET(msg.identifier, CLASS, CAN_CLASS_SYSTEM);
	CAN_IDENT_SET(msg.identifier, INDEX, CAN_INDEX_SYSTEM_HEARTBEAT);

	msg.len = 4;
	msg.buf[0] = mode;
	msg.buf[1] = DEVICE_BOARDID;
	msg.buf[2] = DEVICE_BOARDREV;
	msg.buf[3] = DEVICE_VERSION;
	can_transmit(&msg);
}

void message_init(void) {

}

#include "can.h"

#include <string.h>
#include <stm32f3xx.h>

#ifndef NO_RTOS
#include <FreeRTOS.h>
#include <task.h>
#include <queue.h>

#include "message.h"

#define CAN_TASK_PRIORITY 2
#define CAN_TASK_STACK_SIZE configMINIMAL_STACK_SIZE + 32

#define TX_QUEUE_LEN 8
#define RX_QUEUE_LEN 8
#endif

#define CAN_EXTENDED_BIT 4
#define CAN_REMOTE_BIT 2
#define CAN_EXTENDED_POS 3
#define CAN_STANDARD_POS 21

#define CAN_IS_EXTENDED(identifier) \
	(identifier & CAN_EXTENDED_BIT ? true : false)

#define CAN_GET_EXTENDED(identifier) \
	(identifier >> CAN_EXTENDED_POS)

#define CAN_GET_STANDARD(identifier) \
	(identifier >> CAN_STANDARD_POS)

#define CAN_GET_BOTH(identifier) \
	(CAN_IS_EXTENDED(identifier) ? \
	 CAN_GET_EXTENDED(identifier) : \
	 CAN_GET_STANDARD(identifier))

#define CAN_EXTENDED(identifier) \
	((((uint32_t) identifier) << CAN_EXTENDED_POS) | CAN_EXTENDED_BIT)

#define CAN_STANDARD(identifier) \
	(((uint32_t) identifier) << CAN_STANDARD_POS)

#ifndef NO_RTOS
static TaskHandle_t can_rx_task;
static StaticTask_t can_rx_task_tcb;
static StackType_t can_rx_task_stack[CAN_TASK_STACK_SIZE];

static TaskHandle_t can_tx_task;
static StaticTask_t can_tx_task_tcb;
static StackType_t can_tx_task_stack[CAN_TASK_STACK_SIZE];

static uint8_t rx_queue_storage[sizeof(struct can_msg) * RX_QUEUE_LEN];
static StaticQueue_t rx_queue_buffer;
static QueueHandle_t rx_queue;

static uint8_t tx_queue_storage[sizeof(struct can_msg) * TX_QUEUE_LEN];
static StaticQueue_t tx_queue_buffer;
static QueueHandle_t tx_queue;

static volatile TaskHandle_t tx_notify_handle[3];
#endif

#ifndef NO_RTOS
static
#endif
bool can_receive(struct can_msg *msg) {
	CAN_FIFOMailBox_TypeDef *can_mailbox = &CAN->sFIFOMailBox[0];
	if (!(CAN->RF0R & CAN_RF0R_FMP0)) {
		return false;
	}

	msg->identifier = CAN_GET_BOTH(can_mailbox->RIR);
	msg->len = can_mailbox->RDTR & CAN_RDT0R_DLC;

	uint32_t rdhr = can_mailbox->RDHR;
	uint32_t rdlr = can_mailbox->RDLR;

	if (msg->len > 7) msg->buf[7] = (rdhr >> 24) & 0xff;
	if (msg->len > 6) msg->buf[6] = (rdhr >> 16) & 0xff;
	if (msg->len > 5) msg->buf[5] = (rdhr >> 8) & 0xff;
	if (msg->len > 4) msg->buf[4] = rdhr & 0xff;
	if (msg->len > 3) msg->buf[3] = (rdlr >> 24) & 0xff;
	if (msg->len > 2) msg->buf[2] = (rdlr >> 16) & 0xff;
	if (msg->len > 1) msg->buf[1] = (rdlr >> 8) & 0xff;
	if (msg->len > 0) msg->buf[0] = rdlr & 0xff;

	CAN->RF0R |= CAN_RF0R_RFOM0;
	while (CAN->RF0R & CAN_RF0R_RFOM0);

	return true;
}

#ifndef NO_RTOS
void USB_LP_CAN_RX0_IRQHandler(void) {
	BaseType_t task_woken = pdFALSE;
	while (CAN->RF0R & CAN_RF0R_FMP0) {
		struct can_msg msg;
		can_receive(&msg);

		xQueueSendFromISR(rx_queue, &msg, &task_woken);
	}
	portYIELD_FROM_ISR(task_woken);
}

void USB_HP_CAN_TX_IRQHandler(void) {
	uint32_t tsr = CAN->TSR;
	uint32_t clear = 0;
	BaseType_t task_woken = pdFALSE;

	static const uint32_t bits[3] = {
		CAN_TSR_RQCP0, CAN_TSR_RQCP1, CAN_TSR_RQCP2
	};

	for (int i = 0; i < 3; i ++) {
		if (!(tsr & bits[i])) continue;
		clear |= bits[i];

		TaskHandle_t handle = tx_notify_handle[i];
		if (handle) {
			vTaskNotifyGiveFromISR(handle, &task_woken);
			tx_notify_handle[i] = NULL;
		}
	}

	CAN->TSR = clear;
	portYIELD_FROM_ISR(task_woken);
}

static void can_rx_run(void *params) {
	(void) params;

	while (1) {
		struct can_msg msg;
		xQueueReceive(rx_queue, &msg, portMAX_DELAY);
		message_handle(&msg);
	}
}
#endif

static bool can_transmit_raw(
		uint8_t mailbox,
		uint32_t identifier,
		const uint8_t *buf, uint8_t len) {
	if (len > 8) return false;

	uint32_t tdlr = 0;
	uint32_t tdhr = 0;

	if (len > 7) tdhr |= (buf[7] & 0xff) << 24;
	if (len > 6) tdhr |= (buf[6] & 0xff) << 16;
	if (len > 5) tdhr |= (buf[5] & 0xff) << 8;
	if (len > 4) tdhr |= (buf[4] & 0xff);
	if (len > 3) tdlr |= (buf[3] & 0xff) << 24;
	if (len > 2) tdlr |= (buf[2] & 0xff) << 16;
	if (len > 1) tdlr |= (buf[1] & 0xff) << 8;
	if (len > 0) tdlr |= (buf[0] & 0xff);

	CAN_TxMailBox_TypeDef *can_mailbox = &CAN->sTxMailBox[mailbox];
	can_mailbox->TIR = CAN_EXTENDED(identifier);
	can_mailbox->TDLR = tdlr;
	can_mailbox->TDHR = tdhr;
	can_mailbox->TDTR = len;

#ifndef NO_RTOS
	tx_notify_handle[mailbox] = xTaskGetCurrentTaskHandle();
#endif
	can_mailbox->TIR |= CAN_TI0R_TXRQ;
#ifndef NO_RTOS
	ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(500));
	xTaskNotifyStateClear(xTaskGetCurrentTaskHandle());
#else
	static const uint32_t bits[3] = {
		CAN_TSR_RQCP0, CAN_TSR_RQCP1, CAN_TSR_RQCP2
	};

	while (!(CAN->TSR & bits[mailbox])) continue;
	CAN->TSR = bits[mailbox];
#endif

	return true;
}

void can_transmit(const struct can_msg *msg) {
#ifndef NO_RTOS
	xQueueSend(tx_queue, msg, 0);
#else
	can_transmit_raw(0, msg->identifier, msg->buf, msg->len);
#endif
}

#ifndef NO_RTOS
static void can_tx_run(void *params) {
	(void) params;

	while (1) {
		struct can_msg msg;
		xQueueReceive(tx_queue, &msg, portMAX_DELAY);

		can_transmit_raw(0, msg.identifier, msg.buf, msg.len);
	}
}
#endif

void can_init(void) {
	RCC->APB1ENR |= RCC_APB1ENR_CANEN;
	RCC->APB1RSTR |= RCC_APB1RSTR_CANRST;
	RCC->APB1RSTR &= ~RCC_APB1RSTR_CANRST;

	GPIOB->MODER |= GPIO_MODER_MODER8_1 | GPIO_MODER_MODER9_1;
	GPIOB->AFR[1] |= 9 << GPIO_AFRH_AFRH0_Pos;
	GPIOB->AFR[1] |= 9 << GPIO_AFRH_AFRH1_Pos;

	CAN->MCR = (CAN->MCR & (~CAN_MCR_SLEEP)) | CAN_MCR_INRQ;
	while (!(CAN->MSR & CAN_MSR_INAK));

	CAN->BTR =
		(3 << CAN_BTR_TS2_Pos) |
		(6 << CAN_BTR_TS1_Pos) |
		(2 << CAN_BTR_BRP_Pos);

	CAN->MCR |= CAN_MCR_ABOM;
	CAN->FMR |= CAN_FMR_FINIT;
	CAN->FA1R |= CAN_FA1R_FACT0;
	CAN->sFilterRegister[0].FR1 = 0;
	CAN->sFilterRegister[0].FR2 = 0;
	CAN->FMR &= ~CAN_FMR_FINIT;

#ifndef NO_RTOS
	CAN->IER |= CAN_IER_FMPIE0 | CAN_IER_TMEIE;
#endif

	CAN->MCR &= ~CAN_MCR_INRQ;
	while (CAN->MSR & CAN_MSR_INAK);

#ifndef NO_RTOS
	NVIC_SetPriority(USB_LP_CAN_RX0_IRQn, 14);
	NVIC_SetPriority(USB_HP_CAN_TX_IRQn, 14);

	NVIC_EnableIRQ(USB_LP_CAN_RX0_IRQn);
	NVIC_EnableIRQ(USB_HP_CAN_TX_IRQn);

	can_rx_task = xTaskCreateStatic(
			can_rx_run,
			"can_rx",
			CAN_TASK_STACK_SIZE,
			NULL,
			CAN_TASK_PRIORITY,
			can_rx_task_stack,
			&can_rx_task_tcb);

	can_tx_task = xTaskCreateStatic(
			can_tx_run,
			"can_tx",
			CAN_TASK_STACK_SIZE,
			NULL,
			CAN_TASK_PRIORITY,
			can_tx_task_stack,
			&can_tx_task_tcb);

	rx_queue = xQueueCreateStatic(
			RX_QUEUE_LEN,
			sizeof(struct can_msg),
			rx_queue_storage,
			&rx_queue_buffer);

	tx_queue = xQueueCreateStatic(
			TX_QUEUE_LEN,
			sizeof(struct can_msg),
			tx_queue_storage,
			&tx_queue_buffer);
#endif
}

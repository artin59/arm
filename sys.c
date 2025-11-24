#include "sys.h"

#include <stm32f3xx.h>

#include "board.h"
#ifndef NO_RTOS
#include <FreeRTOS.h>
#include <task.h>
#include <timers.h>

static StaticTask_t xIdleTaskTCB;
static StackType_t uxIdleTaskStack[configMINIMAL_STACK_SIZE];
#endif

static void clock_init(void) {
	RCC->CFGR = RCC->CFGR & ~(RCC_CFGR_SW_Msk);
	RCC->CFGR = 0;
	RCC->CR = (RCC->CR & 0xFF00) | 0x83;
	RCC->CFGR2 = 0;
	RCC->CFGR3 = 0;

#if BOARD == SPARKMAX
	RCC->CR |= RCC_CR_HSEON;
#elif BOARD == VROOM2
	RCC->CR |= RCC_CR_HSEON | RCC_CR_HSEBYP;
#endif

	while (!(RCC->CR | RCC_CR_HSERDY));

	RCC->CFGR |= RCC_CFGR_PLLMUL3 | RCC_CFGR_PLLSRC_HSE_PREDIV;
	RCC->CR |= RCC_CR_PLLON;
	while (!(RCC->CR | RCC_CR_PLLRDY));

	FLASH->ACR |= FLASH_ACR_LATENCY_2;
	RCC->CFGR |= RCC_CFGR_PPRE1_DIV2;
	RCC->CFGR |= RCC_CFGR_SW_PLL;

	RCC->AHBENR |=
		RCC_AHBENR_GPIOAEN |
		RCC_AHBENR_GPIOBEN |
		RCC_AHBENR_GPIOCEN |
		RCC_AHBENR_DMA1EN |
#if BOARD == SPARKMAX
		RCC_AHBENR_DMA2EN;
#elif BOARD == VROOM2
		0;
#endif

	RCC->AHBRSTR |=
		RCC_AHBRSTR_GPIOARST |
		RCC_AHBRSTR_GPIOBRST |
		RCC_AHBRSTR_GPIOCRST;

	RCC->AHBRSTR &= ~(
		RCC_AHBRSTR_GPIOARST |
		RCC_AHBRSTR_GPIOBRST |
		RCC_AHBRSTR_GPIOCRST
		);

	RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
	RCC->APB2RSTR |= RCC_APB2RSTR_SYSCFGRST;
	RCC->APB2RSTR &= ~RCC_APB2RSTR_SYSCFGRST;
}

void sys_init(void) {
	clock_init();

#ifdef NO_RTOS
	RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
	TIM2->PSC = 71;
	TIM2->EGR |= TIM_EGR_UG;
	TIM2->CR1 |= TIM_CR1_CEN;
#endif
}

#ifndef NO_RTOS
void sys_start(void) {
	vTaskStartScheduler();
}

void vApplicationGetIdleTaskMemory(
		StaticTask_t **ppxIdleTaskTCBBuffer,
		StackType_t **ppxIdleTaskStackBuffer,
		uint32_t *pulIdleTaskStackSize) {
	*ppxIdleTaskTCBBuffer = &xIdleTaskTCB;
	*ppxIdleTaskStackBuffer = uxIdleTaskStack;
	*pulIdleTaskStackSize = configMINIMAL_STACK_SIZE;
}

void vApplicationIdleHook(void) {
	__WFI();
}
#else
uint32_t sys_get_time(void) {
	return TIM2->CNT;
}

void sys_delay(uint32_t duration) {
	uint32_t start = sys_get_time();
	while ((sys_get_time() - start) < duration);
}

extern void (*__preinit_array_start [])(void) __attribute__((weak));
extern void (*__preinit_array_end [])(void) __attribute__((weak));
extern void (*__init_array_start [])(void) __attribute__((weak));
extern void (*__init_array_end [])(void) __attribute__((weak));

static void loop_array(void (**start)(void), void (**end)(void)) {
	while (start != end) (*start ++)();
}

void __libc_init_array(void) {
	return;
	loop_array(__preinit_array_start, __preinit_array_end);
	loop_array(__init_array_start, __init_array_end);
}
#endif

__attribute__((noreturn))
void sys_exec(void *vtable) {
	__disable_irq();
	for (int i = 0; i < 7; i++) {
		NVIC->ICER[i] = 0xFFFFFFFF;
		NVIC->ICPR[i] = 0xFFFFFFFF;
	}
	__enable_irq();

	uint32_t *_vtable = (uint32_t *) vtable;
	SCB->VTOR = (uint32_t) _vtable;
	__set_MSP(_vtable[0]);

	typedef void (*noret_ptr)(void) __attribute__((noreturn));
	noret_ptr app_Reset_Handler = (noret_ptr) _vtable[1];
	app_Reset_Handler();
}

__attribute__((noreturn))
void sys_reset(void) {
	NVIC_SystemReset();
}

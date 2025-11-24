#include "adc.h"

#include <stm32f3xx.h>
#include <stdbool.h>
#include <string.h>

#include "analog.h"

#define ADC_SAMPLES 64

#if BOARD == SPARKMAX
#define ADC1_SEQ_LEN 2
#define ADC2_SEQ_LEN 1
#elif BOARD == VROOM2
#define ADC1_SEQ_LEN 5
#define ADC2_SEQ_LEN 0
#endif

#if (ADC1_SEQ_LEN + ADC2_SEQ_LEN) != ADC_CHANNELS
#error "Number of ADC channels does not match"
#endif

#define ADC_SAMPLE_TIME_CYCLES ((int) (19.5 + 12.5))
#define ADC_FREQ_HZ (72000000 / 64)
#define ADC_SAMPLE_PERIOD (((float) ADC_SAMPLE_TIME_CYCLES) / ADC_FREQ_HZ)

static volatile uint16_t adc1_data[ADC1_SEQ_LEN * ADC_SAMPLES];

#if ADC2_SEQ_LEN > 0
static volatile uint16_t adc2_data[ADC2_SEQ_LEN * ADC_SAMPLES];
#endif

static void dma_isr(
		DMA_TypeDef *dma,
		const volatile uint16_t *data,
		int len,
		int off) {

	if (dma->ISR & (DMA_ISR_HTIF1 | DMA_ISR_TCIF1)) {
		bool lower = dma->ISR & DMA_ISR_HTIF1;

		if (!lower) {
			data += len * ADC_SAMPLES / 2;
		}

		for (int i = 0; i < len; i ++) {
			analog_handle_data(
					i + off,
					data + i,
					ADC_SAMPLES / 2,
					len);
		}

		if (lower) {
			dma->IFCR = DMA_IFCR_CHTIF1;
		} else {
			dma->IFCR = DMA_IFCR_CTCIF1;
		}
	}
}

void DMA1_Channel1_IRQHandler(void) {
	dma_isr(DMA1, adc1_data, ADC1_SEQ_LEN, 0);
}

#if BOARD == SPARKMAX
void DMA2_Channel1_IRQHandler(void) {
	dma_isr(DMA2, adc2_data, ADC2_SEQ_LEN, ADC1_SEQ_LEN);
}
#endif

static void adc_config(ADC_TypeDef *adc) {
	adc->CR = 0;
	adc->CR = ADC_CR_ADVREGEN_0;

	// Delay at least 10 microseconds
	for (volatile int i = 0; i < 1000; i ++);

	adc->CR |= ADC_CR_ADCAL;
	while (adc->CR & ADC_CR_ADCAL);

	adc->CR |= ADC_CR_ADEN;
	while (!(adc->ISR & ADC_ISR_ADRDY));

	adc->CFGR |= ADC_CFGR_DMAEN | ADC_CFGR_DMACFG | ADC_CFGR_CONT;

	adc->SMPR1 |=
		4 << ADC_SMPR1_SMP1_Pos |
		4 << ADC_SMPR1_SMP2_Pos |
		4 << ADC_SMPR1_SMP3_Pos |
		4 << ADC_SMPR1_SMP4_Pos |
		4 << ADC_SMPR1_SMP5_Pos |
		4 << ADC_SMPR1_SMP6_Pos |
		4 << ADC_SMPR1_SMP7_Pos |
		4 << ADC_SMPR1_SMP8_Pos |
		4 << ADC_SMPR1_SMP9_Pos;

	adc->SMPR2 |=
		4 << ADC_SMPR2_SMP10_Pos |
		4 << ADC_SMPR2_SMP11_Pos |
		4 << ADC_SMPR2_SMP12_Pos |
		4 << ADC_SMPR2_SMP13_Pos |
		4 << ADC_SMPR2_SMP14_Pos |
		4 << ADC_SMPR2_SMP15_Pos |
		4 << ADC_SMPR2_SMP16_Pos |
		4 << ADC_SMPR2_SMP17_Pos |
		4 << ADC_SMPR2_SMP18_Pos;
}

void adc_sample_periods(float periods[ADC_CHANNELS]) {
	for (int i = 0; i < ADC1_SEQ_LEN; i ++) {
		periods[i] = ADC1_SEQ_LEN * ADC_SAMPLE_PERIOD;
	}

	for (int i = ADC1_SEQ_LEN; i < ADC1_SEQ_LEN + ADC2_SEQ_LEN; i ++) {
		periods[i] = ADC2_SEQ_LEN * ADC_SAMPLE_PERIOD;
	}
}

void adc_init(void) {
#if BOARD == SPARKMAX
	GPIOA->MODER |=
		GPIO_MODER_MODER2_0 | GPIO_MODER_MODER2_1 |
		GPIO_MODER_MODER3_0 | GPIO_MODER_MODER3_1;

	GPIOB->MODER |=
		GPIO_MODER_MODER2_0 | GPIO_MODER_MODER2_1;
#elif BOARD == VROOM2
	GPIOA->MODER |=
		GPIO_MODER_MODER0_0 | GPIO_MODER_MODER0_1 |
		GPIO_MODER_MODER1_0 | GPIO_MODER_MODER1_1 |
		GPIO_MODER_MODER2_0 | GPIO_MODER_MODER2_1 |
		GPIO_MODER_MODER7_0 | GPIO_MODER_MODER7_1;

	GPIOB->MODER |=
		GPIO_MODER_MODER0_0 | GPIO_MODER_MODER0_1;
#endif

#if BOARD == SPARKMAX
	RCC->CFGR2 |= 25 << RCC_CFGR2_ADCPRE12_Pos;
	RCC->AHBENR |= RCC_AHBENR_ADC12EN;

	RCC->AHBRSTR |= RCC_AHBRSTR_ADC12RST;
	RCC->AHBRSTR &= ~RCC_AHBRSTR_ADC12RST;

	adc_config(ADC1);
	adc_config(ADC2);
#elif BOARD == VROOM2
	RCC->CFGR2 |= 25 << RCC_CFGR2_ADC1PRES_Pos;
	RCC->AHBENR |= RCC_AHBENR_ADC1EN;

	RCC->AHBRSTR |= RCC_AHBRSTR_ADC1RST;
	RCC->AHBRSTR &= ~RCC_AHBRSTR_ADC1RST;

	adc_config(ADC1);
#endif

	ADC1->SQR1 |=
#if BOARD == SPARKMAX
		3 << ADC_SQR1_SQ1_Pos |
		4 << ADC_SQR1_SQ2_Pos |
#elif BOARD == VROOM2
		15 << ADC_SQR1_SQ1_Pos |
		3 << ADC_SQR1_SQ4_Pos |
		2 << ADC_SQR1_SQ3_Pos |
		1 << ADC_SQR1_SQ2_Pos |
#endif
		(ADC1_SEQ_LEN - 1) << ADC_SQR1_L_Pos;
	
	ADC1->SQR2 |=
#if BOARD == SPARMAX
		0 |
#elif BOARD == VROOM2
		11 << ADC_SQR2_SQ5_Pos |
#endif
		0;

	DMA1_Channel1->CPAR = (uint32_t) &ADC1->DR;
	DMA1_Channel1->CMAR = (uint32_t) adc1_data;
	DMA1_Channel1->CNDTR = ADC1_SEQ_LEN * ADC_SAMPLES;
	DMA1_Channel1->CCR =
		DMA_CCR_MINC |
		DMA_CCR_MSIZE_0 |
		DMA_CCR_PSIZE_0 |
		DMA_CCR_HTIE |
		DMA_CCR_TCIE |
		DMA_CCR_CIRC;

#if BOARD == SPARKMAX
	ADC2->SQR1 |=
		12 << ADC_SQR1_SQ1_Pos |
		(ADC2_SEQ_LEN - 1) << ADC_SQR1_L_Pos;
	ADC2->SMPR1 |= 4 << ADC_SMPR2_SMP12_Pos;

	DMA2_Channel1->CPAR = (uint32_t) &ADC2->DR;
	DMA2_Channel1->CMAR = (uint32_t) adc2_data;
	DMA2_Channel1->CNDTR = ADC2_SEQ_LEN * ADC_SAMPLES;
	DMA2_Channel1->CCR =
		DMA_CCR_MINC |
		DMA_CCR_MSIZE_0 |
		DMA_CCR_PSIZE_0 |
		DMA_CCR_HTIE |
		DMA_CCR_TCIE |
		DMA_CCR_CIRC;
#endif

	NVIC_SetPriority(DMA1_Channel1_IRQn, 9);
	NVIC_EnableIRQ(DMA1_Channel1_IRQn);
	DMA1_Channel1->CCR |= DMA_CCR_EN;
	ADC1->CR |= ADC_CR_ADSTART;

#if BOARD == SPARKMAX
	NVIC_SetPriority(DMA2_Channel1_IRQn, 9);
	NVIC_EnableIRQ(DMA2_Channel1_IRQn);
	DMA2_Channel1->CCR |= DMA_CCR_EN;
	ADC2->CR |= ADC_CR_ADSTART;
#endif
}

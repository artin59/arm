#include "spi.h"

#include <stm32f3xx.h>

#include "board.h"

#if BOARD == SPARKMAX
#define SPIx SPI2
#define DMA_RX DMA1_Channel4
#define DMA_TX DMA1_Channel5
#elif BOARD == VROOM2
#define SPIx SPI3
#define DMA_RX DMA1_Channel2
#define DMA_TX DMA1_Channel3
#endif

void spi_init(void) {
#if BOARD == SPARKMAX
	GPIOB->MODER =
		GPIO_MODER_MODER13_1 |
		GPIO_MODER_MODER14_1 |
		GPIO_MODER_MODER15_1;

	GPIOB->AFR[1] |=
		5 << GPIO_AFRH_AFRH5_Pos |
		5 << GPIO_AFRH_AFRH6_Pos |
		5 << GPIO_AFRH_AFRH7_Pos;

	RCC->APB1ENR |= RCC_APB1ENR_SPI2EN;
	RCC->APB1RSTR |= RCC_APB1RSTR_SPI2RST;
	RCC->APB1RSTR &= ~RCC_APB1RSTR_SPI2RST;
#elif BOARD == VROOM2
	GPIOB->MODER &=
		(~GPIO_MODER_MODER3_Msk) &
		(~GPIO_MODER_MODER4_Msk);

	GPIOB->MODER |=
		GPIO_MODER_MODER3_1 |
		GPIO_MODER_MODER4_1 |
		GPIO_MODER_MODER5_1;

	GPIOB->AFR[0] |=
		6 << GPIO_AFRL_AFRL3_Pos |
		6 << GPIO_AFRL_AFRL4_Pos |
		6 << GPIO_AFRL_AFRL5_Pos;

	RCC->APB1ENR |= RCC_APB1ENR_SPI3EN;
	RCC->APB1RSTR |= RCC_APB1RSTR_SPI3RST;
	RCC->APB1RSTR &= ~RCC_APB1RSTR_SPI3RST;
#endif

	SPIx->CR1 |= SPI_CR1_BR_0 | SPI_CR1_BR_2 | SPI_CR1_CPHA | SPI_CR1_MSTR;
	SPIx->CR2 |= SPI_CR2_SSOE | SPI_CR2_FRXTH;

	DMA_RX->CCR |= DMA_CCR_MINC;
	DMA_RX->CPAR = (uint32_t) &SPIx->DR;

	DMA_TX->CCR |= DMA_CCR_MINC | DMA_CCR_DIR;
	DMA_TX->CPAR = (uint32_t) &SPIx->DR;
}

void spi_transceive(const uint8_t *tx, uint8_t *rx, size_t len) {
	if (len == 0) return;
	if (!tx && !rx) return;

	if (!tx || !(SPIx->CR1 & SPI_CR1_BIDIMODE)) {
		SPIx->CR1 &= ~SPI_CR1_BIDIOE;
	} else {
		SPIx->CR1 |= SPI_CR1_BIDIOE;
	}

	SPIx->CR2 |= (rx ? SPI_CR2_RXDMAEN : 0) | (tx ? SPI_CR2_TXDMAEN : 0);

	if (rx) {
		DMA_RX->CMAR = (uint32_t) rx;
		DMA_RX->CNDTR = len;
		DMA_RX->CCR |= DMA_CCR_EN;
	}

	if (tx) {
		DMA_TX->CMAR = (uint32_t) tx;
		DMA_TX->CNDTR = len;
		DMA_TX->CCR |= DMA_CCR_EN;
	}

	SPIx->CR1 |= SPI_CR1_SPE;

	while ((tx ? DMA_TX->CNDTR : 0) || (rx ? DMA_RX->CNDTR : 0));

	DMA_RX->CCR &= ~(DMA_CCR_EN);
	DMA_TX->CCR &= ~(DMA_CCR_EN);

	if (!tx && SPIx->CR1 & SPI_CR1_BIDIMODE) {
		SPIx->CR1 &= ~(SPI_CR1_SPE);
		while (SPIx->SR & SPI_SR_BSY);
	} else {
		while (SPIx->SR & SPI_SR_FTLVL_Msk);
		while (SPIx->SR & SPI_SR_BSY);
		SPIx->CR1 &= ~(SPI_CR1_SPE);
	}
	// Discard remaining data
	while (SPIx->SR & SPI_SR_FRLVL_Msk) (void) SPIx->DR;

	SPIx->CR2 &= ~(SPI_CR2_TXDMAEN | SPI_CR2_RXDMAEN);
}

void spi_mode(int mode) {
	switch (mode) {
		case SPI_4WIRE:
			SPIx->CR1 &= ~SPI_CR1_BIDIMODE;
			break;
		case SPI_3WIRE:
			SPIx->CR1 |= SPI_CR1_BIDIMODE | SPI_CR1_BIDIOE;
			break;
	}
}

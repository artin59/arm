#ifndef LED_H
#define LED_H

#include <stdint.h>

#define LED_OFF 0

#define LED_RED 1
#define LED_GREEN 2
#define LED_BLUE 4
#define LED_YELLOW (LED_RED | LED_GREEN)
#define LED_MAGENTA (LED_RED | LED_BLUE)
#define LED_CYAN (LED_GREEN | LED_BLUE)
#define LED_WHITE (LED_RED | LED_GREEN | LED_BLUE)

#define LED_RED2 (LED_RED << 3)
#define LED_GREEN2 (LED_GREEN << 3)
#define LED_BLUE2 (LED_BLUE << 3)
#define LED_YELLOW2 (LED_YELLOW << 3)
#define LED_MAGENTA2 (LED_MAGENTA << 3)
#define LED_CYAN2 (LED_CYAN << 3)
#define LED_WHITE2 (LED_WHITE << 3)

#define LED_SOLID 0
#define LED_BLINK_FAST 64
#define LED_BLINK_NORMAL 128
#define LED_BLINK_SLOW 192

void led_init(void);

void led_set(uint8_t state);

#endif

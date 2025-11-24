#ifndef SYS_H
#define SYS_H

#ifdef NO_RTOS
#include <stdint.h>
#endif

void sys_init(void);

#ifndef NO_RTOS
void sys_start(void);
#else
uint32_t sys_get_time(void);

void sys_delay(uint32_t duration);
#endif

__attribute__((noreturn))
void sys_exec(void *vtable);

__attribute__((noreturn))
void sys_reset(void);

#endif

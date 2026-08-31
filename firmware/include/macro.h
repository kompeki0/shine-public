#ifndef SHINE_PROGRAMMABLE_MACRO_H
#define SHINE_PROGRAMMABLE_MACRO_H
#include <stdint.h>
void macro_reset(void);
uint8_t macro_start(uint8_t id);
void macro_tick(void);
uint8_t macro_busy(void);
uint8_t macro_modifiers(void);
uint8_t macro_usage(void);
#endif

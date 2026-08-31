#ifndef SHINE_PROGRAMMABLE_SHINE_MODE_H
#define SHINE_PROGRAMMABLE_SHINE_MODE_H
#include <stdint.h>

void shine_mode_reset(uint16_t suppress_until_release);
void shine_mode_tick(uint16_t keys);
uint16_t shine_mode_physical_keys(void);
uint8_t shine_mode_modifiers(void);
uint8_t shine_mode_usage(void);

#endif

#ifndef SHINE_PROGRAMMABLE_KEYSCAN_H
#define SHINE_PROGRAMMABLE_KEYSCAN_H
#include <stdint.h>
void keyscan_init(uint8_t debounce_ms);
void keyscan_set_debounce(uint8_t debounce_ms);
uint16_t keyscan_tick(uint16_t raw);
uint16_t keyscan_state(void);
void keyscan_debug(uint8_t *values, uint8_t *debounce_threshold);
#endif

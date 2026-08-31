#ifndef SHINE_PROGRAMMABLE_BOARD_H
#define SHINE_PROGRAMMABLE_BOARD_H
#include <stdint.h>
void board_init(void);
uint16_t board_read_keys(void);
void board_debug_ports(uint8_t *p1, uint8_t *p3);
uint8_t board_take_tick(void);
uint32_t board_millis(void);
void board_wait_ms(uint16_t ms);
#endif

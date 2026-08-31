#ifndef SHINE_PROGRAMMABLE_KEYMAP_H
#define SHINE_PROGRAMMABLE_KEYMAP_H
#include <stdint.h>
#include "config_store.h"
void keymap_reset(uint16_t suppress_until_release);
void keymap_tick(uint16_t keys);
uint16_t keymap_held_mask(void);
uint8_t keymap_held_modifiers(uint8_t key);
uint8_t keymap_held_usage(uint8_t key);
uint8_t keymap_tap_usage(void);
uint8_t keymap_active_layer(void);
#endif

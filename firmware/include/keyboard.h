#ifndef SHINE_PROGRAMMABLE_KEYBOARD_H
#define SHINE_PROGRAMMABLE_KEYBOARD_H
#include <stdint.h>
void keyboard_reset(void);
void keyboard_force_release(void);
void keyboard_task(void);
uint8_t keyboard_neutral_sent(void);
uint8_t keyboard_release_pending(void);
#endif

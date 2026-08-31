#include "keyboard.h"
#include "config_store.h"
#include "keymap.h"
#include "macro.h"
#include "usb_device.h"
#include "shine_mode.h"

static __xdata uint8_t last_sent[KEYBOARD_REPORT_SIZE];
static __data uint8_t release_required;

static uint8_t report_is_zero(const uint8_t *r) {
    uint8_t i; for(i = 0; i < KEYBOARD_REPORT_SIZE; i++) if(r[i]) return 0; return 1;
}

void keyboard_reset(void) {
    uint8_t i; for(i = 0; i < KEYBOARD_REPORT_SIZE; i++) last_sent[i] = 0xFF;
    release_required = 1;
}

void keyboard_force_release(void) { release_required = 1; }

void keyboard_task(void) {
    uint8_t report[KEYBOARD_REPORT_SIZE] = {0,0,0,0,0,0,0,0};
    uint8_t i, j, count = 0, duplicate, changed = 0, usage, modifiers; uint16_t held;
    if(!release_required) {
        held = config_shine_enabled() ? shine_mode_physical_keys() : keymap_held_mask();
        for(i = 0; i < KEY_COUNT; i++) if(held & ((uint16_t)1 << i)) {
            if(config_shine_enabled()) {
                static const __code uint8_t fixed_usage[KEY_COUNT] = {0x16,0x0B,0x0C,0x11,0x08,0x1E,0,0x2C,0x28};
                usage = fixed_usage[i]; modifiers = i == 5 ? 0x02 : 0;
            } else { usage = keymap_held_usage(i); modifiers = keymap_held_modifiers(i); }
            report[0] |= modifiers;
            if(usage >= 0x04 && usage <= 0xDF) {
                duplicate = 0;
                for(j = 0; j < count && j < 6; j++) if(report[2 + j] == usage) duplicate = 1;
                if(!duplicate) { if(count < 6) report[2 + count] = usage; count++; }
            }
        }
        if(!config_shine_enabled()) {
            usage = keymap_tap_usage();
            if(usage) {
                duplicate = 0;
                for(j = 0; j < count && j < 6; j++) if(report[2 + j] == usage) duplicate = 1;
                if(!duplicate) { if(count < 6) report[2 + count] = usage; count++; }
            }
        }
        usage = config_shine_enabled() ? shine_mode_usage() : macro_usage();
        modifiers = config_shine_enabled() ? shine_mode_modifiers() : macro_modifiers();
        if(usage) {
            report[0] |= modifiers; duplicate = 0;
            for(j = 0; j < count && j < 6; j++) if(report[2 + j] == usage) duplicate = 1;
            if(!duplicate) { if(count < 6) report[2 + count] = usage; count++; }
        }
        if(count > 6) for(i = 2; i < 8; i++) report[i] = 0x01;
    }
    for(i = 0; i < KEYBOARD_REPORT_SIZE; i++) if(report[i] != last_sent[i]) changed = 1;
    if(changed && usb_keyboard_send(report)) {
        for(i = 0; i < KEYBOARD_REPORT_SIZE; i++) last_sent[i] = report[i];
        if(release_required && report_is_zero(report)) release_required = 0;
    } else if(!changed && release_required && report_is_zero(report)) release_required = 0;
}

uint8_t keyboard_neutral_sent(void) { return !release_required && report_is_zero(last_sent); }
#if ENABLE_DIAGNOSTICS
uint8_t keyboard_release_pending(void) { return release_required; }
#endif

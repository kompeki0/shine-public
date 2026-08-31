#include "app.h"
#include "config_store.h"
#include "keyboard.h"
#include "keymap.h"
#include "keyscan.h"
#include "macro.h"
#include "shine_mode.h"

static __data uint16_t last_keys;
static __data uint16_t mode_hold_ms;
static __data uint8_t mode_state;

#define MODE_IDLE         0
#define MODE_HOLDING      1
#define MODE_COMMIT       2
#define MODE_WAIT_RELEASE 3

static void reset_engines(uint16_t suppress) {
    macro_reset(); keymap_reset(suppress); shine_mode_reset(suppress);
}

static void reset_mode_gesture(uint16_t suppress) {
    mode_hold_ms = 0; mode_state = suppress ? MODE_WAIT_RELEASE : MODE_IDLE;
}

void app_init(void) {
    last_keys = 0; reset_mode_gesture(0); reset_engines(0); keyboard_reset();
}

void app_lifecycle_reset(void) {
    reset_mode_gesture(last_keys); reset_engines(last_keys); keyboard_force_release();
}

void app_tick(uint16_t keys) {
    last_keys = keys;
    if(mode_state == MODE_WAIT_RELEASE) {
        if(!keys) { mode_state = MODE_IDLE; reset_engines(0); }
        return;
    }
    if(mode_state == MODE_COMMIT) return;
    if(keys == KEY_MASK_MODE_TOGGLE) {
        if(mode_state == MODE_IDLE) {
            mode_state = MODE_HOLDING; mode_hold_ms = 0;
            reset_engines(keys); keyboard_force_release();
        }
        if(mode_hold_ms < MODE_TOGGLE_HOLD_MS) mode_hold_ms++;
        if(mode_hold_ms >= MODE_TOGGLE_HOLD_MS) mode_state = MODE_COMMIT;
        return;
    }
    if(mode_state == MODE_HOLDING) {
        reset_mode_gesture(keys); reset_engines(keys); keyboard_force_release(); return;
    }
    if(config_shine_enabled()) shine_mode_tick(keys);
    else { keymap_tick(keys); macro_tick(); }
}

void app_task(void) {
    keyboard_task();
    if(mode_state == MODE_COMMIT && keyboard_neutral_sent() && !config_write_active()) {
        (void)config_toggle_shine_enabled();
        mode_state = MODE_WAIT_RELEASE; reset_engines(last_keys); keyboard_force_release();
    }
}

void app_prepare_config_apply(void) {
    reset_mode_gesture(last_keys); reset_engines(last_keys); keyboard_force_release();
}

void app_finish_config_apply(void) {
    keyscan_set_debounce(config_debounce_ms());
    reset_mode_gesture(last_keys); reset_engines(last_keys); keyboard_force_release();
}

uint8_t app_release_complete(void) { return keyboard_neutral_sent(); }

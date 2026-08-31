#include "shine_mode.h"
#include "config_store.h"
#include "fw_config.h"

enum ShineState { SHINE_WAIT_RELEASE = 0, SHINE_IDLE, SHINE_LANG_PENDING, SHINE_LANG_SEQUENCE, SHINE_REPEAT };
enum ShinePhase { SHINE_NEUTRAL = 0, SHINE_PRESS, SHINE_RELEASE, SHINE_GAP };

static const __code uint8_t repeat_usage[8] = { 0x16, 0x0B, 0x0C, 0x11, 0x08, 0x1E, 0x2C, 0x28 };
static __data uint16_t keys_now;
static __data uint16_t hold_ms;
static __data uint16_t delay_ms;
static __data uint8_t state;
static __data uint8_t phase;
static __data uint8_t token;
static __data uint8_t stop_after_cycle;
static __data uint8_t output_modifiers;
static __data uint8_t output_usage;

static void output_clear(void) { output_modifiers = 0; output_usage = 0; }

static void language_shortcut(void) {
    uint8_t profile = config_shine_host_profile();
    if(profile == SHINE_PROFILE_WIN_US) { output_modifiers = 0x04; output_usage = 0x35; }
    else if(profile == SHINE_PROFILE_MAC) { output_modifiers = 0x01; output_usage = 0x2C; }
    else { output_modifiers = 0; output_usage = 0x35; }
}

void shine_mode_reset(uint16_t suppress_until_release) {
    keys_now = suppress_until_release;
    hold_ms = 0; delay_ms = 0; phase = SHINE_NEUTRAL; token = 0; stop_after_cycle = 0;
    output_clear(); state = suppress_until_release ? SHINE_WAIT_RELEASE : SHINE_IDLE;
}

void shine_mode_tick(uint16_t keys) {
    keys_now = keys;
    if(state == SHINE_WAIT_RELEASE) {
        output_clear();
        if(keys == 0) state = SHINE_IDLE;
        return;
    }
    if(state == SHINE_IDLE) {
        if(keys & KEY_MASK_K7) { hold_ms = 0; state = SHINE_LANG_PENDING; }
        return;
    }
    if(state == SHINE_LANG_PENDING) {
        if(!(keys & KEY_MASK_K7)) { output_clear(); phase = SHINE_NEUTRAL; delay_ms = 0; state = SHINE_LANG_SEQUENCE; return; }
        if(hold_ms < SHINE_LONG_PRESS_MS) hold_ms++;
        if(hold_ms >= SHINE_LONG_PRESS_MS) {
            output_clear(); phase = SHINE_NEUTRAL; token = 0; stop_after_cycle = 0; delay_ms = 0; state = SHINE_REPEAT;
        }
        return;
    }
    if(state == SHINE_LANG_SEQUENCE) {
        if(delay_ms) { delay_ms--; return; }
        if(phase == SHINE_NEUTRAL) { output_clear(); phase = SHINE_PRESS; return; }
        if(phase == SHINE_PRESS) { language_shortcut(); delay_ms = SHINE_KEY_DOWN_MS; phase = SHINE_RELEASE; return; }
        if(phase == SHINE_RELEASE) { output_clear(); delay_ms = SHINE_KEY_GAP_MS; phase = SHINE_GAP; return; }
        state = SHINE_WAIT_RELEASE; return;
    }
    if(!(keys & KEY_MASK_K7)) stop_after_cycle = 1;
    if(phase == SHINE_GAP && stop_after_cycle) { output_clear(); state = SHINE_WAIT_RELEASE; return; }
    if(delay_ms) { delay_ms--; return; }
    if(phase == SHINE_NEUTRAL) { output_clear(); delay_ms = SHINE_KEY_GAP_MS; phase = SHINE_PRESS; return; }
    if(phase == SHINE_PRESS) {
        output_modifiers = token == 5 ? 0x02 : 0;
        output_usage = repeat_usage[token]; delay_ms = SHINE_KEY_DOWN_MS; phase = SHINE_RELEASE; return;
    }
    if(phase == SHINE_RELEASE) {
        output_clear();
        if(token == 7) { phase = SHINE_GAP; delay_ms = SHINE_CYCLE_GAP_MS; }
        else { token++; phase = SHINE_PRESS; delay_ms = SHINE_KEY_GAP_MS; }
        return;
    }
    token = 0; phase = SHINE_PRESS;
}

uint16_t shine_mode_physical_keys(void) {
    if(state != SHINE_IDLE && state != SHINE_LANG_PENDING) return 0;
    return keys_now & (uint16_t)~KEY_MASK_K7;
}
uint8_t shine_mode_modifiers(void) { return output_modifiers; }
uint8_t shine_mode_usage(void) { return output_usage; }

#include "macro.h"
#include "config_store.h"

static __data uint8_t active;
static __data uint8_t macro_id;
static __data uint8_t step_id;
static __data uint8_t out_modifiers;
static __data uint8_t out_usage;
static __data uint16_t remaining;
static __data uint8_t phase;

void macro_reset(void) {
    active = 0; macro_id = 0; step_id = 0; out_modifiers = 0; out_usage = 0; remaining = 0; phase = 0;
}

static uint8_t begin_step(void) {
    uint8_t delay;
    config_macro_step_get(macro_id, step_id, &out_modifiers, &out_usage, &delay);
    if(!out_usage) { macro_reset(); return 0; }
    remaining = config_macro_press_ms(); phase = 1; return 1;
}

uint8_t macro_start(uint8_t id) {
    if(active || id >= MACRO_COUNT) return 0;
    active = 1; macro_id = id; step_id = 0;
    return begin_step();
}

void macro_tick(void) {
    uint8_t modifiers, usage, delay;
    if(!active) return;
    if(remaining) { remaining--; return; }
    if(phase == 1) {
        config_macro_step_get(macro_id, step_id, &modifiers, &usage, &delay);
        out_modifiers = 0; out_usage = 0; phase = 2;
        remaining = (uint16_t)delay * 10u + 1u;
        return;
    }
    step_id++;
    if(step_id >= MACRO_STEPS) { macro_reset(); return; }
    begin_step();
}

uint8_t macro_busy(void) { return active; }
uint8_t macro_modifiers(void) { return out_modifiers; }
uint8_t macro_usage(void) { return out_usage; }

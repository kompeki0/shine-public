#include "keyscan.h"
#include "fw_config.h"

static __data uint8_t integrator[KEY_COUNT];
static __data uint8_t threshold;
static __data uint16_t state;

void keyscan_init(uint8_t debounce_ms) {
    uint8_t i;
    for(i = 0; i < KEY_COUNT; i++) integrator[i] = 0;
    state = 0; keyscan_set_debounce(debounce_ms);
}

void keyscan_set_debounce(uint8_t debounce_ms) {
    threshold = debounce_ms >= 1 && debounce_ms <= 20 ? debounce_ms : 5;
}

uint16_t keyscan_tick(uint16_t raw) {
    uint8_t i; uint16_t bit = 1;
    for(i = 0; i < KEY_COUNT; i++, bit <<= 1) {
        if(raw & bit) {
            if(integrator[i] < threshold) integrator[i]++;
            if(integrator[i] == threshold) state |= bit;
        } else {
            if(integrator[i]) integrator[i]--;
            if(!integrator[i]) state &= (uint16_t)~bit;
        }
    }
    return state;
}

#if ENABLE_DIAGNOSTICS
uint16_t keyscan_state(void) { return state; }

void keyscan_debug(uint8_t *values, uint8_t *debounce_threshold) {
    uint8_t i;
    for(i = 0; i < KEY_COUNT; i++) values[i] = integrator[i];
    *debounce_threshold = threshold;
}
#endif

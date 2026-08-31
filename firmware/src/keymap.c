#include "keymap.h"
#include "macro.h"

static __xdata action_t latched[KEY_COUNT];
static __data uint16_t held;
static __data uint16_t suppressed;
static __data uint8_t toggles;
static __data uint8_t tap_usage;
static __data uint8_t tap_remaining;
static __data uint8_t pending_key;
static __data uint8_t pending_elapsed;

static uint8_t dual_role(uint8_t usage) {
    return (usage >= ACTION_MT_LCTRL && usage <= ACTION_MT_RGUI) || usage == ACTION_LT1 || usage == ACTION_LT2;
}

static uint8_t enabled_layers(void) {
    uint8_t i, layers = toggles;
    for(i = 0; i < KEY_COUNT; i++) if(held & ((uint16_t)1 << i)) {
        if(latched[i].usage == ACTION_MO1 || (latched[i].usage == ACTION_LT1 && pending_key != i)) layers |= 1;
        if(latched[i].usage == ACTION_MO2 || (latched[i].usage == ACTION_LT2 && pending_key != i)) layers |= 2;
    }
    return layers;
}

static void resolve(uint8_t key, uint8_t *modifiers, uint8_t *usage) {
    uint8_t layers = enabled_layers(); int8_t layer;
    for(layer = 2; layer >= 0; layer--) {
        if(layer && !(layers & (1 << (layer - 1)))) continue;
        config_action_get((uint8_t)layer, key, modifiers, usage);
        if(*usage != ACTION_TRANSPARENT) return;
    }
    *modifiers = 0; *usage = 0;
}

void keymap_reset(uint16_t suppress_until_release) {
    uint8_t i; held = 0; toggles = 0; suppressed = suppress_until_release;
    tap_usage = 0; tap_remaining = 0; pending_key = 0xFF; pending_elapsed = 0;
    for(i = 0; i < KEY_COUNT; i++) { latched[i].modifiers = 0; latched[i].usage = 0; }
}

void keymap_tick(uint16_t keys) {
    uint8_t i; uint16_t bit, pressed, released;
    if(tap_remaining && !--tap_remaining) tap_usage = 0;
    suppressed &= keys;
    released = held & (uint16_t)~keys;
    for(i = 0, bit = 1; i < KEY_COUNT; i++, bit <<= 1) if(released & bit) {
        if(pending_key == i) {
            tap_usage = latched[i].modifiers;
            tap_remaining = TAP_PULSE_MS;
            pending_key = 0xFF;
        }
        held &= (uint16_t)~bit;
        latched[i].modifiers = 0; latched[i].usage = 0;
    }
    pressed = keys & (uint16_t)~held & (uint16_t)~suppressed;
    for(i = 0, bit = 1; i < KEY_COUNT; i++, bit <<= 1) {
        if(pressed & bit) {
            if(pending_key < KEY_COUNT) pending_key = 0xFF;
            resolve(i, &latched[i].modifiers, &latched[i].usage); held |= bit;
            if(dual_role(latched[i].usage)) { pending_key = i; pending_elapsed = 0; }
            else if(latched[i].usage == ACTION_TG1) toggles ^= 1;
            else if(latched[i].usage == ACTION_TG2) toggles ^= 2;
            else if(latched[i].usage >= ACTION_MACRO0 && latched[i].usage <= ACTION_MACRO3) macro_start(latched[i].usage - ACTION_MACRO0);
        }
    }
    if(pending_key < KEY_COUNT && ++pending_elapsed >= TAP_HOLD_DEFAULT_MS) pending_key = 0xFF;
}

uint16_t keymap_held_mask(void) { return held; }
uint8_t keymap_held_modifiers(uint8_t key) {
    uint8_t usage = latched[key].usage;
    if(pending_key == key) return 0;
    if(usage >= ACTION_MT_LCTRL && usage <= ACTION_MT_RGUI) return 1 << (usage - ACTION_MT_LCTRL);
    if(usage == ACTION_LT1 || usage == ACTION_LT2) return 0;
    return latched[key].modifiers;
}
uint8_t keymap_held_usage(uint8_t key) { return dual_role(latched[key].usage) ? 0 : latched[key].usage; }
uint8_t keymap_tap_usage(void) { return tap_usage; }
uint8_t keymap_active_layer(void) { uint8_t l = enabled_layers(); return (l & 2) ? 2 : ((l & 1) ? 1 : 0); }

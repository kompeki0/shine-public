#include "config_store.h"
#include "dataflash.h"

static __xdata uint8_t current[CONFIG_SIZE];
static __xdata uint8_t staging[CONFIG_SIZE];
static __xdata uint8_t received[16];
static __data uint8_t state_value;
static __data uint8_t transaction_active;
static __data uint8_t flash_has_current;
static __data uint8_t active_host_profile;
static __data uint16_t transaction_crc;

#include "factory_default.inc"

uint16_t config_crc16(const uint8_t *bytes, uint8_t length) {
    uint16_t crc = 0xFFFF; uint8_t i, bit;
    for(i = 0; i < length; i++) {
        crc ^= (uint16_t)bytes[i] << 8;
        for(bit = 0; bit < 8; bit++) crc = crc & 0x8000 ? (uint16_t)((crc << 1) ^ 0x1021) : (uint16_t)(crc << 1);
    }
    return crc;
}

static uint8_t valid_normal_usage(uint8_t usage) {
    return usage >= 0x04 && usage <= 0xDF;
}

static uint8_t validate_actions_and_macros(const uint8_t *b, uint8_t allow_dual_role) {
    uint8_t i, usage, modifiers, ended;
    for(i = 0; i < 27; i++) {
        modifiers = b[12 + i * 2]; usage = b[13 + i * 2];
        if(usage == 0) { if(modifiers) return 0; continue; }
        if(valid_normal_usage(usage)) continue;
        if((usage >= ACTION_MT_LCTRL && usage <= ACTION_MT_RGUI) ||
           usage == ACTION_LT1 || usage == ACTION_LT2) {
            if(!allow_dual_role || !valid_normal_usage(modifiers)) return 0;
            continue;
        }
        if(modifiers) return 0;
        if(usage != ACTION_NOOP && usage != ACTION_TRANSPARENT &&
           usage != ACTION_MO1 && usage != ACTION_MO2 && usage != ACTION_TG1 &&
           usage != ACTION_TG2 && (usage < ACTION_MACRO0 || usage > ACTION_MACRO3)) return 0;
    }
    for(i = 0; i < MACRO_COUNT; i++) {
        uint8_t step; ended = 0;
        for(step = 0; step < MACRO_STEPS; step++) {
            uint8_t pos = 66 + i * 12 + step * 3;
            modifiers = b[pos]; usage = b[pos + 1];
            if(b[pos + 2] > 200) return 0;
            if(ended) { if(modifiers || usage || b[pos + 2]) return 0; continue; }
            if(!usage) { if(modifiers || b[pos + 2]) return 0; ended = 1; continue; }
            if(!valid_normal_usage(usage)) return 0;
        }
    }
    return 1;
}

static uint8_t validate_record(const uint8_t *b, uint8_t accept_legacy) {
    uint8_t i, schema = b[4]; uint16_t stored;
    if(b[127] != 0xA5 || b[0] != 'S' || b[1] != '9' || b[2] != 'M' || b[3] != 'P') return 0;
    if((accept_legacy ? (schema != 1 && schema != 2) : schema != CONFIG_SCHEMA) || b[5] != 128 || b[10] != 3 || b[11] != 4) return 0;
    if(b[8] < 1 || b[8] > 20 || b[9] < 10 || b[9] > 100) return 0;
    if(schema == 1) {
        if(b[7]) return 0;
        for(i = 114; i < 125; i++) if(b[i]) return 0;
    } else {
        if((b[7] & (uint8_t)~SHINE_FLAG_ENABLED) || b[114] >= SHINE_PROFILE_COUNT) return 0;
        for(i = 115; i < 125; i++) if(b[i]) return 0;
    }
    stored = (uint16_t)b[125] | ((uint16_t)b[126] << 8);
    return config_crc16(b, 125) == stored && validate_actions_and_macros(b, schema == CONFIG_SCHEMA);
}

uint8_t config_validate(const uint8_t *b) { return validate_record(b, 0); }

static void copy_code_default(uint8_t *dest) {
    uint8_t i; for(i = 0; i < CONFIG_SIZE; i++) dest[i] = factory_default_bytes[i];
}

void config_store_init(uint8_t safe_start) {
    uint8_t i; uint16_t crc;
    transaction_active = 0; flash_has_current = 0;
    for(i = 0; i < CONFIG_SIZE; i++) staging[i] = dataflash_read_byte(i);
    if(!safe_start && config_validate(staging)) {
        for(i = 0; i < CONFIG_SIZE; i++) current[i] = staging[i];
        state_value = CONFIG_STATE_VALID; flash_has_current = 1;
    } else if(!safe_start && validate_record(staging, 1)) {
        for(i = 0; i < CONFIG_SIZE; i++) current[i] = staging[i];
        current[4] = CONFIG_SCHEMA;
        if(staging[4] == 1) { current[7] = 0; current[114] = SHINE_PROFILE_WIN_JIS; }
        for(i = 115; i < 125; i++) current[i] = 0;
        crc = config_crc16(current, 125); current[125] = crc & 0xFF; current[126] = crc >> 8;
        state_value = CONFIG_STATE_MIGRATED;
    } else {
        copy_code_default(current);
        state_value = safe_start ? CONFIG_STATE_SAFE : CONFIG_STATE_DEFAULTS;
    }
    active_host_profile = current[114];
}

uint8_t config_state(void) { return state_value; }
uint8_t config_generation(void) { return current[6]; }
uint16_t config_crc(void) { return (uint16_t)current[125] | ((uint16_t)current[126] << 8); }
uint8_t config_debounce_ms(void) { return current[8]; }
uint8_t config_macro_press_ms(void) { return current[9]; }
uint8_t config_shine_enabled(void) { return (current[7] & SHINE_FLAG_ENABLED) != 0; }
uint8_t config_shine_host_profile(void) { return active_host_profile; }
void config_set_session_host_profile(uint8_t profile) { if(profile < SHINE_PROFILE_COUNT) active_host_profile = profile; }
void config_read_range(uint8_t o, uint8_t n, uint8_t *d) { while(n--) *d++ = current[o++]; }

void config_action_get(uint8_t layer, uint8_t key, uint8_t *modifiers, uint8_t *usage) {
    uint8_t pos = 12 + (layer * KEY_COUNT + key) * 2;
    *modifiers = current[pos]; *usage = current[pos + 1];
}

void config_macro_step_get(uint8_t macro_id, uint8_t step, uint8_t *modifiers, uint8_t *usage, uint8_t *delay_10ms) {
    uint8_t pos = 66 + macro_id * 12 + step * 3;
    *modifiers = current[pos]; *usage = current[pos + 1]; *delay_10ms = current[pos + 2];
}

uint8_t config_begin_write(uint8_t length, uint16_t expected_crc) {
    uint8_t i; if(length != CONFIG_SIZE) return 0;
    for(i = 0; i < 16; i++) received[i] = 0;
    transaction_crc = expected_crc; transaction_active = 1; return 1;
}

uint8_t config_write_chunk(uint8_t offset, const uint8_t *data, uint8_t length) {
    uint8_t i, byte, mask;
    if(!transaction_active || !length || length > 25 || (uint16_t)offset + length > CONFIG_SIZE) return 0;
    for(i = 0; i < length; i++) {
        byte = (offset + i) >> 3; mask = 1 << ((offset + i) & 7);
        if((received[byte] & mask) && staging[offset + i] != data[i]) return 0;
    }
    for(i = 0; i < length; i++) {
        staging[offset + i] = data[i];
        received[(offset + i) >> 3] |= 1 << ((offset + i) & 7);
    }
    return 1;
}

uint8_t config_staging_complete(void) {
    uint8_t i; if(!transaction_active) return 0;
    for(i = 0; i < 16; i++) if(received[i] != 0xFF) return 0;
    return 1;
}

uint8_t config_staging_valid(uint16_t expected_crc) {
    uint16_t stored;
    if(!config_staging_complete() || expected_crc != transaction_crc) return 0;
    stored = (uint16_t)staging[125] | ((uint16_t)staging[126] << 8);
    return stored == expected_crc && config_validate(staging);
}

uint8_t config_commit_staging(void) {
    uint8_t i, same = flash_has_current;
    if(!config_staging_valid(transaction_crc)) return 0;
    if(same) for(i = 0; i < CONFIG_SIZE; i++) if(current[i] != staging[i]) { same = 0; break; }
    if(!same) {
        if(!dataflash_write_byte(127, 0)) return 0;
        for(i = 0; i < 127; i++) if(!dataflash_write_byte(i, staging[i])) return 0;
        if(!dataflash_write_byte(127, 0xA5)) return 0;
        for(i = 0; i < CONFIG_SIZE; i++) if(dataflash_read_byte(i) != staging[i]) return 0;
    }
    for(i = 0; i < CONFIG_SIZE; i++) current[i] = staging[i];
    active_host_profile = current[114];
    state_value = CONFIG_STATE_VALID; flash_has_current = 1; transaction_active = 0; return 1;
}

static uint8_t persist_changed_byte(uint8_t offset, uint8_t value) {
    uint8_t i, ok; uint16_t crc;
    if(flash_has_current && current[offset] == value) return 1;
    for(i = 0; i < CONFIG_SIZE; i++) staging[i] = current[i];
    staging[6] = current[6] + 1;
    staging[offset] = value;
    crc = config_crc16(staging, 125); staging[125] = crc & 0xFF; staging[126] = crc >> 8;
    for(i = 0; i < 16; i++) received[i] = 0xFF;
    transaction_crc = crc; transaction_active = 1;
    ok = config_commit_staging();
    if(!ok) transaction_active = 0;
    return ok;
}

uint8_t config_save_host_profile(uint8_t profile) {
    if(profile >= SHINE_PROFILE_COUNT) return 0;
    active_host_profile = profile;
    return persist_changed_byte(114, profile);
}

uint8_t config_toggle_shine_enabled(void) { return persist_changed_byte(7, current[7] ^ SHINE_FLAG_ENABLED); }

void config_abort_write(void) { transaction_active = 0; }
uint8_t config_write_active(void) { return transaction_active; }

void config_stage_factory_reset(void) {
    uint8_t i; uint16_t crc;
    copy_code_default(staging); staging[6] = current[6] + 1;
    crc = config_crc16(staging, 125); staging[125] = crc & 0xFF; staging[126] = crc >> 8;
    for(i = 0; i < 16; i++) received[i] = 0xFF;
    transaction_crc = crc; transaction_active = 1;
}

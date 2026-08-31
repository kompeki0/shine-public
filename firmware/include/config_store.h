#ifndef SHINE_PROGRAMMABLE_CONFIG_STORE_H
#define SHINE_PROGRAMMABLE_CONFIG_STORE_H
#include <stdint.h>
#include "fw_config.h"

#define CONFIG_STATE_VALID    0
#define CONFIG_STATE_DEFAULTS 1
#define CONFIG_STATE_SAFE     2
#define CONFIG_STATE_MIGRATED 3

typedef struct { uint8_t modifiers; uint8_t usage; } action_t;
typedef struct { uint8_t modifiers; uint8_t usage; uint8_t delay_10ms; } macro_step_t;

void config_store_init(uint8_t safe_start);
uint8_t config_validate(const uint8_t *bytes);
uint16_t config_crc16(const uint8_t *bytes, uint8_t length);
uint8_t config_state(void);
uint8_t config_generation(void);
uint16_t config_crc(void);
uint8_t config_debounce_ms(void);
uint8_t config_macro_press_ms(void);
uint8_t config_shine_enabled(void);
uint8_t config_shine_host_profile(void);
void config_set_session_host_profile(uint8_t profile);
uint8_t config_save_host_profile(uint8_t profile);
uint8_t config_toggle_shine_enabled(void);
void config_read_range(uint8_t offset, uint8_t length, uint8_t *dest);
void config_action_get(uint8_t layer, uint8_t key, uint8_t *modifiers, uint8_t *usage);
void config_macro_step_get(uint8_t macro_id, uint8_t step, uint8_t *modifiers, uint8_t *usage, uint8_t *delay_10ms);

uint8_t config_begin_write(uint8_t length, uint16_t expected_crc);
uint8_t config_write_chunk(uint8_t offset, const uint8_t *data, uint8_t length);
uint8_t config_staging_complete(void);
uint8_t config_staging_valid(uint16_t expected_crc);
uint8_t config_commit_staging(void);
void config_abort_write(void);
uint8_t config_write_active(void);
void config_stage_factory_reset(void);
#endif

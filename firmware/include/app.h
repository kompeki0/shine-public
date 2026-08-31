#ifndef SHINE_PROGRAMMABLE_APP_H
#define SHINE_PROGRAMMABLE_APP_H
#include <stdint.h>
void app_init(void);
void app_lifecycle_reset(void);
void app_tick(uint16_t keys);
void app_task(void);
void app_prepare_config_apply(void);
void app_finish_config_apply(void);
uint8_t app_release_complete(void);
#endif

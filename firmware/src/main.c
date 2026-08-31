#include <stdint.h>
#include "app.h"
#include "board.h"
#include "config_store.h"
#include "fw_config.h"
#include "keyscan.h"
#include "protocol.h"
#include "usb_device.h"

void timer2_interrupt(void) __interrupt (5);
void usb_interrupt(void) __interrupt (8);

static uint16_t stable_boot_keys(void) {
    uint16_t candidate=board_read_keys(),current;uint8_t stable=0;
    while(stable<25){if(!board_take_tick())continue;current=board_read_keys();if(current==candidate)stable++;else{candidate=current;stable=0;}}
    return candidate;
}

static uint8_t detect_safe_start(uint16_t keys) {
    uint16_t elapsed=0;
    if(keys!=(KEY_MASK_K1|KEY_MASK_K9))return 0;
    while(elapsed<SAFE_START_HOLD_MS){if(!board_take_tick())continue;if(board_read_keys()!=(KEY_MASK_K1|KEY_MASK_K9))return 0;elapsed++;}
    return 1;
}

static void wait_release(void) {
    uint8_t stable=0;while(stable<5){if(!board_take_tick())continue;if(board_read_keys()==0)stable++;else stable=0;}
}

static uint8_t resolve_boot_profile(uint16_t keys, uint8_t *selected, uint8_t *save) {
    uint16_t selectors = keys & (KEY_MASK_K7 | KEY_MASK_K8 | KEY_MASK_K9);
    uint16_t allowed = selectors | (keys & KEY_MASK_K6);
    uint8_t count = 0, profile = SHINE_PROFILE_WIN_JIS;
    *selected = 0; *save = 0;
    if(keys & (uint16_t)~allowed) { *selected = 1; return SHINE_PROFILE_WIN_JIS; }
    if(selectors & KEY_MASK_K7) { profile = SHINE_PROFILE_WIN_JIS; count++; }
    if(selectors & KEY_MASK_K8) { profile = SHINE_PROFILE_WIN_US; count++; }
    if(selectors & KEY_MASK_K9) { profile = SHINE_PROFILE_MAC; count++; }
    if(!count) return SHINE_PROFILE_WIN_JIS;
    *selected = 1;
    if(count != 1) return SHINE_PROFILE_WIN_JIS;
    *save = (keys & KEY_MASK_K6) != 0;
    return profile;
}

void main(void) {
    uint8_t safe,selected,save,profile;uint16_t keys;
    board_init();keys=stable_boot_keys();safe=detect_safe_start(keys);wait_release();
    config_store_init(safe);
    if(!safe) {
        profile=resolve_boot_profile(keys,&selected,&save);
        if(selected) { config_set_session_host_profile(profile); if(save) (void)config_save_host_profile(profile); }
    }
    keyscan_init(config_debounce_ms());app_init();protocol_init();usb_device_init();
    for(;;){
        if(usb_take_lifecycle_event()){app_lifecycle_reset();protocol_lifecycle_reset();}
        while(board_take_tick()){
            keys=keyscan_tick(board_read_keys());app_tick(keys);protocol_tick();usb_tick();
        }
        app_task();protocol_task();
    }
}

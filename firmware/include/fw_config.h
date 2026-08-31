#ifndef SHINE_PROGRAMMABLE_FW_CONFIG_H
#define SHINE_PROGRAMMABLE_FW_CONFIG_H

#include <stdint.h>

#ifndef F_CPU
#define F_CPU 24000000UL
#endif
#if F_CPU != 24000000UL
#error "Only the verified CH552 internal 24 MHz clock is supported"
#endif
#ifndef USB_VID
#error "USB_VID must be supplied by build.py"
#endif
#ifndef USB_PID
#error "USB_PID must be supplied by build.py"
#endif
#ifndef BUILD_PROTOTYPE
#define BUILD_PROTOTYPE 0
#endif
#ifndef ENABLE_DIAGNOSTICS
#define ENABLE_DIAGNOSTICS 0
#endif
#if BUILD_PROTOTYPE
#if (USB_VID != 0x1209) || (USB_PID != 0x0001)
#error "Prototype builds use the documented private-bench identity"
#endif
#else
#if (USB_VID == 0x1209) && (USB_PID == 0x0001)
#error "Production builds must use an authorized VID/PID"
#endif
#endif

#define USB_BCD_DEVICE       0x0240
#define USB_EP0_SIZE         8
#define KEYBOARD_REPORT_SIZE 8
#define VENDOR_REPORT_SIZE   32
#define KEY_COUNT            9
#define LAYER_COUNT          3
#define MACRO_COUNT          4
#define MACRO_STEPS          4
#define CONFIG_SIZE          128
#define CONFIG_SCHEMA        3
#define SAFE_START_HOLD_MS   2000
#define MODE_TOGGLE_HOLD_MS  3000
#define TAP_HOLD_DEFAULT_MS  200
#define TAP_PULSE_MS         20

#define SHINE_FLAG_ENABLED       0x01
#define SHINE_PROFILE_WIN_JIS    0
#define SHINE_PROFILE_WIN_US     1
#define SHINE_PROFILE_MAC        2
#define SHINE_PROFILE_COUNT      3
#define SHINE_LONG_PRESS_MS      1000
#define SHINE_KEY_DOWN_MS        30
#define SHINE_KEY_GAP_MS         30
#define SHINE_CYCLE_GAP_MS       120

#define ACTION_MT_LCTRL      0xE0
#define ACTION_MT_RGUI       0xE7
#define ACTION_NOOP          0xE8
#define ACTION_TRANSPARENT   0xE9
#define ACTION_MO1           0xEA
#define ACTION_MO2           0xEB
#define ACTION_TG1           0xEC
#define ACTION_TG2           0xED
#define ACTION_LT1           0xEE
#define ACTION_LT2           0xEF
#define ACTION_MACRO0        0xF0
#define ACTION_MACRO3        0xF3

#define KEY_MASK_K1          0x001
#define KEY_MASK_K6          0x020
#define KEY_MASK_K7          0x040
#define KEY_MASK_K8          0x080
#define KEY_MASK_K9          0x100
#define KEY_MASK_MODE_TOGGLE (KEY_MASK_K7 | KEY_MASK_K8 | KEY_MASK_K9)
#define KEY_MASK_ALL         0x1FF

#endif

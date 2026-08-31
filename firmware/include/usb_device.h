#ifndef SHINE_PROGRAMMABLE_USB_DEVICE_H
#define SHINE_PROGRAMMABLE_USB_DEVICE_H
#include <stdint.h>
void usb_device_init(void);
void usb_device_detach(void);
uint8_t usb_is_configured(void);
uint8_t usb_take_lifecycle_event(void);
uint8_t usb_keyboard_send(const uint8_t *report);
uint8_t usb_vendor_take_request(uint8_t *report);
uint8_t usb_vendor_send_response(const uint8_t *report);
uint8_t usb_vendor_response_idle(void);
void usb_keyboard_debug(uint8_t *debug19);
void usb_tick(void);
#endif

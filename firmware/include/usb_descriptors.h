#ifndef SHINE_PROGRAMMABLE_USB_DESCRIPTORS_H
#define SHINE_PROGRAMMABLE_USB_DESCRIPTORS_H
#include <stdint.h>
const __code uint8_t *usb_descriptor_get(uint8_t type, uint8_t index, uint8_t interface_number, uint16_t *length);
#endif

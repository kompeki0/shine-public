#include "usb_descriptors.h"
#include "fw_config.h"

#define DESC_DEVICE 0x01
#define DESC_CONFIG 0x02
#define DESC_STRING 0x03
#define DESC_HID    0x21
#define DESC_REPORT 0x22

#include "usb_identity.inc"

static const __code uint8_t device_descriptor[] = {
    18,DESC_DEVICE,0x00,0x02, 0,0,0,USB_EP0_SIZE,
    USB_VID & 0xFF,USB_VID >> 8,USB_PID & 0xFF,USB_PID >> 8,
    USB_BCD_DEVICE & 0xFF,USB_BCD_DEVICE >> 8,1,2,0,1
};

static const __code uint8_t keyboard_report[] = {
    0x05,0x01,0x09,0x06,0xA1,0x01,0x05,0x07,0x19,0xE0,0x29,0xE7,
    0x15,0x00,0x25,0x01,0x75,0x01,0x95,0x08,0x81,0x02,
    0x95,0x01,0x75,0x08,0x81,0x01,
    0x95,0x05,0x75,0x01,0x05,0x08,0x19,0x01,0x29,0x05,0x91,0x02,
    0x95,0x01,0x75,0x03,0x91,0x01,
    0x95,0x06,0x75,0x08,0x15,0x00,0x26,0xDF,0x00,0x05,0x07,0x19,0x00,0x2A,0xDF,0x00,0x81,0x00,0xC0
};

static const __code uint8_t vendor_report[] = {
    0x06,0x60,0xFF, 0x09,0x61, 0xA1,0x01,
    0x15,0x00, 0x26,0xFF,0x00, 0x75,0x08, 0x95,VENDOR_REPORT_SIZE,
    0x09,0x62, 0x91,0x02,
    0x09,0x63, 0x81,0x02,
    0xC0
};

static const __code uint8_t configuration_descriptor[] = {
    9,DESC_CONFIG,66,0,2,1,0,0x80,25,
    9,0x04,0,0,1,0x03,0x01,0x01,0,
    9,DESC_HID,0x11,0x01,0,1,DESC_REPORT,sizeof(keyboard_report),0,
    7,0x05,0x81,0x03,KEYBOARD_REPORT_SIZE,0,1,
    9,0x04,1,0,2,0x03,0x00,0x00,0,
    9,DESC_HID,0x11,0x01,0,1,DESC_REPORT,sizeof(vendor_report),0,
    7,0x05,0x02,0x03,VENDOR_REPORT_SIZE,0,1,
    7,0x05,0x82,0x03,VENDOR_REPORT_SIZE,0,1
};

static const __code uint8_t language_string[] = {4,DESC_STRING,0x09,0x04};
static const __code uint8_t manufacturer_string[] = {
    USB_MANUFACTURER_STRING_DESCRIPTOR
};
static const __code uint8_t product_string[] = {
    USB_PRODUCT_STRING_DESCRIPTOR
};

const __code uint8_t *usb_descriptor_get(uint8_t type, uint8_t index, uint8_t interface_number, uint16_t *length) {
    if(type == DESC_DEVICE) { *length = sizeof(device_descriptor); return device_descriptor; }
    if(type == DESC_CONFIG) { *length = sizeof(configuration_descriptor); return configuration_descriptor; }
    if(type == DESC_HID) {
        *length = 9; return configuration_descriptor + (interface_number ? 43 : 18);
    }
    if(type == DESC_REPORT) {
        if(interface_number == 0) { *length = sizeof(keyboard_report); return keyboard_report; }
        if(interface_number == 1) { *length = sizeof(vendor_report); return vendor_report; }
    }
    if(type == DESC_STRING) {
        if(index == 0) { *length = sizeof(language_string); return language_string; }
        if(index == 1) { *length = sizeof(manufacturer_string); return manufacturer_string; }
        if(index == 2) { *length = sizeof(product_string); return product_string; }
    }
    *length = 0; return 0;
}

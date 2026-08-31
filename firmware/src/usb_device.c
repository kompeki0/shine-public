#include "usb_device.h"
#include "usb_descriptors.h"
#include "ch552.h"
#include "fw_config.h"

#define REQ_TYPE_MASK 0x60
#define REQ_STANDARD  0x00
#define REQ_CLASS     0x20
#define REQ_RECIP_MASK 0x1F
#define REQ_RECIP_ENDPOINT 0x02
#define GET_STATUS 0x00
#define CLEAR_FEATURE 0x01
#define SET_ADDRESS 0x05
#define GET_DESCRIPTOR 0x06
#define GET_CONFIGURATION 0x08
#define SET_CONFIGURATION 0x09
#define GET_INTERFACE 0x0A
#define SET_INTERFACE 0x0B
#define HID_GET_REPORT 0x01
#define HID_GET_IDLE 0x02
#define HID_GET_PROTOCOL 0x03
#define HID_SET_REPORT 0x09
#define HID_SET_IDLE 0x0A
#define HID_SET_PROTOCOL 0x0B

/* Use complete 64-byte hardware regions so endpoint DMA can never alias. */
__xdata __at (0x0000) static volatile uint8_t ep0_buffer[64];
__xdata __at (0x0040) static volatile uint8_t ep1_buffer[64];
/* CH552 bidirectional endpoint layout uses OUT at DMA base and IN at base+64. */
__xdata __at (0x0080) static volatile uint8_t ep2_buffer[128];

static volatile __data uint8_t configured, keyboard_busy, vendor_tx_busy;
static volatile __data uint8_t vendor_rx_pending, lifecycle_event;
static __data uint8_t pending_address, setup_request, setup_type, setup_interface;
static __data uint8_t control_out_led, hid_idle, hid_protocol, keyboard_leds;
static __data uint16_t idle_elapsed, ep0_remaining;
static const __code uint8_t *ep0_source;
static __xdata uint8_t last_keyboard[KEYBOARD_REPORT_SIZE];
static __xdata uint8_t vendor_rx[VENDOR_REPORT_SIZE];

static uint16_t w_length(void) { return (uint16_t)ep0_buffer[6] | ((uint16_t)ep0_buffer[7] << 8); }
static void ep0_copy(uint8_t n) { uint8_t i; for(i = 0; i < n; i++) ep0_buffer[i] = *ep0_source++; }
static void ep0_ready(uint8_t n) { UEP0_T_LEN=n; UEP0_CTRL=bUEP_R_TOG|bUEP_T_TOG|UEP_R_RES_ACK|UEP_T_RES_ACK; }
static void reply_bytes(uint8_t n) { if(w_length()<n)n=(uint8_t)w_length(); ep0_remaining=0; ep0_ready(n); }
static void reply_code(const __code uint8_t *s,uint16_t n) {
    uint8_t p; if(w_length()<n)n=w_length(); ep0_source=s; p=n>USB_EP0_SIZE?USB_EP0_SIZE:(uint8_t)n;
    ep0_copy(p); ep0_remaining=n-p; ep0_ready(p);
}
static void status_in(void) { ep0_remaining=0; ep0_ready(0); }
static void stall(void) { setup_request=0xFF; UEP0_T_LEN=0; UEP0_CTRL=bUEP_R_TOG|bUEP_T_TOG|UEP_R_RES_STALL|UEP_T_RES_STALL; }

static void endpoint_reset(void) {
    UEP0_DMA_L=(uint16_t)ep0_buffer&0xFF; UEP0_DMA_H=(uint16_t)ep0_buffer>>8;
    UEP1_DMA_L=(uint16_t)ep1_buffer&0xFF; UEP1_DMA_H=(uint16_t)ep1_buffer>>8;
    UEP2_DMA_L=(uint16_t)ep2_buffer&0xFF; UEP2_DMA_H=(uint16_t)ep2_buffer>>8;
    UEP4_1_MOD=bUEP1_TX_EN; UEP2_3_MOD=bUEP2_RX_EN|bUEP2_TX_EN;
    UEP0_CTRL=UEP_R_RES_ACK|UEP_T_RES_NAK; UEP0_T_LEN=0;
    UEP1_CTRL=bUEP_AUTO_TOG|UEP_T_RES_NAK; UEP1_T_LEN=0;
    UEP2_CTRL=bUEP_AUTO_TOG|UEP_R_RES_ACK|UEP_T_RES_NAK; UEP2_T_LEN=0;
    configured=0; keyboard_busy=0; vendor_tx_busy=0; vendor_rx_pending=0;
    hid_idle=0; idle_elapsed=0; hid_protocol=1; control_out_led=0;
}

static void handle_standard(void) {
    const __code uint8_t *d; uint16_t n; uint8_t type;
    switch(setup_request) {
    case GET_DESCRIPTOR:
        type=ep0_buffer[3]; d=usb_descriptor_get(type,ep0_buffer[2],setup_interface,&n);
        if(!d){stall();return;} reply_code(d,n);return;
    case SET_ADDRESS: pending_address=ep0_buffer[2]&0x7F;status_in();return;
    case GET_CONFIGURATION: ep0_buffer[0]=configured?1:0;reply_bytes(1);return;
    case SET_CONFIGURATION:
        if(ep0_buffer[2]>1){stall();return;} configured=ep0_buffer[2]==1;lifecycle_event=1;status_in();return;
    case GET_INTERFACE: if(setup_interface>1){stall();return;}ep0_buffer[0]=0;reply_bytes(1);return;
    case SET_INTERFACE: if(ep0_buffer[2]||setup_interface>1){stall();return;}status_in();return;
    case GET_STATUS: ep0_buffer[0]=0;ep0_buffer[1]=0;reply_bytes(2);return;
    case CLEAR_FEATURE:
        if((setup_type&REQ_RECIP_MASK)==REQ_RECIP_ENDPOINT && ep0_buffer[2]==0) {
            if(ep0_buffer[4]==0x81){UEP1_CTRL=bUEP_AUTO_TOG|UEP_T_RES_NAK;keyboard_busy=0;status_in();return;}
            if(ep0_buffer[4]==0x82){UEP2_CTRL=bUEP_AUTO_TOG|UEP_R_RES_ACK|UEP_T_RES_NAK;vendor_tx_busy=0;status_in();return;}
            if(ep0_buffer[4]==0x02){UEP2_CTRL=bUEP_AUTO_TOG|UEP_R_RES_ACK|UEP_T_RES_NAK;vendor_rx_pending=0;status_in();return;}
        }
    }
    stall();
}

static void handle_class(void) {
    uint8_t i;
    if(setup_interface != 0) { stall(); return; }
    switch(setup_request) {
    case HID_GET_REPORT: for(i=0;i<8;i++)ep0_buffer[i]=last_keyboard[i];reply_bytes(8);return;
    case HID_GET_IDLE: ep0_buffer[0]=hid_idle;reply_bytes(1);return;
    case HID_GET_PROTOCOL: ep0_buffer[0]=hid_protocol;reply_bytes(1);return;
    case HID_SET_IDLE: hid_idle=ep0_buffer[3];idle_elapsed=0;status_in();return;
    case HID_SET_PROTOCOL: hid_protocol=ep0_buffer[2]?1:0;status_in();return;
    case HID_SET_REPORT:
        if(w_length()==1){control_out_led=1;UEP0_T_LEN=0;UEP0_CTRL=bUEP_R_TOG|bUEP_T_TOG|UEP_R_RES_ACK|UEP_T_RES_NAK;return;}
    }
    stall();
}

static void setup(void) {
    setup_type=ep0_buffer[0];setup_request=ep0_buffer[1];setup_interface=ep0_buffer[4];
    control_out_led=0;pending_address=0;
    if((setup_type&REQ_TYPE_MASK)==REQ_STANDARD)handle_standard();
    else if((setup_type&REQ_TYPE_MASK)==REQ_CLASS)handle_class();else stall();
}

static void ep0_in(void) {
    uint8_t p;
    if(setup_request==SET_ADDRESS){USB_DEV_AD=(USB_DEV_AD&bUDA_GP_BIT)|pending_address;setup_request=0;}
    if(ep0_remaining){p=ep0_remaining>USB_EP0_SIZE?USB_EP0_SIZE:(uint8_t)ep0_remaining;ep0_copy(p);ep0_remaining-=p;UEP0_T_LEN=p;UEP0_CTRL^=bUEP_T_TOG;}
    else{UEP0_T_LEN=0;UEP0_CTRL=bUEP_R_TOG|UEP_R_RES_ACK|UEP_T_RES_NAK;}
}

static void ep0_out(void) {
    if(control_out_led){if(USB_RX_LEN==1)keyboard_leds=ep0_buffer[0];control_out_led=0;status_in();}
    else UEP0_CTRL=bUEP_T_TOG|UEP_R_RES_ACK|UEP_T_RES_ACK;
}

void usb_device_init(void) {
    uint8_t i;for(i=0;i<8;i++)last_keyboard[i]=0;
    keyboard_leds=0;lifecycle_event=0;endpoint_reset();USB_DEV_AD=0;
    USB_CTRL=bUC_DEV_PU_EN|bUC_INT_BUSY|bUC_DMA_EN;UDEV_CTRL=bUD_PD_DIS|bUD_PORT_EN;
    USB_INT_FG=0x1F;USB_INT_EN=bUIE_SUSPEND|bUIE_TRANSFER|bUIE_BUS_RST;IE_USB=1;EA=1;
}
void usb_device_detach(void) {
    /* Give the host a real disconnect before the ROM bootloader re-enumerates. */
    IE_USB=0;USB_INT_EN=0;
    USB_CTRL=bUC_RESET_SIE|bUC_CLR_ALL;UDEV_CTRL=bUD_PD_DIS;
    configured=0;keyboard_busy=0;vendor_tx_busy=0;vendor_rx_pending=0;lifecycle_event=0;
}
uint8_t usb_is_configured(void){return configured;}
uint8_t usb_keyboard_send(const uint8_t *r){uint8_t i;if(!configured||keyboard_busy)return 0;EA=0;if(!configured||keyboard_busy){EA=1;return 0;}for(i=0;i<8;i++){ep1_buffer[i]=r[i];last_keyboard[i]=r[i];}keyboard_busy=1;idle_elapsed=0;UEP1_T_LEN=8;UEP1_CTRL=(UEP1_CTRL&~MASK_UEP_T_RES)|UEP_T_RES_ACK;EA=1;return 1;}
uint8_t usb_vendor_take_request(uint8_t *r){uint8_t i;if(!vendor_rx_pending)return 0;EA=0;for(i=0;i<32;i++)r[i]=vendor_rx[i];EA=1;return 1;}
uint8_t usb_vendor_send_response(const uint8_t *r){uint8_t i;if(!configured||vendor_tx_busy)return 0;EA=0;if(!configured||vendor_tx_busy){EA=1;return 0;}for(i=0;i<32;i++)ep2_buffer[64+i]=r[i];vendor_tx_busy=1;vendor_rx_pending=0;UEP2_T_LEN=32;UEP2_CTRL=(UEP2_CTRL&~MASK_UEP_T_RES)|UEP_T_RES_ACK;EA=1;return 1;}
uint8_t usb_vendor_response_idle(void){return !vendor_tx_busy;}
#if ENABLE_DIAGNOSTICS
void usb_keyboard_debug(uint8_t *d){uint8_t i;EA=0;for(i=0;i<8;i++)d[i]=last_keyboard[i];for(i=0;i<8;i++)d[8+i]=ep1_buffer[i];d[16]=UEP1_CTRL;d[17]=UEP1_T_LEN;d[18]=keyboard_busy;EA=1;}
#endif
uint8_t usb_take_lifecycle_event(void){uint8_t e;EA=0;e=lifecycle_event;lifecycle_event=0;EA=1;return e;}
void usb_tick(void){uint16_t interval;if(!configured||!hid_idle)return;interval=(uint16_t)hid_idle*4;if(idle_elapsed<interval)idle_elapsed++;if(idle_elapsed>=interval&&!keyboard_busy)usb_keyboard_send(last_keyboard);}

void usb_interrupt(void) __interrupt (INT_NO_USB) {
    uint8_t endpoint,token,i;
    if(UIF_TRANSFER){endpoint=USB_INT_ST&MASK_UIS_ENDP;token=USB_INT_ST&MASK_UIS_TOKEN;
        if(endpoint==0){if(token==UIS_TOKEN_SETUP)setup();else if(token==UIS_TOKEN_IN)ep0_in();else if(token==UIS_TOKEN_OUT)ep0_out();}
        else if(endpoint==1&&token==UIS_TOKEN_IN){UEP1_CTRL=(UEP1_CTRL&~MASK_UEP_T_RES)|UEP_T_RES_NAK;keyboard_busy=0;}
        else if(endpoint==2&&token==UIS_TOKEN_OUT){if(!vendor_rx_pending&&USB_RX_LEN==32){for(i=0;i<32;i++)vendor_rx[i]=ep2_buffer[i];vendor_rx_pending=1;UEP2_CTRL=(UEP2_CTRL&~MASK_UEP_R_RES)|UEP_R_RES_NAK;}}
        else if(endpoint==2&&token==UIS_TOKEN_IN){UEP2_CTRL=(UEP2_CTRL&~MASK_UEP_T_RES)|UEP_T_RES_NAK;vendor_tx_busy=0;UEP2_CTRL=(UEP2_CTRL&~MASK_UEP_R_RES)|UEP_R_RES_ACK;}
        UIF_TRANSFER=0;
    }
    if(UIF_SUSPEND){lifecycle_event=1;UIF_SUSPEND=0;}
    if(UIF_BUS_RST){endpoint_reset();USB_DEV_AD=0;lifecycle_event=1;USB_INT_FG=0x1F;}
}

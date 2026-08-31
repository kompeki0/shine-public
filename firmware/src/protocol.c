#include "protocol.h"
#include "app.h"
#include "board.h"
#include "ch552.h"
#include "config_store.h"
#if ENABLE_DIAGNOSTICS
#include "keyboard.h"
#include "keymap.h"
#include "keyscan.h"
#include "macro.h"
#endif
#include "usb_device.h"

#define CMD_GET_INFO 0x01
#define CMD_READ_CONFIG 0x02
#define CMD_GET_STATUS 0x03
#define CMD_GET_KEY_DEBUG 0x04
#define CMD_BEGIN_WRITE 0x10
#define CMD_WRITE_CHUNK 0x11
#define CMD_COMMIT_WRITE 0x12
#define CMD_ABORT_WRITE 0x13
#define CMD_RESET_ARM 0x20
#define CMD_RESET_CONFIRM 0x21
#define CMD_BOOT_ARM 0x22
#define CMD_BOOT_CONFIRM 0x23
#define OK 0x00
#define ERR_CRC 0x01
#define ERR_LENGTH 0x02
#define ERR_COMMAND 0x03
#define ERR_RANGE 0x04
#define ERR_STATE 0x05
#define ERR_SCHEMA 0x06
#define ERR_CONFIG 0x07
#define ERR_FLASH 0x08
#define ERR_BUSY 0x09
#define ERR_TOKEN 0x0A
#define ERR_TIMEOUT 0x0B

static __xdata uint8_t request[32];
static __xdata uint8_t response[32];
static __data uint8_t response_ready;
static __data uint8_t pending_commit;
static __data uint8_t pending_boot;
static __data uint8_t pending_command;
static __data uint8_t pending_sequence;
static __data uint16_t pending_crc;
static __data uint32_t last_write_activity;
static __data uint32_t reset_token;
static __data uint32_t reset_expiry;
static __data uint8_t armed_command;
static __data uint8_t session;

static void enter_rom_bootloader(void) {
    EA=0;
    __asm
        ljmp 0x3800
    __endasm;
}

static uint16_t crc16_30(const uint8_t *b) { return config_crc16(b,30); }
static uint16_t get16(const uint8_t *b) { return (uint16_t)b[0] | ((uint16_t)b[1]<<8); }
static void put16(uint8_t *b,uint16_t v){b[0]=v&0xFF;b[1]=v>>8;}
static void put32(uint8_t *b,uint32_t v){b[0]=v;b[1]=v>>8;b[2]=v>>16;b[3]=v>>24;}
static uint32_t get32(const uint8_t *b){return (uint32_t)b[0]|((uint32_t)b[1]<<8)|((uint32_t)b[2]<<16)|((uint32_t)b[3]<<24);}

static void make_response(uint8_t command,uint8_t sequence,uint8_t status,const uint8_t *payload,uint8_t length) {
    uint8_t i; uint16_t crc;
    for(i=0;i<32;i++)response[i]=0;
    response[0]=command|0x80;response[1]=sequence;response[2]=length;response[3]=status;
    for(i=0;i<length;i++)response[4+i]=payload[i];
    crc=crc16_30(response);put16(response+30,crc);response_ready=1;
}

static uint8_t frame_status(void) {
    uint8_t i,length=request[2];uint16_t stored=get16(request+30);
    if(stored!=crc16_30(request))return ERR_CRC;
    if(length>26||request[3])return ERR_LENGTH;
    for(i=4+length;i<30;i++)if(request[i])return ERR_LENGTH;
    return OK;
}

static void process_request(void) {
    uint8_t command=request[0],seq=request[1],length=request[2],status;
    uint8_t payload[26]; uint16_t crc;
#if ENABLE_DIAGNOSTICS
    uint8_t key;uint16_t held;
#endif
    status=frame_status();if(status){make_response(command,seq,status,0,0);return;}
    switch(command) {
    case CMD_GET_INFO:
        if(length){make_response(command,seq,ERR_LENGTH,0,0);return;}
        payload[0]=1;payload[1]=0;payload[2]=2;payload[3]=4;payload[4]=0;
        payload[5]=CONFIG_SCHEMA;payload[6]=128;payload[7]=0;payload[8]=9;payload[9]=3;payload[10]=4;payload[11]=4;
        payload[12]=25;payload[13]=0x1F|(ENABLE_DIAGNOSTICS?0x20:0);payload[14]=0;payload[15]=config_generation();payload[16]=config_state();
        make_response(command,seq,OK,payload,17);return;
    case CMD_READ_CONFIG:
        if(length!=2){make_response(command,seq,ERR_LENGTH,0,0);return;}
        if(!request[5]||request[5]>26||(uint16_t)request[4]+request[5]>128){make_response(command,seq,ERR_RANGE,0,0);return;}
        config_read_range(request[4],request[5],payload);make_response(command,seq,OK,payload,request[5]);return;
#if ENABLE_DIAGNOSTICS
    case CMD_GET_STATUS:
        if(length){make_response(command,seq,ERR_LENGTH,0,0);return;}
        payload[0]=keymap_active_layer();payload[1]=config_state();payload[2]=macro_busy();payload[3]=config_write_active();payload[4]=config_generation();
        put16(payload+5,config_crc());usb_keyboard_debug(payload+7);make_response(command,seq,OK,payload,26);return;
    case CMD_GET_KEY_DEBUG:
        if(length){make_response(command,seq,ERR_LENGTH,0,0);return;}
        put16(payload,board_read_keys());
        put16(payload+2,keyscan_state());
        held=keymap_held_mask();put16(payload+4,held);
        board_debug_ports(payload+6,payload+7);
        keyscan_debug(payload+9,payload+8);
        payload[18]=keymap_active_layer();
        payload[19]=keyboard_release_pending();
        for(key=0;key<KEY_COUNT&&!(held&((uint16_t)1<<key));key++);
        payload[20]=key<KEY_COUNT?key:0xFF;
        if(key<KEY_COUNT){payload[21]=keymap_held_modifiers(key);payload[22]=keymap_held_usage(key);config_action_get(payload[18],key,payload+23,payload+24);}
        else{payload[21]=0;payload[22]=0;payload[23]=0;payload[24]=0;}
        payload[25]=usb_is_configured();
        make_response(command,seq,OK,payload,26);return;
#endif
    case CMD_BEGIN_WRITE:
        if(length!=3){make_response(command,seq,ERR_LENGTH,0,0);return;}
        if(request[4]!=128){make_response(command,seq,ERR_RANGE,0,0);return;}
        if(!config_begin_write(request[4],get16(request+5))){make_response(command,seq,ERR_STATE,0,0);return;}
        last_write_activity=board_millis();make_response(command,seq,OK,0,0);return;
    case CMD_WRITE_CHUNK:
        if(length<2||length>26){make_response(command,seq,ERR_LENGTH,0,0);return;}
        if(!config_write_active()){make_response(command,seq,ERR_STATE,0,0);return;}
        if(!config_write_chunk(request[4],request+5,length-1)){make_response(command,seq,ERR_STATE,0,0);return;}
        last_write_activity=board_millis();payload[0]=request[4];payload[1]=length-1;make_response(command,seq,OK,payload,2);return;
    case CMD_COMMIT_WRITE:
        if(length!=2){make_response(command,seq,ERR_LENGTH,0,0);return;}
        crc=get16(request+4);
        if(!config_write_active()) {
            if(config_state()==CONFIG_STATE_VALID&&config_crc()==crc){payload[0]=config_generation();put16(payload+1,config_crc());make_response(command,seq,OK,payload,3);return;}
            make_response(command,seq,ERR_STATE,0,0);return;
        }
        if(!config_staging_complete()){make_response(command,seq,ERR_STATE,0,0);return;}
        if(!config_staging_valid(crc)){make_response(command,seq,ERR_CONFIG,0,0);return;}
        pending_commit=1;pending_command=command;pending_sequence=seq;pending_crc=crc;app_prepare_config_apply();return;
    case CMD_ABORT_WRITE:
        if(length){make_response(command,seq,ERR_LENGTH,0,0);return;}config_abort_write();make_response(command,seq,OK,0,0);return;
    case CMD_RESET_ARM:
        if(length){make_response(command,seq,ERR_LENGTH,0,0);return;}
        reset_token=(board_millis()^((uint32_t)config_crc()<<8)^((uint32_t)session<<24)^0x53484E39UL)|1;
        reset_expiry=board_millis()+5000;armed_command=CMD_RESET_CONFIRM;put32(payload,reset_token);make_response(command,seq,OK,payload,4);return;
    case CMD_RESET_CONFIRM:
        if(length!=4){make_response(command,seq,ERR_LENGTH,0,0);return;}
        if(armed_command!=command||!reset_token||board_millis()>reset_expiry||get32(request+4)!=reset_token){reset_token=0;armed_command=0;make_response(command,seq,ERR_TOKEN,0,0);return;}
        reset_token=0;armed_command=0;config_stage_factory_reset();pending_commit=2;pending_command=command;pending_sequence=seq;pending_crc=config_crc();app_prepare_config_apply();return;
    case CMD_BOOT_ARM:
        if(length){make_response(command,seq,ERR_LENGTH,0,0);return;}
        if(config_write_active()){make_response(command,seq,ERR_BUSY,0,0);return;}
        reset_token=(board_millis()^((uint32_t)config_crc()<<8)^((uint32_t)session<<24)^0x424F4F54UL)|1;
        reset_expiry=board_millis()+5000;armed_command=CMD_BOOT_CONFIRM;put32(payload,reset_token);make_response(command,seq,OK,payload,4);return;
    case CMD_BOOT_CONFIRM:
        if(length!=4){make_response(command,seq,ERR_LENGTH,0,0);return;}
        if(armed_command!=command||!reset_token||board_millis()>reset_expiry||get32(request+4)!=reset_token){reset_token=0;armed_command=0;make_response(command,seq,ERR_TOKEN,0,0);return;}
        reset_token=0;armed_command=0;pending_boot=1;app_prepare_config_apply();make_response(command,seq,OK,0,0);return;
    default: make_response(command,seq,ERR_COMMAND,0,0);return;
    }
}

void protocol_init(void){response_ready=0;pending_commit=0;pending_boot=0;session=1;reset_token=0;armed_command=0;}
void protocol_lifecycle_reset(void){config_abort_write();response_ready=0;pending_commit=0;pending_boot=0;reset_token=0;armed_command=0;session++;}

void protocol_tick(void) {
    if(config_write_active()&&!pending_commit&&(uint32_t)(board_millis()-last_write_activity)>30000UL)config_abort_write();
}

void protocol_task(void) {
    uint8_t payload[3],ok;
    if(pending_commit&&app_release_complete()) {
        ok=config_commit_staging();
        if(ok){app_finish_config_apply();payload[0]=config_generation();put16(payload+1,config_crc());make_response(pending_command,pending_sequence,OK,payload,3);}
        else make_response(pending_command,pending_sequence,ERR_FLASH,0,0);
        pending_commit=0;
    }
    if(response_ready){if(usb_vendor_send_response(response))response_ready=0;return;}
    if(pending_boot) {
        if(pending_boot==1) {
            if(usb_vendor_response_idle()&&app_release_complete()) {
                usb_device_detach();last_write_activity=board_millis();pending_boot=2;
            }
        }
        else if((uint32_t)(board_millis()-last_write_activity)>=100UL)enter_rom_bootloader();
        return;
    }
    if(!pending_commit&&usb_vendor_take_request(request))process_request();
}

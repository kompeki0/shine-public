#include "board.h"
#include "ch552.h"
#include "fw_config.h"

static volatile __data uint8_t tick_pending;
static volatile __data uint32_t milliseconds;

void board_init(void) {
    const uint8_t p1_keys = 0xF3;
    const uint8_t p3_keys = 0x0B;
    SAFE_MOD = 0x55; SAFE_MOD = 0xAA;
    CLOCK_CFG = (CLOCK_CFG & (uint8_t)~MASK_SYS_CK_SEL) | bOSC_EN_INT | 0x06;
    SAFE_MOD = 0;
    P1 |= p1_keys; P1_MOD_OC |= p1_keys; P1_DIR_PU |= p1_keys;
    P3 |= p3_keys; P3_MOD_OC |= p3_keys; P3_DIR_PU |= p3_keys;
    T2CON = 0; T2MOD &= (uint8_t)~(bTMR_CLK | bT2_CLK);
    RCAP2H = 0xF8; RCAP2L = 0x30; TH2 = 0xF8; TL2 = 0x30;
    TF2 = 0; tick_pending = 0; milliseconds = 0;
    ET2 = 1; TR2 = 1; EA = 1;
}

uint16_t board_read_keys(void) {
    uint8_t p1 = (uint8_t)~P1, p3 = (uint8_t)~P3;
    uint16_t keys = 0;
    if(p1 & 0x01) keys |= 0x001;
    if(p1 & 0x02) keys |= 0x002;
    if(p1 & 0x10) keys |= 0x004;
    if(p1 & 0x20) keys |= 0x008;
    if(p1 & 0x40) keys |= 0x010;
    if(p1 & 0x80) keys |= 0x020;
    if(p3 & 0x02) keys |= 0x040;
    if(p3 & 0x01) keys |= 0x080;
    if(p3 & 0x08) keys |= 0x100;
    return keys;
}

#if ENABLE_DIAGNOSTICS
void board_debug_ports(uint8_t *p1, uint8_t *p3) {
    *p1 = P1;
    *p3 = P3;
}
#endif

uint8_t board_take_tick(void) {
    uint8_t available;
    EA = 0; available = tick_pending; if(available) tick_pending--; EA = 1;
    return available != 0;
}

uint32_t board_millis(void) {
    uint32_t value;
    EA = 0; value = milliseconds; EA = 1;
    return value;
}

void board_wait_ms(uint16_t ms) {
    while(ms) if(board_take_tick()) ms--;
}

void timer2_interrupt(void) __interrupt (INT_NO_TMR2) {
    TF2 = 0; milliseconds++;
    if(tick_pending != 0xFF) tick_pending++;
}

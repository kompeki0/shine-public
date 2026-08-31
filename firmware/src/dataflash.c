#include "dataflash.h"
#include "ch552.h"

uint8_t dataflash_read_byte(uint8_t offset) {
    ROM_ADDR_H = DATA_FLASH_ADDR_H;
    ROM_ADDR_L = offset << 1;
    ROM_CTRL = ROM_CMD_READ;
    return ROM_DATA_L;
}

uint8_t dataflash_write_byte(uint8_t offset, uint8_t value) {
    uint8_t address_ok, status;
    if(offset >= 128) return 0;
    if(dataflash_read_byte(offset) == value) return 1;
    E_DIS = 1;
    SAFE_MOD = 0x55; SAFE_MOD = 0xAA; GLOBAL_CFG |= bDATA_WE; SAFE_MOD = 0;
    ROM_ADDR_H = DATA_FLASH_ADDR_H; ROM_ADDR_L = offset << 1; ROM_DATA_L = value;
    address_ok = ROM_STATUS & bROM_ADDR_OK;
    if(address_ok) ROM_CTRL = ROM_CMD_WRITE;
    status = ROM_STATUS;
    SAFE_MOD = 0x55; SAFE_MOD = 0xAA; GLOBAL_CFG &= (uint8_t)~bDATA_WE; SAFE_MOD = 0;
    E_DIS = 0;
    return address_ok && !(status & bROM_CMD_ERR) && dataflash_read_byte(offset) == value;
}

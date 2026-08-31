#ifndef SHINE_PROGRAMMABLE_DATAFLASH_H
#define SHINE_PROGRAMMABLE_DATAFLASH_H
#include <stdint.h>
uint8_t dataflash_read_byte(uint8_t offset);
uint8_t dataflash_write_byte(uint8_t offset, uint8_t value);
#endif

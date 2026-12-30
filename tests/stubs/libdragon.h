#ifndef SAVE_TEST_LIBDRAGON_H
#define SAVE_TEST_LIBDRAGON_H
#include <stdint.h>
#include <stddef.h>
#define EEPROM_NONE 0
#define EEPROM_16K 2
#define TICKS_PER_SECOND 1000000
int eeprom_present(void);
void eeprom_read_bytes(uint8_t *,size_t,size_t);
uint8_t eeprom_write(uint8_t,const uint8_t *);
uint64_t get_ticks(void);
#define debugf(...) ((void)0)
#endif

#ifndef SAVE_IO_H
#define SAVE_IO_H
#include "save_format.h"
bool save_storage_init(SaveSnapshot *);
void save_storage_request(const SaveSnapshot *);
void save_storage_tick(void);
bool save_storage_available(void);
bool save_storage_busy(void);
#endif

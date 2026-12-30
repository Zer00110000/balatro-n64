#ifndef SAVE_FORMAT_H
#define SAVE_FORMAT_H
#include "core.h"
#include <stddef.h>
enum{SAVE_RECORD_SIZE=1024};
typedef struct{uint8_t language,hires,speed,audio;} Settings;
typedef struct{Game game;Progress progress;Settings settings;uint8_t stage,has_run;} SaveSnapshot;
uint32_t save_crc32(const uint8_t *,size_t);
size_t save_encode(uint8_t *,const SaveSnapshot *,uint32_t);
bool save_decode(const uint8_t *,SaveSnapshot *,uint32_t *);
#endif

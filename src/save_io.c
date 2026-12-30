#include <libdragon.h>
#include <string.h>
#include "save_io.h"
#ifdef BALATRO_LAB
bool save_storage_available(void){return false;}
bool save_storage_busy(void){return false;}
bool save_storage_init(SaveSnapshot *s){(void)s;return false;}
void save_storage_request(const SaveSnapshot *s){(void)s;}
void save_storage_tick(void){}
#else
static bool available,pending,writing;
static SaveSnapshot queued;
static uint8_t bytes[SAVE_RECORD_SIZE],previous[2][SAVE_RECORD_SIZE];
static uint32_t generation;static int active=-1,target,block,blocks;static uint64_t next;
bool save_storage_available(void){return available;}
bool save_storage_busy(void){return pending||writing;}
bool save_storage_init(SaveSnapshot *s){
    available=eeprom_present()==EEPROM_16K;
    if(!available){debugf("SAVE unavailable\n");return false;}
    bool found=false;
    for(int i=0;i<2;i++)eeprom_read_bytes(previous[i],i*SAVE_RECORD_SIZE,SAVE_RECORD_SIZE);
    /* Both old 256 B records live in the first half. Always migrate into the
     * other half before permitting an overwrite of a legacy game. */
    for(int i=0;i<3;i++){
        SaveSnapshot v;uint32_t gen;
        const uint8_t *src=i==2?previous[0]+256:previous[i];
        if(i==2&&(src[4]!=0||src[5]!=3))continue;
        if(save_decode(src,&v,&gen)&&(!found||(int32_t)(gen-generation)>0)){
            found=true;generation=gen;active=i==2?0:i;*s=v;
        }
    }
    debugf("SAVE loaded=%d generation=%lu stage=%d\n",found,(unsigned long)generation,found?s->stage:0);return found;
}
void save_storage_request(const SaveSnapshot *s){if(available){queued=*s;pending=true;}}
void save_storage_tick(void){
    if(!available)return;
    uint64_t now=get_ticks();
    if(!writing&&pending){
        pending=false;blocks=save_encode(bytes,&queued,generation+1)/8;
        if(active>=0&&!memcmp(bytes,previous[active],8)&&!memcmp(bytes+16,previous[active]+16,blocks*8-16))return;
        target=active==0?1:0;block=-1;writing=true;
    }
    if(!writing||now<next)return;
    while(block>0&&block<blocks&&!memcmp(previous[target]+block*8,bytes+block*8,8))block++;
    uint8_t empty[8]={0};
    int offset=block<0||block==blocks?0:block;
    const uint8_t *src=block<0?empty:bytes+offset*8;
    uint8_t status=eeprom_write(target*(SAVE_RECORD_SIZE/8)+offset,src);
    if(status){available=false;pending=writing=false;debugf("SAVE error %d\n",status);return;}
    memcpy(previous[target]+offset*8,src,8);
    next=get_ticks()+TICKS_PER_SECOND/125;
    if(block==blocks){writing=false;generation++;active=target;debugf("SAVE committed %lu\n",(unsigned long)generation);}
    else if(block<0)block=1;else block++;
}
#endif

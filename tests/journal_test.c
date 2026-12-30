/* Exercise the actual EEPROM writer, including every possible power cut. */
#include "../src/save_io.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t eeprom[2048];static uint64_t clock_us;static int writes,fail_after=-1;
int eeprom_present(void){return 2;}
void eeprom_read_bytes(uint8_t *dest,size_t address,size_t n){memcpy(dest,eeprom+address,n);}
uint8_t eeprom_write(uint8_t block,const uint8_t *src){
    if(fail_after==writes)return 1;
    memcpy(eeprom+block*8,src,8);writes++;return 0;
}
uint64_t get_ticks(void){return clock_us;}
/* Included once so a simulated reboot can reset the driver's private state. */
#include "../src/save_io.c"
static void reboot(void){
    available=pending=writing=false;generation=0;active=-1;next=0;
    memset(previous,0,sizeof(previous));writes=0;clock_us=0;fail_after=-1;
}
static void tick_all(void){
    for(int i=0;i<300;i++){clock_us+=8000;save_storage_tick();}
}
static void cut_test(uint8_t *source,SaveSnapshot *replacement,int previous_gen,int expected_target){
    SaveSnapshot s;
    memcpy(eeprom,source,2048);reboot();assert(save_storage_init(&s)&&generation==(uint32_t)previous_gen);
    int old=s.game.money,amount=replacement->game.money;
    assert(old!=amount);
    save_storage_request(replacement);tick_all();
    assert(!save_storage_busy()&&active==expected_target);
    int total=writes;
    assert(total>1&&total<=129);
    for(int cut=0;cut<=total;cut++){
        memcpy(eeprom,source,2048);reboot();assert(save_storage_init(&s));
        fail_after=cut;save_storage_request(replacement);tick_all();
        if(expected_target==1)assert(!memcmp(eeprom,source,1024));
        else assert(!memcmp(eeprom+1024,source+1024,1024));
        reboot();assert(save_storage_init(&s));
        assert(generation==(uint32_t)(previous_gen+(cut==total)));
        assert(s.game.money==(cut==total?amount:old));
        if(cut==total)assert(s.game.deck_n==replacement->game.deck_n);
    }
    printf("EEPROM generation %d -> %d: %d interruption boundaries passed.\n",previous_gen,previous_gen+1,total+1);
}
static void extra_cases(void){
    SaveSnapshot s,readback;uint8_t contents[2048];
    memset(contents,255,sizeof(contents));
    FILE *f=fopen("tests/v3.eep","rb");
    assert(f&&fread(contents,1,512,f)==512);fclose(f);
    memcpy(eeprom,contents,2048);reboot();assert(save_storage_init(&s)&&generation==78&&s.stage==13);
    s.game.money=671;cut_test(contents,&s,78,1);
    memcpy(contents,eeprom,2048);
    while(s.game.deck_n<CARD_CAP)assert(add_card(&s.game,(Card){44,GLASS,BLUE_SEAL,FOIL},false)>=0);
    s.game.money=456;cut_test(contents,&s,79,0);
    memcpy(contents,eeprom,2048);s.game.money=101;cut_test(contents,&s,80,1);
    /* A long write receives another save request before its header commits. */
    reboot();assert(save_storage_init(&readback));s.game.money=754;
    save_storage_request(&s);save_storage_tick();s.game.money=1092;save_storage_request(&s);tick_all();
    reboot();assert(save_storage_init(&readback)&&readback.game.money==1092&&generation==83);
}
int main(void){
    SaveSnapshot original={0},restored;
    game_new(&original.game,42);progress_new(&original.progress);
    original.settings=(Settings){0,1,0,1};original.game.shop.reroll=5;
    memset(eeprom,255,sizeof(eeprom));reboot();assert(!save_storage_init(&restored));
    save_storage_request(&original);
    for(int i=0;i<140;i++){clock_us+=8000;save_storage_tick();}
    assert(!save_storage_busy());int full_writes=writes;assert(full_writes>20&&full_writes<129);
    uint8_t initial[2048];memcpy(initial,eeprom,sizeof(initial));
    SaveSnapshot updated=original;updated.settings.language=14;updated.game.money=123;
    for(int cut=0;cut<=full_writes;cut++){
        memcpy(eeprom,initial,sizeof(eeprom));reboot();assert(save_storage_init(&restored));
        fail_after=cut;save_storage_request(&updated);
        for(int i=0;i<140;i++){clock_us+=8000;save_storage_tick();}
        reboot();assert(save_storage_init(&restored));
        assert(restored.game.money==(cut==full_writes?123:4));
        assert(restored.settings.language==(cut==full_writes?14:0));
    }
    memcpy(eeprom,initial,sizeof(eeprom));reboot();assert(save_storage_init(&restored));
    save_storage_request(&original);save_storage_tick();assert(!writes&&!save_storage_busy());
    save_storage_request(&updated);save_storage_tick();int first=writes;
    for(int i=0;i<1000;i++)save_storage_tick();
    assert(writes==first); /* No busy loop writes. */
    extra_cases();
    puts("EEPROM journal preserves the previous save at every interrupted write; duplicate writes and 8ms spacing passed.");
}

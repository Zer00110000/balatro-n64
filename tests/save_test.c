#include "../src/save_format.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void roundtrip(SaveSnapshot *s){
    uint8_t a[SAVE_RECORD_SIZE],b[SAVE_RECORD_SIZE];SaveSnapshot restored;uint32_t gen;
    size_t n=save_encode(a,s,123);assert(n<=SAVE_RECORD_SIZE&&n%8==0);
    assert(save_decode(a,&restored,&gen)&&gen==123);
    assert(save_encode(b,&restored,gen)==n&&!memcmp(a,b,SAVE_RECORD_SIZE));
    for(size_t i=0;i<((size_t)a[6]*256+a[7]);i++){
        uint8_t old=a[i];a[i]^=0x80;
        assert(!save_decode(a,&restored,&gen));a[i]=old;
    }
}
int main(void){
    SaveSnapshot s={0};game_new(&s.game,42);progress_new(&s.progress);
    s.settings=(Settings){0,1,0,1};s.game.shop.reroll=5;
    roundtrip(&s);s.has_run=1;s.stage=1;roundtrip(&s);
    game_begin_round(&s.game);s.stage=2;s.game.money=9000;s.game.levels[STRAIGHT_FLUSH]=65535;
    s.game.target=UINT64_MAX;s.game.score=UINT64_MAX-5;s.game.best_hand=UINT64_MAX;s.game.jokers[0]=JK_DUO;s.game.joker_n=1;
    s.progress.unlocked|=1u<<JK_DUO;s.settings=(Settings){14,0,2,0};roundtrip(&s);
    s.stage=13;new_market(&s.game,&s.progress);s.game.shop.packs[0]=ARCANA;assert(open_pack(&s.game,&s.progress,0));roundtrip(&s);
    uint8_t b[SAVE_RECORD_SIZE];SaveSnapshot read;uint32_t gen;
    s.settings.language=15;save_encode(b,&s,2);assert(!save_decode(b,&read,&gen));s.settings.language=0;
    s.game.hand[1]=s.game.hand[0];save_encode(b,&s,2);assert(!save_decode(b,&read,&gen));
    puts("Portable save format, CRC corruption rejection, bounds and round trips passed.");
}

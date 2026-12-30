/* Headless regression for a legal 24-round route. The test can compare all
 * previews, including RNG, but it never sets money, cards, unlocks or targets.
 * Empty profile, real prices and the same deal, discard and scoring functions
 * as the cartridge. It restarts from a serialized snapshot at every round. */
#include "../src/save_format.h"
#include "../src/data.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>
static Game g;
static Progress p;
static int weight(int id){
    switch(id){
        case JK_PHOTO:return 105;
        case JK_DUSK:case JK_ACROBAT:return 88;
        case JK_BLUEPRINT:case JK_CHAD:return 100;
        case JK_BARON:return 52;
        case JK_SHARP:case JK_BLACKBOARD:return 59;
        case JK_STEEL:return 35;
        case JK_BULL:return 98;
        case JK_BANNER:return 44;
        case JK_BLUE:case JK_SCARY:return 43;
        case JK_SMILEY:case JK_FIBONACCI:return 70;
        case JK_ABSTRACT:case JK_HALF:return 61;
        case JK_STENCIL:return g.joker_n<3?57:10;
        case JK_SUPERNOVA:return 53;
        case JK_DROLL:case JK_ODD:case JK_SCHOLAR:case JK_WALKIE:return 42;
        case JK_JOLLY:case JK_MAD:case JK_ZANY:case JK_SPLASH:return 36;
        case JK_JOKER:case JK_EVEN:case JK_GREEDY:case JK_LUSTY:case JK_WRATHFUL:case JK_GLUTTONOUS:return 35;
        case JK_GOLDEN:case JK_MOON:case JK_BUSINESS:return 20;
        default:return 0;
    }
}
static int val(Offer o){return weight(o.id)+(o.card.edition==HOLO?32:o.card.edition==FOIL?13:o.card.edition?25:0);}
static bool consider(Offer o){
    if(o.kind!=JOKER_ITEM||!val(o))return false;
    if(g.joker_n>=joker_limit(&g)&&o.card.edition!=NEGATIVE){
        int low=999,i=-1;
        for(int j=0;j<g.joker_n;j++){
            Offer v={.kind=JOKER_ITEM,.id=g.jokers[j],.card.edition=g.joker_ed[j]};
            if(g.joker_ed[j]!=NEGATIVE&&val(v)<low){low=val(v);i=j;}
        }
        if(low>=val(o))return false;
        assert(game_sell(&g,i,sale_value(&g,i)));
    }
    return true;
}
static void buy(void){
    new_market(&g,&p);
    while(g.inv_n)assert(sell_item(&g,0));
    if((g.shop.voucher==BRUSH||g.shop.voucher==GRABBER)&&g.money>=20)assert(redeem(&g,&p));
    for(int i=0;i<2;i++){
        int k=g.shop.packs[i];if(!k||(k-1)%5+1!=BUFFOON||!open_pack(&g,&p,i))continue;
        for(int j=0;j<g.shop.n;j++)if(consider(g.shop.choices[j])){
            assert(take_pack(&g,&p,j,0));break;
        }
        if(g.shop.pack)leave_pack(&g);
    }
    for(int r=0;r<4;r++){
        for(int i=0;i<shop_slots(&g);i++){
            Offer o=g.shop.items[i];if(offer_price(&g,o)>g.money)continue;
            if(o.kind==JOKER_ITEM&&consider(o))assert(buy_offer(&g,&p,i));
            if(o.kind==USE_ITEM&&o.id>=PLANET&&o.id<FAMILIAR&&g.money>=24){
                assert(buy_offer(&g,&p,i));assert(use_item(&g,&p,0,0));
            }
        }
        if(g.money<(joker_count(&g,JK_BULL)?58:38)||r==3)break;
        assert(market_reroll(&g,&p));
    }
    for(int i=0;i<2;i++){
        int k=g.shop.packs[i];
        if(!k||g.money<20)continue;
        int kind=(k-1)%5+1;
        if((kind!=ARCANA&&kind!=SPECTRAL&&kind!=CELESTIAL)||!open_pack(&g,&p,i))continue;
        int priority[]={JUSTICE,CHARIOT,DEJA_VU,HEX,HERMIT,TEMPERANCE,BLACK_HOLE,EMPRESS,WHEEL,MAGICIAN,
                        PLANET+FLUSH,PLANET+STRAIGHT,PLANET+TWO_PAIR,PLANET+FULL_HOUSE,PLANET+PAIR,PLANET+THREE_KIND};
        for(unsigned n=0;n<sizeof(priority)/sizeof(priority[0]);n++){
            for(int j=0;j<g.shop.n;j++){
                int id=g.shop.choices[j].id;
                if(g.shop.choices[j].kind!=USE_ITEM||id!=priority[n]||id==HEX)continue;
                Mask selected=0;
                if(target_count(id)){
                    for(int h=0;h<g.hand_n&&mask_count(selected)<target_count(id);h++)
                        if(!g.cards[g.hand[h]].enh)selected|=1u<<h;
                }
                take_pack(&g,&p,j,selected);
            }
        }
        if(g.shop.pack)leave_pack(&g);
    }
    /* Move XMult Jokers to the right, using the same slot swaps as A+right. */
    for(int i=0;i<g.joker_n;i++)for(int j=0;j<g.joker_n-1;j++){
        int id=g.jokers[j];if(id!=JK_SHARP&&id!=JK_BLACKBOARD&&id!=JK_ACROBAT&&g.joker_ed[j]!=POLY)continue;
        int ed=g.joker_ed[j];g.jokers[j]=g.jokers[j+1];g.joker_ed[j]=g.joker_ed[j+1];g.jokers[j+1]=id;g.joker_ed[j+1]=ed;
    }
}
static void resume(void){
    SaveSnapshot s={.game=g,.progress=p,.stage=2,.has_run=1},out;
    uint8_t bytes[SAVE_RECORD_SIZE];uint32_t gen;
    save_encode(bytes,&s,123);assert(save_decode(bytes,&out,&gen)&&gen==123);
    g=out.game;p=out.progress;
}
static int run(int seed,int print){
    game_new(&g,seed);progress_new(&p);
    for(;;){
        for(int j=0;j<g.joker_n;j++)assert(joker_count(&g,g.jokers[j])==1);
        game_begin_round(&g);
        while(g.score<g.target&&g.hands&&g.hand_n){
            resume();Mask choice=0;uint64_t best=0;
            for(int m=1;m<(1<<g.hand_n);m++){
                if(mask_count(m)>5||game_play_error(&g,m))continue;
                Score s=game_score(&g,m,g.hands==1);
                if(s.total>best){best=s.total;choice=m;}
            }
            if(g.discards&&g.drawn<g.deck_n&&
               (best<(g.target-g.score)/g.hands||(g.ante==1&&best<g.target-g.score&&best<220))){
                Mask discard=0;
                int keep=best<100?0:choice;
                for(int i=g.hand_n-1;i>=0&&mask_count(discard)<5;i--)if(!(keep&(1<<i)))discard|=1u<<i;
                if(discard){
                    assert(game_discard(&g,discard));p.stats[DISCARDED]+=mask_count(discard);update_unlocks(&p,&g);continue;
                }
            }
            if(!choice)break;
            Score result;assert(game_play(&g,choice,&result)&&result.total==best);
            p.hands_played++;p.stats[PLAYED]+=result.count;update_unlocks(&p,&g);progress_check(&p,&g,false);
        }
        if(print)printf("%d.%d  %" PRIu64 "/%" PRIu64 "  $%d\n",g.ante,g.blind+1,g.score,g.target,g.money);
        if(g.score<g.target)return g.rounds_won;
        game_reward(&g);count_round_stats(&p,&g);
        if(g.ante==8&&g.blind==2){
            progress_check(&p,&g,true);assert(progress_unlocked(&p,JK_BLUEPRINT));
            if(print){printf("Final Jokers:");for(int i=0;i<g.joker_n;i++)printf(" %d",g.jokers[i]);puts("");}
            return g.rounds_won;
        }
        buy();assert(game_next_blind(&g));
    }
}
int main(int argc,char **argv){
    if(argc>1){int best=0;for(int seed=1;seed<=atoi(argv[1]);seed++){
        int n=run(seed,0);
        if(n>best){printf("seed %d reached %d\n",seed,n);fflush(stdout);best=n;}
        if(n==24)break;
    }return 0;}
    assert(run(79,1)==24);puts("24-round campaign and Blueprint unlock passed.");
}

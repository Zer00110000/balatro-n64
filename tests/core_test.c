#include "../src/core.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void exhaustive_poker(void){
    uint64_t frequency[HAND_TYPES]={0};
    uint8_t c[5];
    for(c[0]=0;c[0]<48;c[0]++)for(c[1]=c[0]+1;c[1]<49;c[1]++)
    for(c[2]=c[1]+1;c[2]<50;c[2]++)for(c[3]=c[2]+1;c[3]<51;c[3]++)
    for(c[4]=c[3]+1;c[4]<52;c[4]++)frequency[poker_evaluate(c,5).type]++;
    const uint64_t expected[]={1302540,1098240,123552,54912,10200,5108,3744,624,40,0,0,0};
    for(int i=0;i<HAND_TYPES;i++){printf("category %d: %llu\n",i,(unsigned long long)frequency[i]);assert(frequency[i]==expected[i]);}
}
static void scoring_and_turns(void){
    Game g;game_new(&g,1234);game_begin_round(&g);
    assert(g.target==300&&g.hand_n==8&&g.drawn==8&&g.discards==4);
    bool seen[52]={0};for(int i=0;i<52;i++){assert(g.deck[i]<52&&!seen[g.deck[i]]);seen[g.deck[i]]=true;}
    g.hand_n=5;uint8_t cards[]={12,25,0,14,28};memcpy(g.hand,cards,5);
    Score s=game_score(&g,31,false);assert(s.poker.type==PAIR&&s.poker.scoring==3&&s.total==(10+22)*2);
    g.jokers[0]=JK_JOKER;g.jokers[1]=JK_DUO;g.joker_n=2;
    s=game_score(&g,31,false);assert(s.total==32*12);
    g.jokers[0]=JK_DUO;g.jokers[1]=JK_JOKER;
    s=game_score(&g,31,false);assert(s.total==32*8); /* Order changes the result. */
    g.joker_n=1;g.jokers[0]=JK_SCARY;
    uint8_t faces[]={9,22,1,15,29};memcpy(g.hand,faces,5);
    s=game_score(&g,31,false);assert(s.chips==10+20+60);
    uint8_t wheel[]={12,0,1,2,3};assert(poker_evaluate(wheel,5).type==STRAIGHT_FLUSH);
    uint8_t invalid_wrap[]={11,12,0,1,2};assert(poker_evaluate(invalid_wrap,5).type==FLUSH);
    game_new(&g,5);game_begin_round(&g);g.joker_n=1;g.jokers[0]=JK_ACROBAT;
    Score normal=game_score(&g,1,false),last=game_score(&g,1,true);assert(last.total==normal.total*3);
    int drawn=g.drawn;assert(game_discard(&g,7));assert(g.drawn==drawn+3&&g.discards==3&&g.hand_n==8);
    g.discards=0;assert(!game_discard(&g,1));
    assert(!game_play(&g,63,&s));assert(game_play(&g,1,&s));assert(g.hands==3&&g.score==s.total);
    int money=g.money;game_reward(&g);assert(g.money==money+3+3);
    assert(game_buy(&g,JK_JOKER,2));assert(!game_buy(&g,JK_JOKER,2));
    assert(game_sell(&g,1,1));
    g.blind=2;g.boss=BOSS_MANACLE;game_begin_round(&g);assert(g.hand_n==7&&g.target==600);
    g.ante=8;g.blind=2;assert(!game_next_blind(&g));
}
static int nominal(uint8_t c,bool by_suit){
    const int suits[]={3,2,1,4};
    return by_suit?suits[c/13]*13+c%13:(c%13)*4+suits[c/13];
}
static void sorted(const Game *g){
    for(int i=1;i<g->hand_n;i++)assert(nominal(g->hand[i-1],g->sort_by_suit)>=nominal(g->hand[i],g->sort_by_suit));
}
static void sort_and_draws(void){
    Game g;Score score;
    for(int mode=0;mode<2;mode++)for(uint32_t seed=1;seed<200;seed++){
        game_new(&g,seed);game_sort(&g,mode);game_begin_round(&g);sorted(&g);
        for(int i=0;i<3;i++){
            bool survivors[52]={0};int count=0;
            for(int k=0;k<g.hand_n;k++)if(!(0x55&(1u<<k)))survivors[g.hand[k]]=true;
            assert(game_discard(&g,0x55));sorted(&g);
            for(int k=0;k<g.hand_n;k++)if(survivors[g.hand[k]])count++;
            assert(count==4);assert(g.sort_by_suit==(bool)mode);
        }
        g.target=UINT64_MAX;
        for(int i=0;i<4;i++){assert(game_play(&g,3,&score));sorted(&g);}
        game_begin_round(&g);sorted(&g);assert(g.sort_by_suit==(bool)mode);
    }
    game_new(&g,1);g.hand_n=8;
    const uint8_t unsorted[]={38,0,25,39,12,13,26,51},expected[]={51,12,25,38,39,0,13,26};
    memcpy(g.hand,unsorted,8);game_sort(&g,false);assert(!memcmp(g.hand,expected,8));
    puts("Descending rank/suit order, tie breaks and every draw path passed.");
}
static void score_trace(void){
    Game g;game_new(&g,1);game_begin_round(&g);g.hand_n=6;
    uint8_t cards[]={51,12,0,15,30,14};memcpy(g.hand,cards,6);
    g.joker_n=3;g.jokers[0]=JK_SCHOLAR;g.jokers[1]=JK_JOKER;g.jokers[2]=JK_DUO;
    ScoreTrace t;game_score_trace(&g,31,false,&t);
    assert(t.count==10&&t.events[0].kind==SCORE_BASE);
    assert(t.events[1].kind==SCORE_CARD&&t.events[1].card==0&&t.events[1].chips==21);
    assert(t.events[2].kind==SCORE_ADD_CHIPS&&t.events[2].joker_slot==0&&t.events[2].amount==20);
    assert(t.events[3].kind==SCORE_ADD_MULT&&t.events[3].amount==4&&t.events[3].mult==6);
    assert(t.events[7].joker_slot==1&&t.events[7].mult==14);
    assert(t.events[8].kind==SCORE_X_MULT&&t.events[8].joker_slot==2&&t.events[8].mult==28);
    assert(t.result.chips==72&&t.result.total==2016);
    for(int id=0;id<JOKER_COUNT;id++)for(int turn=0;turn<2;turn++){
        g.jokers[0]=id;g.jokers[1]=JK_JOKER;g.jokers[2]=JK_DUO;
        game_score_trace(&g,31,turn,&t);Score s=game_score(&g,31,turn);
        assert(t.count>2&&t.count<SCORE_EVENTS_MAX&&t.events[t.count-1].kind==SCORE_TOTAL);
        assert(t.result.chips==s.chips&&t.result.mult==s.mult&&t.result.total==s.total);
        assert(t.events[t.count-1].amount==s.total);
        for(int i=1;i<t.count;i++){
            ScoreEvent *e=&t.events[i],*last=&t.events[i-1];
            if(e->kind==SCORE_CARD||e->kind==SCORE_ADD_CHIPS)assert(e->chips==last->chips+e->amount&&e->mult==last->mult);
            if(e->kind==SCORE_ADD_MULT)assert(e->chips==last->chips&&e->mult==last->mult+e->amount);
            if(e->kind==SCORE_X_MULT)assert(e->chips==last->chips&&e->mult==last->mult*e->amount);
        }
    }
    puts("Animated contributions match the scoring engine, including Scholar and X-Mult order.");
}
static void unlocks(void){
    Game g;game_new(&g,1);Progress p;progress_new(&p);int locked=0;
    for(int i=0;i<JOKER_COUNT;i++)locked+=!progress_unlocked(&p,i);
    assert(locked==13&&!progress_unlocked(&p,JK_DUO)&&progress_unlocked(&p,JK_BLACKBOARD));
    assert(!title_can_replace(false,42)&&!title_can_replace(true,0)&&title_can_replace(true,1));
    p.hands_played=199;assert(!progress_check(&p,&g,false));assert(!progress_unlocked(&p,JK_ACROBAT));
    p.hands_played++;assert(progress_check(&p,&g,false)==(1u<<JK_ACROBAT));
    g.played_types=(1u<<PAIR)|(1u<<STRAIGHT);
    uint32_t unlocked=progress_check(&p,&g,true);
    assert(unlocked==((1u<<JK_TRIO)|(1u<<JK_FAMILY)|(1u<<JK_TRIBE)));
    assert(!progress_unlocked(&p,JK_DUO)&&!progress_unlocked(&p,JK_ORDER)&&p.blueprint_unlocked);
    game_new(&g,2);assert(progress_unlocked(&p,JK_TRIO));
    puts("Eight conditional locks and five hidden legendaries, cumulative 200 hands, win-without-hand conditions and title gate passed.");
}

int main(void){sort_and_draws();score_trace();unlocks();scoring_and_turns();exhaustive_poker();puts("All core checks passed (2,598,960 poker hands).");return 0;}

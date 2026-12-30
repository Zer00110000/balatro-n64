#include "../src/core.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void fixture(Game *g, int boss){
    game_new(g,1);g->blind=2;g->boss=boss;game_begin_round(g);
    const uint8_t cards[]={51,12,25,38,50,49,48,47};
    memcpy(g->hand,cards,8);g->hand_n=8;g->target=UINT64_MAX;
}
static void levels(void){
    const int dc[]={10,15,20,20,30,15,25,30,40},dm[]={1,1,1,2,3,2,2,3,4};
    Game g;game_new(&g,5);
    for(int t=0;t<9;t++){
        assert(g.levels[t]==1);uint32_t c=hand_base_chips(&g,t),m=hand_base_mult(&g,t);
        for(int l=2;l<=25;l++){
            assert(game_level_up(&g,t));assert(g.levels[t]==l);
            assert(hand_base_chips(&g,t)==c+(l-1)*dc[t]);
            assert(hand_base_mult(&g,t)==m+(l-1)*dm[t]);
        }
    }
    assert(!game_level_up(&g,-1)&&!game_level_up(&g,HAND_TYPES));
    fixture(&g,BOSS_WALL);g.blind=0;
    Score before=game_score(&g,3,false);assert(game_level_up(&g,PAIR));
    Score after=game_score(&g,3,false);
    assert(after.chips==before.chips+15&&after.mult==before.mult+1);
    ScoreTrace trace;game_score_trace(&g,3,false,&trace);
    assert(trace.events[0].chips==25&&trace.events[0].mult==3&&trace.result.total==after.total);
}
static void bosses(void){
    Game g;Score score;
    const int multipliers[]={2,4,2,1,2,2,2,6};
    for(int b=0;b<8;b++){
        fixture(&g,b);assert(blind_target(&g,2)==300u*multipliers[b]);
        assert(g.hands==(b==BOSS_NEEDLE?1:4));
        assert(g.discards==(b==BOSS_WATER?0:4));
        game_begin_round(&g);assert(g.hand_n==(b==BOSS_MANACLE?7:8));
    }
    fixture(&g,BOSS_PSYCHIC);int drawn=g.drawn;
    assert(game_play_error(&g,3)==2);assert(game_play(&g,3,&score));
    assert(!score.total&&g.hands==3&&g.drawn==drawn+2);
    fixture(&g,BOSS_PSYCHIC);assert(!game_play_error(&g,31));assert(game_play(&g,31,&score)&&score.total);
    fixture(&g,BOSS_EYE);assert(game_play(&g,1,&score)&&score.total);uint64_t total=g.score;
    assert(game_play_error(&g,1)==3);assert(game_play(&g,1,&score)&&!score.total&&g.score==total&&g.hands==2);
    fixture(&g,BOSS_MOUTH);assert(game_play(&g,3,&score)&&score.total);
    assert(game_play_error(&g,1)==4);assert(game_play(&g,1,&score)&&!score.total&&g.hands==2);
    fixture(&g,BOSS_WATER);assert(!game_discard(&g,1));
    fixture(&g,BOSS_NEEDLE);assert(game_play(&g,1,&score)&&g.hands==0&&!game_play(&g,1,&score));
    fixture(&g,BOSS_VESSEL);g.money=0;game_reward(&g);assert(g.reward_blind==8);
    for(int seed=1;seed<100;seed++){
        game_new(&g,seed);uint8_t seen=0;
        for(int ante=1;ante<=8;ante++){
            assert(g.ante==ante&&g.boss<8);
            if(ante==1)assert(g.boss==BOSS_MANACLE||g.boss==BOSS_PSYCHIC);
            if(ante==2)assert(g.boss!=BOSS_EYE);
            if(ante<8){assert(!(seen&(1u<<g.boss)));seen|=1u<<g.boss;}
            else assert(g.boss==BOSS_VESSEL);
            for(int b=0;b<3;b++)assert(game_next_blind(&g)==(ante!=8||b!=2));
        }
    }
}
static void contains_pair(void){
    Game g;game_new(&g,1);game_begin_round(&g);g.hand_n=5;
    const uint8_t cards[]={12,25,11,24,0};memcpy(g.hand,cards,5);
    Score base=game_score(&g,31,false);assert(base.poker.type==TWO_PAIR);
    g.joker_n=1;g.jokers[0]=JK_JOLLY;Score jolly=game_score(&g,31,false);
    assert(jolly.mult==base.mult+8); /* Once, even though there are two pairs. */
    g.jokers[0]=JK_SLY;Score sly=game_score(&g,31,false);assert(sly.chips==base.chips+50);
    g.jokers[0]=JK_DUO;Score duo=game_score(&g,31,false);assert(duo.mult==base.mult*2);
    ScoreTrace t;game_score_trace(&g,31,false,&t);int matches=0;
    for(int i=0;i<t.count;i++)matches+=t.events[i].joker_slot==0;
    assert(matches==1);
}
int main(void){levels();bosses();contains_pair();puts("Planets, all eight bosses, inclusive Pair bonuses, and progression passed.");}

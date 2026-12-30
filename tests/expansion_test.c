#include <assert.h>
#include <string.h>
#include <stdio.h>
#include "../src/save_format.h"
#include "../src/data.h"
static Game g;static Progress p;
static void start(int seed){
    game_new(&g,seed);game_begin_round(&g);progress_new(&p);
    g.money=50;g.target=UINT64_MAX;
}
static void roundtrip(int stage){
    SaveSnapshot s={.game=g,.progress=p,.stage=stage,.has_run=1,.settings={14,1,1,1}},r;
    uint8_t data[1024],b[1024];uint32_t serial;
    size_t len=save_encode(data,&s,412);
    if(!save_decode(data,&r,&serial)){
        fprintf(stderr,"Decode failure stage %d money %d deck %d hand %d drawn %d pack %d\n",stage,g.money,g.deck_n,g.hand_n,g.drawn,g.shop.pack);assert(0);
    }
    assert(serial==412&&save_encode(b,&r,serial)==len&&!memcmp(b,data,1024));
    g=r.game;p=r.progress;
}
static void legacy(void){
    uint8_t b[1024]={0};SaveSnapshot s;uint32_t gen;
    FILE *f=fopen("tests/v3.eep","rb");assert(f&&fread(b,1,512,f)==512);fclose(f);
    assert(save_decode(b,&s,&gen)&&gen==77&&s.stage==2&&s.game.hand_n==8);
    assert(s.progress.hands_played==156&&s.progress.blueprint_unlocked&&s.game.money==42&&s.settings.language==3);
    g=s.game;p=s.progress;roundtrip(2);
    assert(save_decode(b+256,&s,&gen)&&gen==78&&s.stage==13&&s.game.shop.picks==1);
    g=s.game;p=s.progress;roundtrip(13);
    assert(take_pack(&g,&p,1,0)&&g.levels[FLUSH]==2);
    printf("v0.3.0 hand and open celestial pack migrated and usable.\n");
}
static void three_layers(void){
    start(1);Score s;int held=g.hand[1],played=g.hand[0];
    g.cards[held]=(Card){12,GOLD_CARD,BLUE_SEAL,HOLO};
    g.cards[played]=(Card){51,STEEL,NO_SEAL,FOIL};
    g.cards[g.deck[g.drawn]]=(Card){25,GOLD_CARD,BLUE_SEAL,POLY};
    g.target=1;assert(game_play(&g,1,&s));assert(s.total==66&&g.drawn==8&&g.hand_n==7);
    game_reward(&g);assert(g.reward_cards==3&&g.reward_planets==1&&g.inv_n==1&&g.inv[0]==PLANET+HIGH_CARD);
    assert(use_item(&g,&p,0,0)&&g.levels[HIGH_CARD]==2);roundtrip(4);
    game_begin_round(&g);assert(g.cards[held].enh==GOLD_CARD&&g.cards[held].edition==HOLO&&g.cards[held].seal==BLUE_SEAL);
    start(2);g.inv_n=2;g.cards[g.hand[1]].seal=BLUE_SEAL;g.target=1;
    assert(game_play(&g,1,&s));game_reward(&g);assert(!g.reward_planets&&g.inv_n==2&&g.inv[0]==0&&g.inv[1]==0);
    start(3);g.cards[g.hand[0]]=(Card){12,BONUS,GOLD_SEAL,FOIL};assert(game_play(&g,1,&s));
    assert(s.chips==96&&g.money==53);
    start(4);g.cards[g.hand[0]].seal=PURPLE_SEAL;
    assert(game_discard(&g,1)&&g.inv_n==1&&g.inv[0]<TAROT_COUNT);
    start(5);g.cards[g.hand[0]]=(Card){12,MULT,RED_SEAL,HOLO};g.cards[g.hand[1]]=(Card){1,STEEL,RED_SEAL,BASE};
    s=game_score(&g,1,false);assert(s.chips==27&&s.mult==29*2.25&&s.total==1761);
    start(6);g.cards[g.hand[0]]=(Card){0,STONE,0,0};g.cards[g.hand[1]]=(Card){0,0,0,0};
    s=game_score(&g,3,false);assert(s.poker.type==HIGH_CARD&&s.chips==57);
    for(int i=0;i<5;i++)g.cards[g.hand[i]]=(Card){.face=i};
    g.cards[g.hand[2]]=(Card){15,WILD,0,0};assert(game_score(&g,31,false).poker.type==STRAIGHT_FLUSH);
    int broken=0,lucky=0;
    for(int seed=1;seed<=500;seed++){
        start(seed);int id=g.hand[0];g.cards[id]=(Card){0,GLASS,RED_SEAL,0};
        g.cards[g.hand[1]]=(Card){13,LUCKY,0,POLY};
        ScoreTrace t;uint32_t before=g.rng;
        game_score_trace(&g,3,false,&t);assert(g.rng==before);
        assert(game_play(&g,3,&s)&&t.result.total==s.total&&t.result.broken==s.broken);
        if(s.mult>12||g.money>50)lucky++;
        if(s.broken){assert(g.deck_n==51&&g.cards[id].face==EMPTY_FACE);broken++;roundtrip(2);}
    }
    assert(broken>85&&broken<170&&lucky>50);
    printf("Gold + Blue + Holo, inventory caps, all seals, fractional Mult, Glass and Lucky passed (%d breaks / 500).\n",broken);
}
static void items(void){
    for(int id=0;id<CONSUMABLE_COUNT;id++){
        start(42+id);g.last_used=PLANET;
        g.jokers[0]=JK_JOKER;g.joker_n=1;
        assert(store_item(&g,id));
        int n=target_count(id);
        if(n){
            Game old=g;
            assert(!use_item(&g,&p,0,0)&&!memcmp(&old,&g,sizeof(g)));
        }
        assert(use_item(&g,&p,0,(1<<n)-1));
        if(id==BLACK_HOLE)for(int i=0;i<HAND_TYPES;i++)assert(g.levels[i]==2);
        if(id==HERMIT)assert(g.money==70);
        if(id==HANGED)assert(g.deck_n==50&&g.hand_n==6);
        if(id==ANKH)assert(g.joker_n==2&&g.jokers[1]==JK_JOKER);
        if(id==CRYPTID)assert(g.deck_n==54&&g.hand_n==10);
        if(id==ECTOPLASM)assert(hand_limit(&g)==7&&joker_limit(&g)==6);
        if(id==EMPEROR||id==PRIESTESS)assert(g.inv_n==2);
        if(id==FOOL)assert(g.inv_n==1&&g.inv[0]==PLANET);
        if(id==TRANCE||id==TALISMAN||id==DEJA_VU||id==MEDIUM)assert(g.cards[g.hand[0]].seal);
        roundtrip(2);
    }
    start(114);int first=g.hand[0],second=g.hand[1];Card c={51,GLASS,RED_SEAL,FOIL};
    g.cards[second]=c;store_item(&g,DEATH);assert(use_item(&g,&p,0,3));
    assert(first!=second&&!memcmp(g.cards+first,&c,sizeof(c)));
    g.cards[first].seal=BLUE_SEAL;assert(g.cards[second].seal==RED_SEAL);
    while(g.deck_n<CARD_CAP)assert(add_card(&g,c,false)>=0);
    assert(add_card(&g,c,false)==-1);roundtrip(2);
    assert(store_item(&g,CRYPTID));Game copy=g;
    assert(!use_item(&g,&p,0,1)&&!memcmp(&g,&copy,sizeof(copy)));
    puts("22 Tarot, 12 Planet, 18 Spectral actions, independent copies, rollback and 160-card save passed.");
}
static void secrets(void){
    start(8);
    for(int i=0;i<5;i++)g.cards[g.hand[i]]=(Card){.face=i<3?1:2};
    assert(game_score(&g,31,false).poker.type==FLUSH_HOUSE);
    for(int i=0;i<5;i++)g.cards[g.hand[i]].face=1;
    assert(game_score(&g,31,false).poker.type==FLUSH_FIVE);
    g.cards[g.hand[4]].face=14;
    assert(game_score(&g,31,false).poker.type==FIVE_KIND);
    Score s;assert(!planet_visible(&g,FIVE_KIND));assert(game_play(&g,31,&s)&&planet_visible(&g,FIVE_KIND));
    assert(!planet_visible(&g,FLUSH_FIVE));
    start(42);g.cards[g.hand[0]].face=12;
    g.joker_n=3;g.jokers[0]=JK_BLUEPRINT;g.jokers[1]=JK_CHAD;g.jokers[2]=JK_SCHOLAR;
    s=game_score(&g,1,false);assert(s.chips==5+5*31&&s.mult==21);
    g.jokers[0]=JK_MIME;g.jokers[1]=JK_BARON;g.joker_n=2;
    g.cards[g.hand[1]]=(Card){11,STEEL,RED_SEAL,0};
    for(int i=2;i<g.hand_n;i++)g.cards[g.hand[i]].face=0;
    s=game_score(&g,1,false);assert(s.mult==11.390625&&s.total==182);
    game_new(&g,3);g.blind=2;g.last_type=HIGH_CARD;count_round_stats(&p,&g);
    assert(progress_unlocked(&p,JK_CHAD)&&!progress_unlocked(&p,JK_BLUEPRINT));
    progress_check(&p,&g,true);assert(progress_unlocked(&p,JK_BLUEPRINT));
    puts("Secret hands and planet gates, Blueprint + Hanging Chad and Mime + Baron + Steel passed.");
}
static void shopping(void){
    for(int v=0;v<VOUCHER_COUNT;v++){
        start(100+v);new_market(&g,&p);g.shop.voucher=v;
        if(v>=16){
            assert(!redeem(&g,&p));g.vouchers=1u<<(v-16);
            assert(!redeem(&g,&p));p.upgrades=1u<<(v-16);
            if(v==GLUT)g.shop.reroll=3;
        }
        assert(redeem(&g,&p)&&voucher(&g,v)&&g.money==40&&!redeem(&g,&p));
        if(v==GRABBER||v==WASTEFUL){
            game_begin_round(&g);
            assert(v==GRABBER?g.hands==5:g.discards==5);
        }
        if(v==DIRECTOR){int old=g.boss;assert(reroll_boss(&g)&&g.boss!=old&&!reroll_boss(&g));}
        if(v==SALE||v==LIQUIDATION)assert(pack_price(&g,ARCANA)==(v==SALE?3:2));
        if(v==BRUSH||v==PALETTE)assert(hand_limit(&g)==(v==BRUSH?9:10));
        if(v==OVERSTOCK||v==OVERSTOCK_PLUS)assert(shop_slots(&g)==(v==OVERSTOCK?3:4));
        if(v==CRYSTAL)assert(inventory_limit(&g)==3);
        roundtrip(5);
    }
    for(int code=1;code<=15;code++)for(int seed=1;seed<=50;seed++){
        start(seed);new_market(&g,&p);g.shop.packs[0]=code;
        assert(open_pack(&g,&p,0)&&!open_pack(&g,&p,0));
        assert(g.shop.picks==1+(code>10));roundtrip(13);
        for(int i=0;i<g.shop.n;i++){
            int n=target_count(g.shop.choices[i].id);
            if(take_pack(&g,&p,i,(1<<n)-1)){
                if(g.shop.pack)roundtrip(13);
                else break;
            }
        }
        leave_pack(&g);roundtrip(5);assert(!open_pack(&g,&p,0));
    }
    start(78);new_market(&g,&p);g.shop.packs[0]=CELESTIAL;g.shop.packs[1]=CELESTIAL;
    p.stats[CELESTIAL_OPENED]=24;assert(open_pack(&g,&p,0));leave_pack(&g);
    assert(p.stats[CELESTIAL_OPENED]==24&&!(p.upgrades&(1u<<TELESCOPE)));
    assert(open_pack(&g,&p,1)&&take_pack(&g,&p,0,0)&&p.stats[CELESTIAL_OPENED]==25&&(p.upgrades&(1u<<TELESCOPE)));
    start(56);new_market(&g,&p);int v=g.shop.voucher;
    assert(market_reroll(&g,&p)&&g.shop.voucher==v);
    g.shop.items[0]=(Offer){.kind=USE_ITEM,.id=JUSTICE};
    assert(buy_offer(&g,&p,0)&&g.inv_n==1&&!buy_offer(&g,&p,0));
    Game old=g;assert(!use_item(&g,&p,0,1)&&!memcmp(&g,&old,sizeof(g)));
    game_begin_round(&g);assert(use_item(&g,&p,0,1)&&g.cards[g.hand[0]].enh==GLASS);
    puts("Voucher redemption gates, all 15 pack types/sizes over 750 pack sessions and shop-to-hand transfer passed.");
}
static void legendaries(void){
    int drops=0,found=0;
    for(int seed=1;seed<=4000;seed++){
        start(seed);new_market(&g,&p);g.shop.packs[0]=seed%2?ARCANA:SPECTRAL;
        assert(open_pack(&g,&p,0));
        for(int k=0;k<g.shop.n;k++)if(g.shop.choices[k].id==SOUL){
            assert(take_pack(&g,&p,k,0));assert(g.joker_n==1&&g.jokers[0]>=JK_CANIO);
            roundtrip(5);assert(progress_unlocked(&p,g.jokers[0]));
            found|=p.legendary;drops++;break;
        }
    }
    assert(found==31&&drops>=5);
    start(20);p.legendary=31;g.money=2000000;
    for(int k=0;k<1000;k++){
        new_market(&g,&p);
        for(int i=0;i<2;i++)assert(g.shop.items[i].kind!=JOKER_ITEM||g.shop.items[i].id<JK_CANIO);
        g.shop.packs[0]=BUFFOON;assert(open_pack(&g,&p,0));
        for(int i=0;i<2;i++)assert(g.shop.choices[i].id<JK_CANIO);
        leave_pack(&g);
    }
    start(42);g.joker_n=5;assert(store_item(&g,SOUL));Game before=g;
    assert(!use_item(&g,&p,0,0)&&!memcmp(&before,&g,sizeof(g))&&!p.legendary);
    for(int b=0;b<BOSS_TYPES;b++){
        start(31);g.blind=2;g.boss=b;g.joker_n=1;g.jokers[0]=JK_CHICOT;game_begin_round(&g);
        assert(g.target==600&&g.hands==4&&g.discards==4&&g.hand_n==8&&!game_play_error(&g,1));
    }
    start(44);g.joker_n=2;g.jokers[0]=JK_TRIBOULET;g.jokers[1]=JK_CANIO;
    g.cards[g.hand[0]]=(Card){11,0,RED_SEAL,0};g.cards[g.hand[1]].face=10;
    assert(game_score(&g,1,false).mult==4);
    assert(store_item(&g,HANGED)&&use_item(&g,&p,0,2)&&g.canio==1);roundtrip(2);
    int king=-1;for(int i=0;i<g.hand_n;i++)if(g.cards[g.hand[i]].seal==RED_SEAL)king=i;
    assert(king>=0&&game_score(&g,1u<<king,false).mult==8);
    start(42);g.joker_n=1;g.jokers[0]=JK_YORICK;
    for(int i=0;i<4;i++)assert(game_discard(&g,31));
    assert(joker_dynamic(&g,JK_YORICK)==1);
    game_begin_round(&g);assert(game_discard(&g,7));roundtrip(2);
    assert(g.yorick==23&&joker_dynamic(&g,JK_YORICK)==2);
    start(55);g.joker_n=2;g.jokers[0]=JK_BLUEPRINT;g.jokers[1]=JK_PERKEO;
    assert(store_item(&g,PLANET)&&store_item(&g,HERMIT));new_market(&g,&p);
    assert(game_next_blind(&g)&&g.inv_n==4&&g.negative_inv==12&&inventory_limit(&g)==4);
    roundtrip(1);assert(use_item(&g,&p,1,0)&&g.negative_inv==6&&store_item(&g,DEVIL));
    assert(sell_item(&g,1)&&g.negative_inv==2&&inventory_limit(&g)==3);
    for(int i=0;i<16;i++)assert(game_next_blind(&g));
    assert(g.inv_n==INV_MAX&&inventory_limit(&g)==INV_MAX);roundtrip(1);
    assert(sell_item(&g,31)&&sell_item(&g,0)&&g.inv_n==30);roundtrip(1);
    printf("All five Legendary Jokers, %d Soul draws, common shop exclusion, Chicot, Canio, Yorick, Triboulet and Perkeo passed.\n",drops);
}
int main(void){legacy();three_layers();items();secrets();shopping();legendaries();}

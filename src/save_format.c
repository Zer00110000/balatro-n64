#include "save_format.h"
#include <string.h>
static void put(uint8_t **p,uint64_t v,int n){for(int i=n-1;i>=0;i--)*(*p)++=v>>(i*8);}
static uint64_t get(const uint8_t **p,int n){uint64_t v=0;while(n--)v=v<<8|*(*p)++;return v;}
uint32_t save_crc32(const uint8_t *p,size_t n){uint32_t c=~0u;while(n--){c^=*p++;for(int j=0;j<8;j++)c=(c>>1)^((c&1)?0xedb88320u:0);}return ~c;}
static uint32_t crc(const uint8_t *p,size_t n){uint8_t b[SAVE_RECORD_SIZE];memcpy(b,p,n);memset(b+12,0,4);return save_crc32(b,n);}
/* Wire fields are big-endian and independent of the host ABI. Variable-length
 * rows end in deck order + packed face, enhancement, seal and edition. */
static unsigned pack_card(Card c){return c.face|(c.enh<<6)|(c.seal<<10)|(c.edition<<13);}
static Card unpack_card(unsigned v){return (Card){v&63,(v>>6)&15,(v>>10)&7,v>>13};}
static bool valid_card(Card c){return c.face<52&&c.enh<=LUCKY&&c.seal<=PURPLE_SEAL&&c.edition<=POLY;}
#define COMMON(X) X(s->settings.language,1) X(s->settings.hires,1) X(s->settings.speed,1) X(s->settings.audio,1) X(s->stage,1) X(s->has_run,1)
#define PROFILE(X) X(s->progress.unlocked,4) X(s->progress.hands_played,4) X(s->progress.blueprint_unlocked,1) X(g->rng,4)
#define STATE(X) X(g->score,8) X(g->target,8) X(g->best_hand,8) X(g->sort_by_suit,1) X(g->played_types,2) X(g->round_played_types,2) X(g->bosses_seen,1)
#define RUN(X) X(s->progress.chad,1) X(s->progress.legendary,1) X(g->canio,2) X(g->yorick,2) X(g->negative_inv,4) X(g->reward_planets,1) X(s->progress.upgrades,2) X(g->ante,1) X(g->blind,1) X(g->money,4) X(g->hands,1) X(g->discards,1) X(g->rounds_won,2) X(g->reward_blind,1) X(g->reward_hands,1) X(g->reward_interest,2) X(g->reward_cards,2) X(g->reward_jokers,2) X(g->boss,1) X(g->last_type,1) X(g->inv_n,1) X(g->last_used,1) X(g->hand_penalty,1) X(g->ecto,1) X(g->discarded,1) X(g->tarot_used,2) X(g->vouchers,4) X(g->drawn,1) X(g->hand_n,1) X(g->joker_n,1) X(g->deck_n,1)
#define MARKET(X) X(m->packs[0],1) X(m->packs[1],1) X(m->voucher,1) X(m->pack,1) X(m->n,1) X(m->picks,1) X(m->reroll,4) X(m->free_roll,1) X(m->boss_rolled,1)
#define P(v,n) put(&p,(v),n);
#define G(v,n) (v)=get(&p,n);
size_t save_encode(uint8_t *b,const SaveSnapshot *s,uint32_t generation){
    const Game *g=&s->game;const Market *m=&g->shop;
    memset(b,0,SAVE_RECORD_SIZE);uint8_t *p=b;memcpy(p,"B64S",4);p+=4;
    P(4,2)p+=2;P(generation,4)p+=4;
    COMMON(P)PROFILE(P)STATE(P)RUN(P)MARKET(P)
    P(g->first_round_type+1,1)
    for(int i=0;i<STAT_COUNT;i++)P(s->progress.stats[i],4)
    for(int i=0;i<HAND_TYPES;i++){P(g->levels[i],2)P(g->played[i],2)}
    for(int i=0;i<INV_MAX;i++)P(g->inv[i],1)
    for(int i=0;i<JOKER_CAPACITY;i++){P(g->jokers[i],1)P(g->joker_ed[i],1)}
    for(int i=0;i<HAND_CAPACITY;i++)P(g->hand[i],1)
    for(int i=0;i<4+ITEM_MAX;i++){
        const Offer *o=i<4?m->items+i:m->choices+i-4;
        P(o->kind,1)P(o->id,1)P(pack_card(o->card),2)
    }
    for(int i=0;i<g->deck_n;i++){int id=g->deck[i];P(id,1)P(pack_card(g->cards[id]),2)}
    size_t n=p-b;p=b+6;P(n,2)p=b+12;P(crc(b,n),4)return (n+7)&~7u;
}
static bool legacy(const uint8_t *p,SaveSnapshot *s){
    Game *g=&s->game;Market *m=&g->shop;game_new(g,1);
    int pack;COMMON(G)G(pack,1)PROFILE(G)
    for(int i=0;i<52;i++)G(g->deck[i],1)
    for(int i=0;i<8;i++)G(g->hand[i],1)
    int *f[]={&g->drawn,&g->hand_n,&g->joker_n,&g->ante,&g->blind,&g->money,&g->hands,&g->discards,&g->rounds_won,&g->reward_blind,&g->reward_hands,&g->reward_interest,&g->boss,&g->first_round_type};
    for(unsigned i=0;i<sizeof(f)/sizeof(f[0]);i++)*f[i]=(int32_t)get(&p,4);
    for(int i=0;i<5;i++)G(g->jokers[i],1)
    STATE(G)
    for(int i=0;i<9;i++){G(g->levels[i],2)g->played[i]=(g->played_types>>i)&1;}
    for(int i=0;i<2;i++){
        int id=(int)get(&p,1)-1;if(id>=32)return false;
        if(id>=0)m->items[i]=(Offer){.kind=JOKER_ITEM,.id=id};
    }
    G(m->reroll,4)
    if(!g->drawn)for(int i=0;i<52;i++)g->deck[i]=i;
    if(pack)m->packs[0]=CELESTIAL;
    if(s->stage==5||s->stage==13)g->hand_n=g->drawn=0;
    if(s->stage==13){
        m->pack=CELESTIAL;m->n=3;m->picks=1;
        for(int i=0;i<3;i++){
            int id=get(&p,1);if(id>=9)return false;
            m->choices[i]=(Offer){.kind=USE_ITEM,.id=PLANET+id};
        }
    }
    return pack<=1&&g->hand_n<=8&&g->joker_n<=5;
}
static bool validate(const SaveSnapshot *s){
    const Game *g=&s->game;const Market *m=&g->shop;
    if(s->settings.language>=15||s->settings.hires>1||s->settings.speed>2||s->settings.audio>1||s->has_run>1)return false;
    if(s->stage!=0&&s->stage!=1&&s->stage!=2&&s->stage!=4&&s->stage!=5&&s->stage!=13)return false;
    if(s->has_run!=(s->stage!=0)||g->deck_n<0||g->deck_n>CARD_CAP||g->drawn<0||g->drawn>g->deck_n||g->hand_n<0||g->hand_n>HAND_CAPACITY||g->hand_n>g->drawn)return false;
    if(g->joker_n<0||g->joker_n>JOKER_CAPACITY||g->ante<0||g->ante>9||g->blind<0||g->blind>2||g->money<0||g->money>100000000||g->hands<0||g->hands>6||g->discards<0||g->discards>16||g->boss<0||g->boss>=BOSS_TYPES||g->first_round_type< -1||g->first_round_type>=HAND_TYPES||g->last_type>=HAND_TYPES)return false;
    if(s->stage==2&&(!g->hand_n||!g->hands||g->target<=g->score))return false;
    if(s->progress.legendary>31||(g->inv_n<INV_MAX&&(g->negative_inv>>g->inv_n)))return false;
    if(g->hand_penalty>15||g->inv_n>inventory_limit(g)||(g->last_used!=NO_ITEM&&g->last_used>=FAMILIAR))return false;
    for(int i=0;i<g->inv_n;i++)if(g->inv[i]>=CONSUMABLE_COUNT)return false;
    for(int i=0;i<HAND_TYPES;i++)if(!g->levels[i])return false;
    for(int i=0;i<g->joker_n;i++)if(g->jokers[i]<0||g->jokers[i]>=JOKER_COUNT||g->joker_ed[i]>NEGATIVE)return false;
    uint8_t seen[CARD_CAP]={0};
    for(int i=0;i<g->deck_n;i++){
        int id=g->deck[i];if(id>=CARD_CAP||seen[id]||!valid_card(g->cards[id]))return false;
        seen[id]=i<g->drawn?1:2;
    }
    for(int i=0;i<g->hand_n;i++){
        int id=g->hand[i];if(id>=CARD_CAP||seen[id]!=1)return false;
        seen[id]=3;
    }
    if(m->pack>15||m->packs[0]>15||m->packs[1]>15||(m->voucher>VOUCHER_COUNT&&m->voucher!=NO_ITEM)||
       m->n>ITEM_MAX||m->picks>2||m->reroll<0||m->reroll>1000000)return false;
    if((s->stage==13)!=(m->pack!=0))return false;
    int available=0;
    for(int i=0;i<4+ITEM_MAX;i++){
        const Offer *o=i<4?m->items+i:m->choices+i-4;
        if(o->kind>PLAYING_ITEM||(o->kind==PLAYING_ITEM&&!valid_card(o->card))||
           (o->kind==JOKER_ITEM&&(o->id>=JOKER_COUNT||o->card.edition>NEGATIVE))||
           (o->kind==USE_ITEM&&o->id>=CONSUMABLE_COUNT))return false;
        if(i>=4&&i<4+m->n&&o->kind)available++;
    }
    return !m->pack||(m->picks>0&&available>=m->picks);
}
bool save_decode(const uint8_t *b,SaveSnapshot *out,uint32_t *serial){
    if(memcmp(b,"B64S",4))return false;
    const uint8_t *p=b+4;int version=get(&p,2);size_t n=get(&p,2);
    uint32_t generation=get(&p,4),checksum=get(&p,4);
    if(version==3?n!=214:version!=4||n<200||n>SAVE_RECORD_SIZE)return false;
    if(checksum!=crc(b,n))return false;
    SaveSnapshot tmp={0},*s=&tmp;Game *g=&s->game;Market *m=&g->shop;
    if(version==3){
        if(!legacy(p,s))return false;
    }else{
        COMMON(G)PROFILE(G)STATE(G)RUN(G)MARKET(G)
        g->first_round_type=(int)get(&p,1)-1;
        for(int i=0;i<STAT_COUNT;i++)G(s->progress.stats[i],4)
        for(int i=0;i<HAND_TYPES;i++){G(g->levels[i],2)G(g->played[i],2)}
        for(int i=0;i<INV_MAX;i++)G(g->inv[i],1)
        for(int i=0;i<JOKER_CAPACITY;i++){G(g->jokers[i],1)G(g->joker_ed[i],1)}
        for(int i=0;i<HAND_CAPACITY;i++)G(g->hand[i],1)
        for(int i=0;i<4+ITEM_MAX;i++){
            Offer *o=i<4?m->items+i:m->choices+i-4;
            G(o->kind,1)G(o->id,1)o->card=unpack_card(get(&p,2));
        }
        if(g->deck_n>CARD_CAP||(size_t)(p-b)+3*g->deck_n!=n)return false;
        for(int i=0;i<CARD_CAP;i++)g->cards[i].face=EMPTY_FACE;
        for(int i=0;i<g->deck_n;i++){
            int id=get(&p,1);if(id>=CARD_CAP)return false;
            g->deck[i]=id;g->cards[id]=unpack_card(get(&p,2));
        }
    }
    if(!validate(s))return false;
    *out=*s;*serial=generation;return true;
}

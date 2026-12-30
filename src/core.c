/* Platform independent rules for the supplied PC 1.0.1o data.
 * The original rank histogram approach came from GBALATRO d28bae3. */
#include "core.h"
#include <string.h>
#include <limits.h>
static const uint16_t BASE_CHIPS[]={5,10,20,30,30,35,40,60,100,120,140,160};
static const uint16_t BASE_MULT[]={1,2,2,3,4,4,4,7,8,12,14,16};
static const uint16_t LEVEL_CHIPS[]={10,15,20,20,30,15,25,30,40,35,40,50},LEVEL_MULT[]={1,1,1,2,3,2,2,3,4,3,4,3};
static const uint32_t ANTE_BASE[]={100,300,800,2000,5000,11000,20000,35000,50000};
static uint64_t add(uint64_t a,uint64_t b){return a>UINT64_MAX-b?UINT64_MAX:a+b;}
int mask_count(Mask m){int n=0;for(;m;m>>=1)n+=m&1;return n;}
int card_value(uint8_t c){int r=c%13;return r==12?11:r>=8?10:r+2;}
uint32_t hand_base_chips(const Game *g,int t){return BASE_CHIPS[t]+(uint32_t)(g->levels[t]?g->levels[t]-1:0)*LEVEL_CHIPS[t];}
uint32_t hand_base_mult(const Game *g,int t){return BASE_MULT[t]+(uint32_t)(g->levels[t]?g->levels[t]-1:0)*LEVEL_MULT[t];}
int hand_level_chips(int t){return LEVEL_CHIPS[t];}
int hand_level_mult(int t){return LEVEL_MULT[t];}
bool game_level_up(Game *g,int t){if(t<0||t>=HAND_TYPES||g->levels[t]==UINT16_MAX)return false;g->levels[t]++;return true;}
uint64_t blind_target(const Game *g,int b){
    static const int m[]={2,4,2,1,2,2,2,6};
    return (uint64_t)ANTE_BASE[hard_limit(g->ante,8)]*(b==0?2:b==1?3:joker_count(g,JK_CHICOT)?4:2*m[g->boss])/2;
}
static void choose_boss(Game *g,int avoid){
    if(g->ante==8){g->boss=BOSS_VESSEL;return;}
    static const int first[]={1,2,2,2,1,3,2};int ids[7],n=0;
    for(int pass=0;pass<2&&!n;pass++)for(int i=0;i<7;i++)
        if(i!=avoid&&(g->ante>=first[i]||(!g->ante&&first[i]==1))&&
           (pass||!(g->bosses_seen&(1u<<i))))ids[n++]=i;
    g->boss=ids[game_random(g)%n];g->bosses_seen|=1u<<g->boss;
}
bool reroll_boss(Game *g){
    if(g->ante==8||!voucher(g,DIRECTOR)||g->money<10||(g->shop.boss_rolled&&!voucher(g,RETCON)))return false;
    choose_boss(g,g->boss);g->money-=10;g->shop.boss_rolled=true;return true;
}
int joker_count(const Game *g,int id){
    int n=0;for(int i=0;i<g->joker_n;i++)n+=g->jokers[i]==id;
    return n;
}
int effective_joker(const Game *g,int i){
    while(i<g->joker_n&&g->jokers[i]==JK_BLUEPRINT)i++;
    return i<g->joker_n?g->jokers[i]:-1;
}
static int copies(const Game *g,int jk){
    int n=0;for(int i=0;i<g->joker_n;i++)n+=effective_joker(g,i)==jk;
    return n;
}
int enhancement_count(const Game *g,int enh){
    int count=0;
    for(int i=0;i<g->deck_n;i++)count+=g->cards[g->deck[i]].enh==enh;
    return count;
}
int joker_limit(const Game *g){
    int limit=5+voucher(g,ANTIMATTER);
    for(int i=0;i<g->joker_n;i++)limit+=g->joker_ed[i]==NEGATIVE;
    return hard_limit(limit,JOKER_CAPACITY);
}
int hand_limit(const Game *g){
    int n=8+voucher(g,BRUSH)+voucher(g,PALETTE)+joker_count(g,JK_JUGGLER)-g->hand_penalty;
    return n>0?hard_limit(n,HAND_CAPACITY):1;
}
static bool face_card(const Game *g,Card c){
    return (c.enh!=STONE&&c.face%13>=9&&c.face%13<=11)||joker_count(g,JK_PAREIDOLIA);
}
static bool matches(Card c,int suit){return c.enh==WILD||(c.enh!=STONE&&c.face/13==suit);}
static PokerHand evaluate(const Game *g,const uint8_t *ids,int n){
    PokerHand p={0};
    if(n<1||n>5)return p;
    int ranks[13]={0},suits[4]={0},groups=0,maximum=0,highest=-1,r[5];
    uint16_t bits=0;
    for(int i=0;i<n;i++){
        Card c=g?g->cards[ids[i]]:(Card){.face=ids[i]};
        if(c.face>=52)return p;
        if(c.enh==STONE){r[i]=-1;continue;}
        r[i]=c.face%13;ranks[r[i]]++;bits|=1u<<r[i];
        for(int s=0;s<4;s++)if(matches(c,s))suits[s]++;
        if(r[i]>highest)highest=r[i];
    }
    for(int i=0;i<13;i++){
        if(ranks[i]>=2)groups++;
        if(ranks[i]>maximum)maximum=ranks[i];
    }
    bool straight=false,flush=false;
    if(n==5){
        for(int i=0;i<4;i++)if(suits[i]==5)flush=true;
        for(int i=0;i<=8;i++)if((bits&(31u<<i))==(31u<<i))straight=true;
        if((bits&0x100f)==0x100f)straight=true;
    }
    p.contains=1u<<HIGH_CARD;
    if(maximum>=2)p.contains|=1u<<PAIR;
    if(groups>=2)p.contains|=1u<<TWO_PAIR;
    if(maximum>=3)p.contains|=1u<<THREE_KIND;
    if(straight)p.contains|=1u<<STRAIGHT;
    if(flush)p.contains|=1u<<FLUSH;
    if(maximum==3&&groups==2)p.contains|=1u<<FULL_HOUSE;
    if(maximum>=4)p.contains|=1u<<FOUR_KIND;
    if(straight&&flush)p.contains|=1u<<STRAIGHT_FLUSH;
    if(maximum==5)p.contains|=1u<<FIVE_KIND;
    if(flush&&(p.contains&(1u<<FULL_HOUSE)))p.contains|=1u<<FLUSH_HOUSE;
    if(flush&&maximum==5)p.contains|=1u<<FLUSH_FIVE;
    for(int i=0;i<HAND_TYPES;i++)if(p.contains&(1u<<i))p.type=(HandType)i;
    bool splash=g&&joker_count(g,JK_SPLASH);
    for(int i=0;i<n;i++){
        bool scores=true;
        if(r[i]>=0&&!splash){
            if(p.type==FOUR_KIND)scores=ranks[r[i]]==4;
            if(p.type==THREE_KIND)scores=ranks[r[i]]==3;
            if(p.type==TWO_PAIR||p.type==PAIR)scores=ranks[r[i]]>=2;
            if(p.type==HIGH_CARD)scores=r[i]==highest;
        }
        if(scores)p.scoring|=1u<<i;
    }
    p.chips=BASE_CHIPS[p.type];p.mult=BASE_MULT[p.type];return p;
}
PokerHand poker_evaluate(const uint8_t *c,int n){return evaluate(NULL,c,n);}
static void event(ScoreTrace *t,ScoreEventKind kind,int card,int joker,double amount,const Score *s){
    if(t&&t->count<SCORE_EVENTS_MAX){
        int i=t->count++;
        t->events[i]=(ScoreEvent){kind,card,joker,amount,s->chips,s->mult};
    }else if(t&&kind==SCORE_TOTAL)t->events[SCORE_EVENTS_MAX-1]=(ScoreEvent){kind,card,joker,amount,s->chips,s->mult};
}
static void contribution(Score *s,ScoreTrace *t,ScoreEventKind kind,int card,int joker,double amount){
    if(amount<=0||(kind==SCORE_X_MULT&&amount==1))return;
    if(kind==SCORE_CARD||kind==SCORE_ADD_CHIPS)s->chips=add(s->chips,(uint64_t)amount);
    else if(kind==SCORE_ADD_MULT)s->mult+=amount;
    else if(kind==SCORE_X_MULT)s->mult*=amount;
    event(t,kind,card,joker,amount,s);
}
static void cash(Game *g,Score *s,ScoreTrace *t,int i,int j,int dollars){
    g->money+=dollars;event(t,SCORE_CASH,i,j,dollars,s);
}
static void edition(Score *s,ScoreTrace *t,int i,int j,int ed){
    if(ed==FOIL)contribution(s,t,SCORE_ADD_CHIPS,i,j,50);
    if(ed==HOLO)contribution(s,t,SCORE_ADD_MULT,i,j,10);
    if(ed==POLY)contribution(s,t,SCORE_X_MULT,i,j,1.5);
}
int joker_dynamic(const Game *g,int id){
    switch(id){
        case JK_CANIO:return 1+g->canio;
        case JK_YORICK:return 1+g->yorick/23;
        case JK_ABSTRACT:return 3*g->joker_n;
        case JK_BLUE:return 2*(g->deck_n-g->drawn);
        case JK_BULL:return 2*g->money;
        case JK_FORTUNE:return g->tarot_used;
        case JK_STONE:return 25*enhancement_count(g,STONE);
        case JK_EROSION:return g->deck_n<52?4*(52-g->deck_n):0;
        case JK_STENCIL:return joker_limit(g)-g->joker_n+joker_count(g,JK_STENCIL);
        case JK_CLOUD:{
            int n=0;
            for(int i=0;i<g->deck_n;i++){
                Card c=g->cards[g->deck[i]];
                n+=c.enh!=STONE&&c.face%13==7;
            }
            return n;
        }
        default:return 0;
    }
}
/* Positive card indices refer to the played row. Held physical IDs use -2-id. */
static void score_one(Game *g,Score *s,ScoreTrace *t,int i,bool first_face){
    Card c=g->cards[s->cards[i]];int rank=c.enh==STONE?-1:c.face%13;
    contribution(s,t,SCORE_CARD,i,-1,c.enh==STONE?50:card_value(c.face));
    if(c.enh==BONUS)contribution(s,t,SCORE_ADD_CHIPS,i,-1,30);
    if(c.enh==MULT)contribution(s,t,SCORE_ADD_MULT,i,-1,4);
    if(c.enh==LUCKY){
        if(game_random(g)%5==0)contribution(s,t,SCORE_ADD_MULT,i,-1,20);
        if(game_random(g)%15==0)cash(g,s,t,i,-1,20);
    }
    if(c.seal==GOLD_SEAL)cash(g,s,t,i,-1,3);
    if(c.enh==GLASS)contribution(s,t,SCORE_X_MULT,i,-1,2);
    edition(s,t,i,-1,c.edition);
    for(int j=0;j<g->joker_n;j++){
        int chips=0,mult=0;
        switch(effective_joker(g,j)){
            case JK_GREEDY:if(matches(c,2))mult=3;break;
            case JK_LUSTY:if(matches(c,0))mult=3;break;
            case JK_WRATHFUL:if(matches(c,3))mult=3;break;
            case JK_GLUTTONOUS:if(matches(c,1))mult=3;break;
            case JK_SCARY:if(face_card(g,c))chips=30;break;
            case JK_FIBONACCI:if(rank==12||rank==0||rank==1||rank==3||rank==6)mult=8;break;
            case JK_SCHOLAR:if(rank==12){chips=20;mult=4;}break;
            case JK_EVEN:if(rank>=0&&rank<=8&&rank%2==0)mult=4;break;
            case JK_ODD:if(rank==12||(rank>=0&&rank<=7&&rank%2==1))chips=31;break;
            case JK_SMILEY:if(face_card(g,c))mult=5;break;
            case JK_WALKIE:if(rank==2||rank==8){chips=10;mult=4;}break;
            case JK_TRIBOULET:if(rank==10||rank==11)contribution(s,t,SCORE_X_MULT,i,j,2);break;
            case JK_PHOTO:if(first_face)contribution(s,t,SCORE_X_MULT,i,j,2);break;
            case JK_BUSINESS:if(face_card(g,c)&&game_random(g)%2==0)cash(g,s,t,i,j,2);break;
            case JK_EIGHT:
                if(rank==6&&g->inv_n<inventory_limit(g)&&game_random(g)%4==0){
                    store_item(g,random_tarot(g,-1));event(t,SCORE_TAROT,i,j,1,s);
                }break;
            default:break;
        }
        contribution(s,t,SCORE_ADD_CHIPS,i,j,chips);
        contribution(s,t,SCORE_ADD_MULT,i,j,mult);
    }
}
static bool held_effects(Game *g,Score *s,ScoreTrace *t,Mask selected){
    int lowest=-1,minrank=13;
    bool all_black=true;
    for(int i=0;i<g->hand_n;i++)if(!(selected&(1u<<i))){
        Card c=g->cards[g->hand[i]];
        if(!matches(c,1)&&!matches(c,3))all_black=false;
        if(c.enh!=STONE&&c.face%13<=minrank){minrank=c.face%13;lowest=i;}
    }
    for(int i=0;i<g->hand_n;i++)if(!(selected&(1u<<i))){
        int id=g->hand[i],ref=-2-id;Card c=g->cards[id];
        int repeats=1+(c.seal==RED_SEAL)+copies(g,JK_MIME);
        for(int k=0;k<repeats;k++){
            bool activated=false;
            if(c.enh==STEEL){contribution(s,t,SCORE_X_MULT,ref,-1,1.5);activated=true;}
            for(int j=0;j<g->joker_n;j++){
                int jk=effective_joker(g,j);
                if(jk==JK_BARON&&c.enh!=STONE&&c.face%13==11){contribution(s,t,SCORE_X_MULT,ref,j,1.5);activated=true;}
                if(jk==JK_FIST&&i==lowest){contribution(s,t,SCORE_ADD_MULT,ref,j,2*card_value(c.face));activated=true;}
                if(jk==JK_PARKING&&face_card(g,c)&&game_random(g)%2==0){cash(g,s,t,ref,j,1);activated=true;}
            }
            if(!activated)break;
        }
    }
    return all_black;
}
static Score calculate(Game *g,Mask selected,bool final_hand,ScoreTrace *trace){
    Score out={0};
    for(int i=0;i<g->hand_n;i++)if(selected&(1u<<i)){
        if(out.count==5)return (Score){0};
        out.cards[out.count++]=g->hand[i];
    }
    if(!out.count)return out;
    out.poker=evaluate(g,out.cards,out.count);
    int type=out.poker.type;
    out.poker.chips=hand_base_chips(g,type);out.poker.mult=hand_base_mult(g,type);
    if(game_play_error(g,selected)>1){
        event(trace,SCORE_BASE,-1,-1,0,&out);
        event(trace,SCORE_TOTAL,-1,-1,0,&out);return out;
    }
    out.chips=out.poker.chips;out.mult=out.poker.mult;
    event(trace,SCORE_BASE,-1,-1,0,&out);
    bool first=true,seen_face=false;
    for(int i=0;i<out.count;i++)if(out.poker.scoring&(1u<<i)){
        Card c=g->cards[out.cards[i]];
        bool photo=!seen_face&&face_card(g,c);
        score_one(g,&out,trace,i,photo);
        for(int j=-1;j<g->joker_n;j++){
            int jk=j<0?-1:effective_joker(g,j);
            int extra=j<0?(c.seal==RED_SEAL):jk==JK_CHAD&&first?2:
                (jk==JK_DUSK&&final_hand)||(jk==JK_HACK&&c.enh!=STONE&&c.face%13<4);
            for(int k=0;k<extra;k++){
                event(trace,SCORE_AGAIN,i,j,1,&out);score_one(g,&out,trace,i,photo);
            }
        }
        first=false;seen_face|=photo;
    }
    bool all_black=held_effects(g,&out,trace,selected);
    static const HandType conditions[5]={PAIR,THREE_KIND,TWO_PAIR,STRAIGHT,FLUSH};
    static const int type_mult[5]={8,12,10,12,10},type_chips[5]={50,100,80,100,80};
    for(int j=0;j<g->joker_n;j++){
        int id=effective_joker(g,j),chips=0,mult=0;double factor=0;
        if(g->joker_ed[j]!=POLY)edition(&out,trace,-1,j,g->joker_ed[j]);
        if(id>=JK_JOLLY&&id<=JK_DROLL){
            int k=id-JK_JOLLY;if(out.poker.contains&(1u<<conditions[k]))mult=type_mult[k];
        }else if(id>=JK_SLY&&id<=JK_CRAFTY){
            int k=id-JK_SLY;if(out.poker.contains&(1u<<conditions[k]))chips=type_chips[k];
        }else if(id>=JK_DUO&&id<=JK_TRIBE){
            static const HandType cond[5]={PAIR,THREE_KIND,FOUR_KIND,STRAIGHT,FLUSH};
            static const int factors[5]={2,3,4,3,2};
            int k=id-JK_DUO;if(out.poker.contains&(1u<<cond[k]))factor=factors[k];
        }else switch(id){
            case JK_JOKER:mult=4;break;
            case JK_HALF:if(out.count<=3)mult=20;break;
            case JK_BANNER:chips=30*g->discards;break;
            case JK_ABSTRACT:case JK_EROSION:case JK_FORTUNE:mult=joker_dynamic(g,id);break;
            case JK_BLUE:case JK_STONE:case JK_BULL:chips=joker_dynamic(g,id);break;
            case JK_BLACKBOARD:if(all_black)factor=3;break;
            case JK_ACROBAT:if(final_hand)factor=3;break;
            case JK_CANIO:case JK_YORICK:case JK_STENCIL:factor=joker_dynamic(g,id);break;
            case JK_STEEL:factor=1+.2*enhancement_count(g,STEEL);break;
            case JK_SHARP:if(g->round_played_types&(1u<<type))factor=3;break;
            case JK_SUPERNOVA:mult=g->played[type]+1;break;
            case JK_SUMMIT:if(!g->discards)mult=15;break;
            default:break;
        }
        contribution(&out,trace,SCORE_ADD_CHIPS,-1,j,chips);
        contribution(&out,trace,SCORE_ADD_MULT,-1,j,mult);
        contribution(&out,trace,SCORE_X_MULT,-1,j,factor);
        if(g->joker_ed[j]==POLY)edition(&out,trace,-1,j,POLY);
    }
    if(voucher(g,OBSERVATORY))for(int i=0;i<g->inv_n;i++)
        if(g->inv[i]==PLANET+type)contribution(&out,trace,SCORE_X_MULT,-1,-1,1.5);
    for(int i=0;i<out.count;i++)if((out.poker.scoring&(1u<<i))&&g->cards[out.cards[i]].enh==GLASS&&game_random(g)%4==0){
        out.broken|=1u<<i;event(trace,SCORE_BREAK,i,-1,1,&out);
    }
    double total=out.chips*out.mult;
    out.total=total>=(double)UINT64_MAX?UINT64_MAX:(uint64_t)total;
    event(trace,SCORE_TOTAL,-1,-1,out.total,&out);return out;
}
/* Preview and trace include random effects but never advance the live RNG. */
Score game_score(const Game *g,Mask selected,bool last){Game copy=*g;return calculate(&copy,selected,last,0);}
void game_score_trace(const Game *g,Mask selected,bool last,ScoreTrace *t){
    Game copy=*g;t->count=0;t->result=calculate(&copy,selected,last,t);
}
void progress_new(Progress *p){
    *p=(Progress){.unlocked=0xffffffffu & ~(0x1fu<<JK_DUO) & ~(1u<<JK_ACROBAT)};
}
bool progress_unlocked(const Progress *p,int id){
    if(id<0||id>=JOKER_COUNT)return false;
    if(id<32)return !!(p->unlocked&(1u<<id));
    if(id>=JK_CANIO)return !!(p->legendary&(1u<<(id-JK_CANIO)));
    if(id==JK_BLUEPRINT)return p->blueprint_unlocked;
    if(id==JK_CHAD)return p->chad;
    return true;
}
uint32_t progress_check(Progress *p,const Game *g,bool won){
    uint32_t previous=p->unlocked;
    if(p->hands_played>=200)p->unlocked|=1u<<JK_ACROBAT;
    if(won){
        static const HandType avoided[]={PAIR,THREE_KIND,FOUR_KIND,STRAIGHT,FLUSH};
        for(int i=0;i<5;i++)if(!(g->played_types&(1u<<avoided[i])))p->unlocked|=1u<<(JK_DUO+i);
        p->blueprint_unlocked=true;
    }
    return p->unlocked&~previous;
}
bool title_can_replace(bool blueprint,int locked){return blueprint&&locked>0;}

uint32_t game_random(Game *g){
    uint32_t x=g->rng;if(!x)x=0x61892341u;
    x^=x<<13;x^=x>>17;x^=x<<5;return g->rng=x;
}
void game_new(Game *g,uint32_t seed){
    memset(g,0,sizeof(*g));g->rng=seed;g->ante=1;g->money=4;g->first_round_type=-1;
    g->shop.voucher=NO_ITEM;g->last_used=NO_ITEM;g->deck_n=DECK_SIZE;
    for(int i=0;i<HAND_TYPES;i++)g->levels[i]=1;
    for(int i=0;i<CARD_CAP;i++){g->cards[i].face=i<52?i:EMPTY_FACE;g->deck[i]=i;}
    choose_boss(g,-1);
}
int add_card(Game *g,Card c,bool in_hand){
    if(g->deck_n>=CARD_CAP||c.face>=52||(in_hand&&g->hand_n==HAND_CAPACITY))return -1;
    int id=0;while(id<CARD_CAP&&g->cards[id].face!=EMPTY_FACE)id++;
    if(id==CARD_CAP)return -1;
    g->cards[id]=c;
    if(in_hand){
        memmove(g->deck+g->drawn+1,g->deck+g->drawn,g->deck_n-g->drawn);
        g->deck[g->drawn++]=id;g->hand[g->hand_n++]=id;
    }else g->deck[g->deck_n]=id;
    g->deck_n++;return id;
}
void destroy_card(Game *g,int id){
    for(int i=0;i<g->deck_n;i++)if(g->deck[i]==id){
        if(joker_count(g,JK_CANIO)&&face_card(g,g->cards[id]))g->canio++;
        memmove(g->deck+i,g->deck+i+1,g->deck_n-i-1);
        if(i<g->drawn)g->drawn--;
        g->deck_n--;g->cards[id].face=EMPTY_FACE;break;
    }
    for(int i=0;i<g->hand_n;i++)if(g->hand[i]==id){
        memmove(g->hand+i,g->hand+i+1,g->hand_n-i-1);g->hand_n--;break;
    }
}
void refill(Game *g){
    int cap=hand_limit(g)-(g->blind==2&&g->boss==BOSS_MANACLE&&!joker_count(g,JK_CHICOT));
    if(cap<1)cap=1;
    while(g->hand_n<cap&&g->drawn<g->deck_n)g->hand[g->hand_n++]=g->deck[g->drawn++];
    game_sort(g,g->sort_by_suit);
}
void shuffle_deck(Game *g){
    g->drawn=g->hand_n=0;
    for(int i=g->deck_n-1;i>0;i--){int j=game_random(g)%(i+1);uint8_t t=g->deck[i];g->deck[i]=g->deck[j];g->deck[j]=t;}
}
void game_begin_round(Game *g){
    g->score=0;g->hands=g->blind==2&&g->boss==BOSS_NEEDLE&&!joker_count(g,JK_CHICOT)?1:4+voucher(g,GRABBER)+voucher(g,NACHO)-voucher(g,HIEROGLYPH);
    g->discards=g->blind==2&&g->boss==BOSS_WATER&&!joker_count(g,JK_CHICOT)?0:4+voucher(g,WASTEFUL)+voucher(g,RECYCLOMANCY)-voucher(g,PETROGLYPH)+joker_count(g,JK_DRUNKARD);
    g->discarded=0;g->reward_cards=0;g->round_played_types=0;g->first_round_type=-1;g->target=blind_target(g,g->blind);
    shuffle_deck(g);refill(g);
}
static void remove_selected(Game *g,Mask selected){
    int n=0;for(int i=0;i<g->hand_n;i++)if(!(selected&(1u<<i)))g->hand[n++]=g->hand[i];
    g->hand_n=n;
}
int game_play_error(const Game *g,Mask selected){
    selected&=(1u<<g->hand_n)-1;int n=mask_count(selected);
    if(n<1||n>5||g->hands<=0||g->score>=g->target)return 1;
    if(g->blind!=2||joker_count(g,JK_CHICOT))return 0;
    uint8_t c[5];int k=0;for(int i=0;i<g->hand_n;i++)if(selected&(1u<<i)&&k<5)c[k++]=g->hand[i];
    int t=evaluate(g,c,n).type;
    if(g->boss==BOSS_PSYCHIC&&n!=5)return 2;
    if(g->boss==BOSS_EYE&&(g->round_played_types&(1u<<t)))return 3;
    if(g->boss==BOSS_MOUTH&&g->first_round_type>=0&&g->first_round_type!=t)return 4;
    return 0;
}
bool game_play(Game *g,Mask selected,Score *out){
    selected&=(1u<<g->hand_n)-1;
    if(game_play_error(g,selected)==1)return false;
    *out=calculate(g,selected,g->hands==1,NULL);g->hands--;
    g->last_type=out->poker.type;g->played[g->last_type]++;
    g->played_types|=1u<<out->poker.type;g->round_played_types|=1u<<out->poker.type;
    if(g->first_round_type<0)g->first_round_type=out->poker.type;
    g->score=add(g->score,out->total);
    if(out->total>g->best_hand)g->best_hand=out->total;
    remove_selected(g,selected);
    for(int i=0;i<out->count;i++)if(out->broken&(1u<<i))destroy_card(g,out->cards[i]);
    if(g->score<g->target&&g->hands)refill(g);
    return true;
}
bool game_discard(Game *g,Mask selected){
    selected&=(1u<<g->hand_n)-1;
    int n=mask_count(selected);if(n<1||n>5||g->discards<=0)return false;
    int faces=0,last=-1;
    bool trade=n==1&&!g->discarded&&joker_count(g,JK_TRADING);
    for(int i=0;i<g->hand_n;i++)if(selected&(1u<<i)){
        last=g->hand[i];Card c=g->cards[last];faces+=face_card(g,c);
        if(!trade&&c.seal==PURPLE_SEAL&&g->inv_n<inventory_limit(g))store_item(g,random_tarot(g,-1));
    }
    if(faces>=3)g->money+=5*copies(g,JK_FACELESS);
    if(joker_count(g,JK_YORICK))g->yorick+=n;
    g->discards--;g->discarded+=n;remove_selected(g,selected);
    if(trade){destroy_card(g,last);g->money+=3;}
    refill(g);return true;
}
static int sort_key(Card c,bool suit){
    static const int order[4]={3,2,1,4};
    if(c.enh==STONE)return -1;
    return suit?order[c.face/13]*13+c.face%13:(c.face%13)*4+order[c.face/13];
}
void game_sort(Game *g,bool by_suit){
    g->sort_by_suit=by_suit;
    for(int i=1;i<g->hand_n;i++){
        uint8_t c=g->hand[i];int key=sort_key(g->cards[c],by_suit),j=i-1;
        while(j>=0&&sort_key(g->cards[g->hand[j]],by_suit)<key){g->hand[j+1]=g->hand[j];j--;}
        g->hand[j+1]=c;
    }
}
void game_reward(Game *g){
    g->reward_cards=0;g->reward_jokers=0;g->reward_planets=0;
    for(int i=0;i<g->hand_n;i++){
        Card c=g->cards[g->hand[i]];int repeats=1+(c.seal==RED_SEAL)+copies(g,JK_MIME);
        if(c.enh==GOLD_CARD)g->reward_cards+=3*repeats;
        if(c.seal==BLUE_SEAL)while(repeats-->0)if(store_item(g,PLANET+g->last_type))g->reward_planets++;
    }
    g->money+=g->reward_cards;
    g->reward_blind=g->blind==2&&g->boss==BOSS_VESSEL?8:3+g->blind;g->reward_hands=g->hands;
    int cap=voucher(g,TREE)?20:voucher(g,SEED_MONEY)?10:5;
    g->reward_interest=hard_limit(g->money/5,cap)*(1+joker_count(g,JK_MOON));
    g->reward_jokers=4*joker_count(g,JK_GOLDEN)+joker_dynamic(g,JK_CLOUD)*joker_count(g,JK_CLOUD);
    if(!g->discarded)g->reward_jokers+=2*g->discards*joker_count(g,JK_DELAYED);
    g->money+=g->reward_blind+g->reward_hands+g->reward_interest+g->reward_jokers;g->rounds_won++;
}
bool game_next_blind(Game *g){
    /* A Negative copy occupies its own slot. Snapshot the initial pool so
     * Blueprint copies resolve even as the inventory grows. */
    int pool=g->inv_n,repeats=copies(g,JK_PERKEO);
    for(int k=0;pool&&k<repeats&&g->inv_n<INV_MAX;k++){
        unsigned pick=game_random(g)%pool;
        g->negative_inv|=1u<<g->inv_n;
        g->inv[g->inv_n++]=g->inv[pick];
    }
    if(++g->blind==3){
        g->blind=0;g->ante++;g->shop.voucher=NO_ITEM;g->shop.boss_rolled=false;
        if(g->ante<=8)choose_boss(g,-1);
    }
    return g->ante<=8;
}
bool game_buy(Game *g,int joker,int price){
    if(joker<0||joker>=JOKER_COUNT||price<0||price>g->money||g->joker_n>=joker_limit(g)||joker_count(g,joker))return false;
    g->joker_ed[g->joker_n]=0;g->jokers[g->joker_n++]=joker;g->money-=price;return true;
}
bool game_sell(Game *g,int slot,int price){
    if(slot<0||slot>=g->joker_n||price<0)return false;
    memmove(&g->jokers[slot],&g->jokers[slot+1],(g->joker_n-slot-1)*sizeof(int));
    memmove(g->joker_ed+slot,g->joker_ed+slot+1,g->joker_n-slot-1);
    g->joker_n--;g->money+=price;return true;
}

#include "core.h"
#include "data.h"
#include <string.h>
/* Ante stock belongs to the run. Vouchers already unlocked belong to the
 * profile and still require their first tier in the current run. */
void update_unlocks(Progress *p,const Game *g){
    int shiny=0;
    for(int i=0;i<g->joker_n;i++)shiny+=g->joker_ed[i]!=0;
    const uint32_t *s=p->stats;
    const bool triggers[]={
        s[SPENT]>=2500,mask_count(g->vouchers)+mask_count(g->vouchers>>16)>=10,
        shiny>=5,s[REROLLS]>=100,s[ARCANA_OPENED]>=25,s[CELESTIAL_OPENED]>=25,
        s[PLAYED]>=2500,s[DISCARDED]>=2500,s[TAROTS_BOUGHT]>=50,s[PLANETS_BOUGHT]>=50,
        s[INTEREST_STREAK]>=10,s[BLANKS]>=10,s[CARDS_BOUGHT]>=20,g->ante>=12,
        false,hand_limit(g)<=5
    };
    for(int i=0;i<16;i++)if(triggers[i])p->upgrades|=1u<<i;
}
void count_round_stats(Progress *p,const Game *g){
    if(g->blind==2&&g->last_type==HIGH_CARD)p->chad=true;
    int cap=voucher(g,TREE)?20:voucher(g,SEED_MONEY)?10:5;
    if(g->reward_interest==cap*(1+joker_count(g,JK_MOON)))p->stats[INTEREST_STREAK]++;
    else p->stats[INTEREST_STREAK]=0;
    update_unlocks(p,g);
}
static int pick(Game *g,int n){return n?(int)(game_random(g)%n):0;}
static bool held(const Game *g,int id){
    for(int i=0;i<g->inv_n;i++)if(g->inv[i]==id)return true;
    return false;
}
static bool contains(const Offer *o,int n,int k,int id){
    for(int i=0;i<n;i++)if(o[i].kind==k&&o[i].id==id)return true;
    return false;
}
static int choose_use(Game *g,int first,int end,const Offer *offers,int n,int avoid){
    int ids[CONSUMABLE_COUNT],count=0;
    for(int i=first;i<end;i++)if(i!=avoid&&!held(g,i)&&
        !contains(offers,n,USE_ITEM,i)&&(i<PLANET||i>=FAMILIAR||planet_visible(g,i-PLANET)))ids[count++]=i;
    return count?ids[pick(g,count)]:first;
}
int random_tarot(Game *g,int avoid){return choose_use(g,0,TAROT_COUNT,NULL,0,avoid);}
bool store_item(Game *g,int id){
    if(id<0||id>=CONSUMABLE_COUNT||g->inv_n>=inventory_limit(g))return false;
    g->inv[g->inv_n++]=id;return true;
}
static int roll_edition(Game *g,int mod,bool joker){
    int r=pick(g,1000),rate=mod*(voucher(g,GLOW)?4:voucher(g,HONE)?2:1);
    return joker&&r<3*mod?NEGATIVE:r<6*rate?POLY:r<20*rate?HOLO:r<40*rate?FOIL:BASE;
}
static int guaranteed(Game *g){int r=pick(g,100);return r<15?POLY:r<50?HOLO:FOIL;}
static Card standard(Game *g,bool special){
    Card c={.face=pick(g,52)};
    if(special){
        if(pick(g,100)<40)c.enh=1+pick(g,8);
        c.edition=roll_edition(g,2,false);
        if(pick(g,100)<20)c.seal=1+pick(g,4);
    }
    return c;
}
static Offer roll_joker(Game *g,const Progress *p,const Offer *offers,int n,bool rare){
    int r=pick(g,100),tier=rare?3:r<70?1:r<95?2:3;
    int ids[JOKER_COUNT],count=0;
    for(int pass=0;pass<2&&!count;pass++){
        for(int id=0;id<JK_CANIO;id++){
            if((!pass||rare)&&JOKER_DATA[id].rarity!=tier)continue;
            if(!progress_unlocked(p,id)||joker_count(g,id)||contains(offers,n,JOKER_ITEM,id))continue;
            if(g->shop.pack&&contains(g->shop.items,shop_slots(g),JOKER_ITEM,id))continue;
            if(id==JK_STEEL&&!enhancement_count(g,STEEL))continue;
            if(id==JK_STONE&&!enhancement_count(g,STONE))continue;
            ids[count++]=id;
        }
    }
    if(!count)return (Offer){0};
    Offer offer={.kind=JOKER_ITEM,.id=ids[pick(g,count)]};
    offer.card.edition=roll_edition(g,1,true);return offer;
}
static bool receive_joker(Game *g,Offer o){
    if(o.kind!=JOKER_ITEM||o.id>=JOKER_COUNT||g->joker_n==JOKER_CAPACITY||
       (g->joker_n>=joker_limit(g)&&o.card.edition!=NEGATIVE))return false;
    g->joker_ed[g->joker_n]=o.card.edition;g->jokers[g->joker_n++]=o.id;
    return true;
}
static int discount(const Game *g,int price){
    int v=price*(voucher(g,LIQUIDATION)?50:voucher(g,SALE)?75:100)/100;return v>0?v:1;
}
static int surcharge(int ed){return ed==FOIL?2:ed==HOLO?3:ed?5:0;}
int offer_price(const Game *g,Offer o){
    if(o.kind==SOLD)return 0;
    int price=o.kind==JOKER_ITEM?JOKER_DATA[o.id].cost:o.kind==USE_ITEM&&o.id>=FAMILIAR?4:o.kind==PLAYING_ITEM?1:3;
    return discount(g,price+surcharge(o.card.edition));
}
int pack_price(const Game *g,int pack){return pack?discount(g,4+2*((pack-1)/5)):0;}
int sale_value(const Game *g,int i){
    int price=discount(g,JOKER_DATA[g->jokers[i]].cost+surcharge(g->joker_ed[i]))/2;
    return price>0?price:1;
}
static Offer slot(Game *g,Progress *p,int n){
    int tarot=voucher(g,TAROT_TYCOON)?80:voucher(g,TAROT_MERCHANT)?24:10;
    int planet=voucher(g,PLANET_TYCOON)?80:voucher(g,PLANET_MERCHANT)?24:10;
    int roll=pick(g,200+tarot+planet+40*voucher(g,MAGIC_TRICK));
    if(roll<200)return roll_joker(g,p,g->shop.items,n,false);
    if(roll<200+tarot)return (Offer){.kind=USE_ITEM,.id=choose_use(g,0,TAROT_COUNT,g->shop.items,n,-1)};
    if(roll<200+tarot+planet)return (Offer){.kind=USE_ITEM,.id=choose_use(g,PLANET,FAMILIAR,g->shop.items,n,-1)};
    return (Offer){.kind=PLAYING_ITEM,.card=standard(g,voucher(g,ILLUSION))};
}
static int roll_pack(Game *g){
    /* Normal / Jumbo / Mega IDs are stored contiguously by size. */
    static const int weight[]={400,400,400,60,120,200,200,200,30,60,50,50,50,7,15};
    int sum=0;for(int i=0;i<15;i++)sum+=weight[i];
    int r=pick(g,sum);for(int i=0;i<15;i++){r-=weight[i];if(r<0)return i+1;}
    return ARCANA;
}
static int reroll_base(const Game *g){return 5-2*voucher(g,SURPLUS)-2*voucher(g,GLUT);}
void new_market(Game *g,Progress *p){
    Market *m=&g->shop;
    g->hand_n=0;g->drawn=0;m->pack=m->picks=m->n=0;
    m->reroll=reroll_base(g);m->free_roll=joker_count(g,JK_CHAOS)>0;
    if(m->voucher==NO_ITEM){
        int ids[VOUCHER_COUNT],n=0;
        for(int i=0;i<VOUCHER_COUNT;i++)if(!voucher(g,i)&&(i<16||
            (voucher(g,i-16)&&(p->upgrades&(1u<<(i-16))))))ids[n++]=i;
        m->voucher=n?ids[pick(g,n)]:VOUCHER_COUNT;
    }
    for(int i=0;i<shop_slots(g);i++)m->items[i]=slot(g,p,i);
    /* Give a new player an early route into deck editing on the cartridge. */
    m->packs[0]=g->rounds_won==1?BUFFOON:roll_pack(g);
    m->packs[1]=g->rounds_won==1?ARCANA:roll_pack(g);
}
bool market_reroll(Game *g,Progress *p){
    Market *m=&g->shop;
    if(!m->free_roll&&g->money<m->reroll)return false;
    if(!m->free_roll){p->stats[SPENT]+=m->reroll;g->money-=m->reroll++;}
    m->free_roll=false;p->stats[REROLLS]++;
    for(int i=0;i<shop_slots(g);i++)m->items[i]=slot(g,p,i);
    update_unlocks(p,g);return true;
}
bool buy_offer(Game *g,Progress *p,int i){
    if(i<0||i>=shop_slots(g))return false;
    Offer o=g->shop.items[i];int price=offer_price(g,o);
    if(o.kind==SOLD||price>g->money)return false;
    if(o.kind==JOKER_ITEM){
        if(!receive_joker(g,o))return false;
        if(o.id==JK_CHAOS)g->shop.free_roll=true;
    }else if(o.kind==USE_ITEM){
        if(!store_item(g,o.id))return false;
        p->stats[o.id<TAROT_COUNT?TAROTS_BOUGHT:PLANETS_BOUGHT]++;
    }else{
        if(add_card(g,o.card,false)<0)return false;
        p->stats[CARDS_BOUGHT]++;
    }
    g->money-=price;p->stats[SPENT]+=price;g->shop.items[i].kind=SOLD;
    update_unlocks(p,g);return true;
}
bool redeem(Game *g,Progress *p){
    int v=g->shop.voucher;
    if(v>=VOUCHER_COUNT||g->money<10||voucher(g,v)||
       (v>=16&&(!voucher(g,v-16)||!(p->upgrades&(1u<<(v-16))))))return false;
    if((v==HIEROGLYPH||v==PETROGLYPH)&&!g->ante)return false;
    g->money-=10;p->stats[SPENT]+=10;g->vouchers|=1u<<v;
    g->shop.voucher=VOUCHER_COUNT;
    if(v==OVERSTOCK||v==OVERSTOCK_PLUS){int i=shop_slots(g)-1;g->shop.items[i]=slot(g,p,i);}
    if(v==SURPLUS||v==GLUT)g->shop.reroll-=2;
    if(v==BLANK)p->stats[BLANKS]++;
    if(v==HIEROGLYPH||v==PETROGLYPH)g->ante--;
    update_unlocks(p,g);return true;
}
static int top_hand(const Game *g){
    int result=0;for(int i=1;i<HAND_TYPES;i++)if(g->played[i]>=g->played[result]&&planet_visible(g,i))result=i;
    return result;
}
bool open_pack(Game *g,Progress *p,int i){
    Market *m=&g->shop;
    if(i<0||i>1||!m->packs[i]||m->pack)return false;
    int pack=m->packs[i],price=pack_price(g,pack);
    if(price>g->money)return false;
    g->money-=price;p->stats[SPENT]+=price;m->packs[i]=0;
    int size=(pack-1)/5,kind=(pack-1)%5+1;
    m->pack=pack;m->picks=size==2?2:1;
    m->n=(kind==SPECTRAL||kind==BUFFOON?2:3)+(size?2:0);
    if(kind==ARCANA||kind==SPECTRAL){
        shuffle_deck(g);
        int limit=hard_limit(hand_limit(g),g->deck_n);
        while(g->hand_n<limit)g->hand[g->hand_n++]=g->deck[g->drawn++];
        game_sort(g,g->sort_by_suit);
    }
    for(int k=0;k<m->n;k++){
        Offer o={.kind=USE_ITEM};
        if(kind==STANDARD){o.kind=PLAYING_ITEM;o.card=standard(g,true);}
        else if(kind==BUFFOON)o=roll_joker(g,p,m->choices,k,false);
        else if(kind==CELESTIAL&&k==0&&voucher(g,TELESCOPE))o.id=PLANET+top_hand(g);
        else if((kind==CELESTIAL||kind==SPECTRAL)&&pick(g,1000)<3&&!contains(m->choices,k,USE_ITEM,BLACK_HOLE))o.id=BLACK_HOLE;
        else if((kind==ARCANA||kind==SPECTRAL)&&pick(g,1000)<3&&!contains(m->choices,k,USE_ITEM,SOUL))o.id=SOUL;
        else if(kind==CELESTIAL)o.id=choose_use(g,PLANET,FAMILIAR,m->choices,k,-1);
        else if(kind==SPECTRAL||(kind==ARCANA&&voucher(g,OMEN)&&pick(g,5)==0))o.id=choose_use(g,FAMILIAR,BLACK_HOLE,m->choices,k,-1);
        else o.id=choose_use(g,0,TAROT_COUNT,m->choices,k,-1);
        m->choices[k]=o;
    }
    update_unlocks(p,g);return true;
}
void leave_pack(Game *g){
    g->shop.pack=g->shop.n=g->shop.picks=0;g->hand_n=0;g->drawn=0;
}
int target_count(int id){
    switch(id){
        case STAR:case MOON:case SUN:case WORLD:return 3;
        case MAGICIAN:case EMPRESS:case HIEROPHANT:case STRENGTH:case HANGED:case DEATH:return 2;
        case LOVERS:case CHARIOT:case JUSTICE:case DEVIL:case TOWER:case TALISMAN:case AURA:
        case DEJA_VU:case TRANCE:case MEDIUM:case CRYPTID:return 1;
        default:return 0;
    }
}
static bool effect(Game *g,const Progress *p,int id,Mask selected){
    if(id<0||id>=CONSUMABLE_COUNT)return false;
    int ids[3]={0},n=0,limit=target_count(id);
    selected&=(1u<<g->hand_n)-1;
    if(limit){
        n=mask_count(selected);if(!n||n>limit||(id==DEATH&&n!=2))return false;
        int k=0;for(int i=0;i<g->hand_n&&k<3;i++)if(selected&(1u<<i))ids[k++]=g->hand[i];
    }
    Card *a=&g->cards[ids[0]];
    static const uint8_t enhancements[TAROT_COUNT]={[MAGICIAN]=LUCKY,[EMPRESS]=MULT,[HIEROPHANT]=BONUS,
        [LOVERS]=WILD,[CHARIOT]=STEEL,[JUSTICE]=GLASS,[DEVIL]=GOLD_CARD,[TOWER]=STONE};
    if(id>=PLANET&&id<FAMILIAR){
        if(!game_level_up(g,id-PLANET))return false;
    }else if(id<TAROT_COUNT&&enhancements[id]){
        for(int i=0;i<n;i++)g->cards[ids[i]].enh=enhancements[id];
    }else switch(id){
        case FOOL:if(g->last_used>=FAMILIAR||g->last_used==FOOL||!store_item(g,g->last_used))return false;break;
        case PRIESTESS:case EMPEROR:
            if(g->inv_n>=inventory_limit(g))return false;
            for(int i=0;i<2&&g->inv_n<inventory_limit(g);i++){
                int new_id=id==EMPEROR?random_tarot(g,id):choose_use(g,PLANET,FAMILIAR,NULL,0,-1);
                store_item(g,new_id);
            }break;
        case HERMIT:g->money+=hard_limit(g->money,20);break;
        case WHEEL:case ECTOPLASM:case HEX:{
            int eligible[JOKER_CAPACITY],k=0;
            for(int i=0;i<g->joker_n;i++)if(!g->joker_ed[i])eligible[k++]=i;
            if(!k)return false;
            if(id==WHEEL&&pick(g,4))break;
            int j=eligible[pick(g,k)];
            if(id==ECTOPLASM){
                if(hand_limit(g)<=g->ecto+1)return false;
                g->joker_ed[j]=NEGATIVE;g->hand_penalty+=++g->ecto;
            }else if(id==HEX){
                g->jokers[0]=g->jokers[j];g->joker_ed[0]=POLY;g->joker_n=1;
            }else g->joker_ed[j]=guaranteed(g);
            break;
        }
        case STRENGTH:
            for(int i=0;i<n;i++){Card *c=&g->cards[ids[i]];c->face=(c->face/13)*13+(c->face+1)%13;}break;
        case HANGED:
            if(n>=g->deck_n)return false;
            for(int i=0;i<n;i++)destroy_card(g,ids[i]);
            break;
        case DEATH:*a=g->cards[ids[1]];break;
        case TEMPERANCE:{
            int cash=0;for(int i=0;i<g->joker_n;i++)cash+=sale_value(g,i);
            g->money+=hard_limit(cash,50);break;
        }
        case STAR:case MOON:case SUN:case WORLD:{
            int suit=id==STAR?2:id==MOON?1:id==SUN?0:3;
            for(int i=0;i<n;i++){Card *c=&g->cards[ids[i]];c->face=suit*13+c->face%13;}
            break;
        }
        case JUDGEMENT:case WRAITH:{
            if(g->joker_n>=joker_limit(g))return false;
            Offer o=roll_joker(g,p,NULL,0,id==WRAITH);
            if(!receive_joker(g,o))return false;
            if(id==WRAITH)g->money=0;
            break;
        }
        case TALISMAN:case DEJA_VU:case TRANCE:case MEDIUM:
            a->seal=id==TALISMAN?GOLD_SEAL:id==DEJA_VU?RED_SEAL:id==TRANCE?BLUE_SEAL:PURPLE_SEAL;break;
        case AURA:if(a->edition)return false;a->edition=guaranteed(g);break;
        case CRYPTID:{
            Card copy=*a;
            if(add_card(g,copy,true)<0||add_card(g,copy,true)<0)return false;
            break;
        }
        case SIGIL:case OUIJA:{
            if(g->hand_n<2||(id==OUIJA&&hand_limit(g)<=1))return false;
            int value=pick(g,id==SIGIL?4:13);
            for(int i=0;i<g->hand_n;i++){
                Card *c=&g->cards[g->hand[i]];
                c->face=id==SIGIL?value*13+c->face%13:c->face/13*13+value;
            }
            if(id==OUIJA)g->hand_penalty++;
            break;
        }
        case IMMOLATE:{
            if(g->hand_n<2)return false;
            int count=hard_limit(5,g->hand_n);
            if(count==g->deck_n)return false;
            for(int i=0;i<count;i++)destroy_card(g,g->hand[pick(g,g->hand_n)]);
            g->money+=20;break;
        }
        case FAMILIAR:case GRIM:case INCANTATION:{
            if(g->hand_n<2)return false;
            destroy_card(g,g->hand[pick(g,g->hand_n)]);
            int count=id==FAMILIAR?3:id==GRIM?2:4;
            for(int i=0;i<count;i++){
                int enh=1+pick(g,7);if(enh>=STONE)enh++;
                int rank=id==GRIM?12:id==FAMILIAR?9+pick(g,3):pick(g,9);
                Card c={.face=13*pick(g,4)+rank,.enh=enh};
                if(add_card(g,c,true)<0)return false;
            }
            break;
        }
        case ANKH:{
            if(!g->joker_n||g->joker_n>=joker_limit(g))return false;
            int j=pick(g,g->joker_n);g->jokers[0]=g->jokers[1]=g->jokers[j];
            g->joker_ed[0]=g->joker_ed[j];g->joker_ed[1]=g->joker_ed[0]==NEGATIVE?0:g->joker_ed[0];
            g->joker_n=2;break;
        }
        case SOUL:{
            if(g->joker_n>=joker_limit(g))return false;
            int available[5],count=0;
            for(int j=JK_CANIO;j<JOKER_COUNT;j++)if(!joker_count(g,j))available[count++]=j;
            if(!count)return false;
            Offer o={.kind=JOKER_ITEM,.id=available[pick(g,count)]};
            o.card.edition=roll_edition(g,1,true);
            if(!receive_joker(g,o))return false;
            if(o.id==JK_CANIO)g->canio=0;
            if(o.id==JK_YORICK)g->yorick=0;
            break;
        }
        case BLACK_HOLE:for(int i=0;i<HAND_TYPES;i++)game_level_up(g,i);break;
        default:return false;
    }
    if(id<TAROT_COUNT)g->tarot_used++;
    if(id<FAMILIAR)g->last_used=id;
    if(limit||id>=FAMILIAR)game_sort(g,g->sort_by_suit);
    return true;
}
static void remove_inventory(Game *g,int i){
    uint32_t low=(1u<<i)-1u;
    g->negative_inv=(g->negative_inv&low)|((g->negative_inv>>1)&~low);
    memmove(g->inv+i,g->inv+i+1,g->inv_n-i-1);g->inv_n--;
}
bool sell_item(Game *g,int i){
    if(i<0||i>=g->inv_n)return false;
    g->money+=(g->negative_inv&(1u<<i))?4:(g->inv[i]>=FAMILIAR?2:1);remove_inventory(g,i);return true;
}
/* Commit only a successful use. A failed choice never spends RNG, money,
 * an inventory slot, a pack pick or half of a two-card transformation. */
bool use_item(Game *g,Progress *p,int i,Mask selected){
    if(i<0||i>=g->inv_n)return false;
    Game next=*g;int id=next.inv[i];remove_inventory(&next,i);
    if(!effect(&next,p,id,selected))return false;
    if(id==HANGED&&!next.shop.pack&&next.hand_n==0)refill(&next);
    *g=next;
    for(int k=0;k<g->joker_n;k++)if(g->jokers[k]>=JK_CANIO)p->legendary|=1u<<(g->jokers[k]-JK_CANIO);
    update_unlocks(p,g);return true;
}
bool take_pack(Game *g,Progress *p,int i,Mask selected){
    Market *m=&g->shop;
    if(!m->pack||i<0||i>=m->n||!m->picks)return false;
    Offer o=m->choices[i];Game next=*g;
    if(o.kind==USE_ITEM){
        if(!effect(&next,p,o.id,selected))return false;
    }else if(o.kind==PLAYING_ITEM){
        if(add_card(&next,o.card,false)<0)return false;
    }else if(!receive_joker(&next,o))return false;
    next.shop.choices[i].kind=SOLD;
    if(--next.shop.picks==0){
        int kind=(next.shop.pack-1)%5+1;
        if(kind==ARCANA)p->stats[ARCANA_OPENED]++;
        if(kind==CELESTIAL)p->stats[CELESTIAL_OPENED]++;
        leave_pack(&next);
    }
    *g=next;
    for(int k=0;k<g->joker_n;k++)if(g->jokers[k]>=JK_CANIO)p->legendary|=1u<<(g->jokers[k]-JK_CANIO);
    update_unlocks(p,g);return true;
}

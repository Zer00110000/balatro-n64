#define INK RGBA32(36,49,54,255)
#define FELT RGBA32(53,72,76,255)
#define ACTIVE RGBA32(74,112,95,255)
#define AMBER RGBA32(239,185,71,255)
static const char *pack_name(int pack){return loc_item("pack",(pack-1)%5+1,"name");}
static const char *pack_size(int pack){return pack>10?"MEGA ":pack>5?"JUMBO ":"";}
static void card_name(Card c,char *dst,size_t n){
    if(c.enh==STONE)snprintf(dst,n,"%s",loc_item("enh",STONE,"name"));
    else snprintf(dst,n,"%s | %s",rank_names[c.face%13],suit_names[c.face/13]);
}
static void modifiers(Card c,char *dst,size_t n){
    const char *a=c.enh?loc_item("enh",c.enh,"name"):"";
    const char *b=c.seal?loc_item("seal",c.seal,"name"):"";
    const char *d=c.edition?loc_item("edition",c.edition,"name"):"";
    snprintf(dst,n,"%s%s%s%s%s",a,*a&&*b?" / ":"",b,(*a||*b)&&*d?" / ":"",d);
}
static void offer_text(Offer o,char *name,size_t n,char *text,size_t size){
    *text=*name=0;
    if(!o.kind){snprintf(name,n,"%s",L("sold"));return;}
    if(o.kind==PLAYING_ITEM){
        card_name(o.card,name,n);modifiers(o.card,text,size);
        if(!*text)snprintf(text,size,"+%d %s",card_value(o.card.face),L("chips"));
        return;
    }
    bool jk=o.kind==JOKER_ITEM;
    if(!jk&&o.id>=PLANET&&o.id<FAMILIAR){
        int t=o.id-PLANET;
        snprintf(name,n,"%s  |  %s",loc_item("planet",t,"name"),hand_names[t]);
        snprintf(text,size,"%s %d > %d      +%d %s    +%d %s",L("level"),game.levels[t],game.levels[t]+1,
                 hand_level_chips(t),L("chips"),hand_level_mult(t),L("k_mult"));
        return;
    }
    const char *group=jk?"joker":"item";
    snprintf(name,n,"%s",loc_item(group,o.id,"name"));
    const char *desc=loc_item(group,o.id,"text");
    char part[512];const char *left=strstr(desc,"@LEFT@");
    if(left){snprintf(part,sizeof(part),"%.*s%d%s",(int)(left-desc),desc,23-game.yorick%23,left+6);desc=part;}
    const char *p=strstr(desc,"@VALUE@");
    if(!p){snprintf(text,size,"%s",desc);return;}
    char value[36];int amount=0;
    if(jk)amount=joker_dynamic(&game,o.id);
    else if(o.id==TEMPERANCE){
        for(int i=0;i<game.joker_n;i++)amount+=sale_value(&game,i);
        amount=hard_limit(amount,50);
    }else if(o.id==ECTOPLASM)amount=1+game.ecto;
    if(jk&&o.id==JK_STEEL)snprintf(value,sizeof(value),"%.3g",1+.2*enhancement_count(&game,STEEL));
    else snprintf(value,sizeof(value),"%d",amount);
    snprintf(text,size,"%.*s%s%s",(int)(p-desc),desc,value,p+7);
}
static void offer_draw(Offer o,float x,float y,float w){
    if(o.kind==PLAYING_ITEM)playing_draw(o.card,x,y,w);
    if(o.kind==JOKER_ITEM)joker_draw(o.id,o.card.edition,x,y,w);
    if(o.kind==USE_ITEM)item_draw(o.id,x,y,w);
}
static void reward_draw(void){
    panel(33,13,254,214,FELT);
    centered(FONT_LARGE,GREEN,40,42,240,"Blind vencido!");
    label(FONT_BODY,WHITE,49,68,220,"Recompensa: $$%d",game.reward_blind);
    label(FONT_BODY,WHITE,49,89,220,"Mãos restantes: $$%d",game.reward_hands);
    label(FONT_BODY,WHITE,49,110,220,"Juros: $$%d",game.reward_interest);
    label(FONT_SMALL,GOLD,49,131,220,"%s +$$%d    %s +$$%d",loc_item("enh",GOLD_CARD,"name"),game.reward_cards,L("b_jokers"),game.reward_jokers);
    centered(FONT_LARGE,GOLD,43,164,234,"Dinheiro: $$%d",game.money);
    if(game.reward_planets)centered(FONT_SMALL,WHITE,43,182,234,"%s   +%d %s   |   %d/%d",loc_item("seal",BLUE_SEAL,"name"),
        game.reward_planets,loc_item("planet",game.last_type,"name"),game.inv_n,inventory_limit(&game));
    else centered(FONT_TINY,WHITE,43,181,234,"%s %d/%d",L("b_stat_consumables"),game.inv_n,inventory_limit(&game));
    button(72,194,176,20,"A Ir para a loja",true,ACTIVE);
}
static void shop_draw(void){
    sidebar();joker_row();
    Market *m=&game.shop;int n=shop_slots(&game);
    char name[200]="",text[640]="";
    if(!focus_joker){
        if(cursor<4)offer_text(m->items[cursor],name,sizeof(name),text,sizeof(text));
        else if(cursor<6){
            int k=m->packs[cursor-4];
            if(k)snprintf(name,sizeof(name),"%s%s  |  %s %d",pack_size(k),pack_name(k),L("k_choose"),k>10?2:1);
        }else if(cursor==6&&m->voucher<VOUCHER_COUNT)snprintf(name,sizeof(name),"%s",loc_item("voucher",m->voucher,"name"));
        centered(FONT_SMALL,GOLD,94,85,220,"%s",*name?name:L("shop"));
    }
    for(int i=0;i<n;i++){
        int step=220/n,x=94+i*step;Offer o=m->items[i];
        bool on=!focus_joker&&cursor==i;
        panel(x,91,step-4,49,on?AMBER:INK);
        if(o.kind){
            float w=on?31:29;
            offer_draw(o,x+(step-4-w)*.5f-(n>2?4:9),95+(on?-1:0),w);
            int price=offer_price(&game,o),px=x+step-26;
            panel(px,119,23,17,FELT);centered(FONT_SMALL,GOLD,px,131,23,"$$%d",price);
        }else centered(FONT_TINY,on?DARK:MUTED,x+1,118,step-6,"Vendido");
    }
    for(int i=0;i<3;i++){
        int x=94+i*74,k=i==2?m->voucher:m->packs[i];
        bool on=!focus_joker&&cursor==4+i;
        panel(x,145,69,48,on?AMBER:INK);
        if((i==2&&k<VOUCHER_COUNT)||(i<2&&k)){
            if(i<2)pack_draw(k,x+4,148,31);else voucher_draw(k,x+4,148,31);
            centered(FONT_TINY,on?DARK:WHITE,x+36,160,31,"%s",i==2?L("k_voucher"):k>10?"MEGA":k>5?"JUMBO":"1x");
            centered(FONT_BODY,on?DARK:GOLD,x+36,183,31,"$$%d",i==2?10:pack_price(&game,k));
        }else centered(FONT_TINY,on?DARK:MUTED,x+2,172,65,"Vendido");
    }
    char reroll[128];snprintf(reroll,sizeof(reroll),L("Refazer: $$%d"),m->free_roll?0:m->reroll);
    button(93,198,103,18,reroll,!focus_joker&&cursor==7,ACTIVE);
    button(201,198,110,18,"Próximo Blind",!focus_joker&&cursor==8,RGBA32(176,64,60,255));
    if(focus_joker)centered(FONT_TINY,GOLD,94,231,219,"L %s $$%d   |   A + D-PAD   |   Z %s",L("b_sell"),sale_value(&game,cursor),L("inspect"));
    else centered(FONT_TINY,MUTED,94,231,219,"A %s  |  R %s  |  Z %s",L("b_buy"),L("k_reroll"),L("inspect"));
}
static void modifier_line(const char *group,int id,int y,int color){
    centered(FONT_SMALL,color,102,y,199,"%s",loc_item(group,id,"name"));
    centered(FONT_TINY,DARK,101,y+12,201,"%s",loc_item(group,id,"text"));
}
static void inspection_draw(void){
    panel(6,6,308,227,RGBA32(233,232,220,255));
    char name[200],text[768];
    if(inspect_kind==0||inspect_kind==5){
        Card c=inspect_kind==0?game.cards[inspect_id]:detail_card;card_name(c,name,sizeof(name));
        centered(FONT_LARGE,DARK,12,35,296,"%s",name);
        playing_draw(c,17,58,76);
        centered(FONT_BODY,BLUE,12,182,87,"+%d %s",c.enh==STONE?50:card_value(c.face)+(c.enh==BONUS?30:0),L("chips"));
        int lines=!!c.enh+!!c.seal+!!c.edition,y=lines==3?57:lines==2?78:99;
        if(c.enh){modifier_line("enh",c.enh,y,BLUE);y+=49;}
        if(c.seal){modifier_line("seal",c.seal,y,RED);y+=49;}
        if(c.edition)modifier_line("edition",c.edition,y,BLUE);
        if(!lines){
            centered(FONT_BODY,DARK,104,84,194,"Carta de baralho");
            centered(FONT_SMALL,DARK,107,117,188,"%s",L("card_chips"));
        }
    }else if(inspect_kind==6){
        centered(FONT_LARGE,DARK,13,36,294,"%s",loc_item("voucher",inspect_id,"name"));
        voucher_draw(inspect_id,17,64,77);
        centered(FONT_BODY,BLUE,105,74,194,"%s   $$10",L("k_voucher"));
        centered(FONT_SMALL,DARK,104,94,195,"%s",loc_item("voucher",inspect_id,"text"));
        if(inspect_id>=16){
            int index=inspect_id-16;
            bool locked=!(progress.upgrades&(1u<<index));
            centered(FONT_SMALL,RED,104,138,195,"%s%s%s",loc_item("voucher",index,"name"),locked?"  |  ":"",locked?L("k_locked"):"");
            if(locked){
                static const int stat[16]={SPENT,-1,-1,REROLLS,ARCANA_OPENED,CELESTIAL_OPENED,PLAYED,
                    DISCARDED,TAROTS_BOUGHT,PLANETS_BOUGHT,INTEREST_STREAK,BLANKS,CARDS_BOUGHT,-1,-1,-1};
                const char *line=loc_item("voucher",inspect_id,"unlock"),*v=strstr(line,"@VALUE@");
                if(v&&stat[index]>=0)snprintf(text,sizeof(text),"%.*s%lu%s",(int)(v-line),line,(unsigned long)progress.stats[stat[index]],v+7);
                else snprintf(text,sizeof(text),"%s",line);
                centered(FONT_TINY,DARK,104,155,195,"%s",text);
                if(inspect_id==LIQUIDATION||inspect_id==PETROGLYPH||inspect_id==RETCON)
                    centered(FONT_TINY,RED,104,197,195,"v0.4.0   |   %s",L("not_available"));
            }
        }
    }else{
        bool jk=inspect_kind!=4,locked=inspect_kind==2&&!progress_unlocked(&progress,inspect_id);
        Offer o={.kind=jk?JOKER_ITEM:USE_ITEM,.id=inspect_id};
        if(inspect_kind==1)o.card.edition=game.joker_ed[cursor];
        if(inspect_kind==3)o.card.edition=detail_ed;
        offer_text(o,name,sizeof(name),text,sizeof(text));
        centered(FONT_LARGE,DARK,13,36,294,"%s",name);
        if(locked)ui_draw("back",17,65,77);else offer_draw(o,17,65,77);
        if(jk){
            int tier=JOKER_DATA[o.id].rarity;
            centered(FONT_SMALL,BLUE,103,61,198,"%s  |  Preço: $$%d",L(tier==1?"k_common":tier==2?"k_uncommon":tier==3?"k_rare":"k_legendary"),offer_price(&game,o));
        }
        centered(FONT_SMALL,DARK,103,jk?87:77,198,"%s",locked?unlock_requirement(inspect_id):text);
        if(locked)centered(FONT_SMALL,RED,104,173,195,"%s",L("k_locked"));
        if(locked&&inspect_id==JK_ACROBAT)centered(FONT_SMALL,BLUE,104,192,195,"%lu / 200 mãos",(unsigned long)progress.hands_played);
        if(o.card.edition)modifier_line("edition",o.card.edition,163,RED);
    }
    if(inspect_kind<3||modal_return==BOOK)centered(FONT_TINY,DARK,13,211,294,"Esquerda/direita: outra carta");
    centered(FONT_SMALL,DARK,13,228,294,"A/B/Z: voltar");
}
static void choice_draw(void){
    Market *m=&game.shop;bool pack=screen==PACK;
    int n=pack?m->n:game.inv_n;
    panel(7,6,305,226,FELT);
    if(pack)centered(FONT_BODY,GOLD,13,27,294,"%s%s    |    %s %d",pack_size(m->pack),pack_name(m->pack),L("k_choose"),m->picks);
    else centered(FONT_BODY,GOLD,13,27,294,"%s  %d/%d     $$%d",L("b_stat_consumables"),n,inventory_limit(&game),game.money);
    if(!n){
        centered(FONT_BODY,MUTED,20,117,280,"%s",L("k_none"));
        centered(FONT_SMALL,WHITE,22,221,276,"B %s",L("b_back"));return;
    }
    int begin=pick_index/5*5,visible=hard_limit(n-begin,5),step=hard_limit(288/visible,85);
    for(int i=begin;i<begin+visible;i++){
        int x=160+(2*(i-begin)+1-visible)*step/2;bool on=i==pick_index;
        Offer o=pack?m->choices[i]:(Offer){.kind=USE_ITEM,.id=game.inv[i]};
        panel(x-25,38,50,68,on?AMBER:INK);
        if(o.kind)offer_draw(o,x-(on?22:20),on?42:45,on?44:40);
        if(!pack&&(game.negative_inv&(1u<<i)))panel(x-19,101,38,3,RGBA32(181,144,250,255));
    }
    Offer active=pack?m->choices[pick_index]:(Offer){.kind=USE_ITEM,.id=game.inv[pick_index]};
    char name[256],text[768];offer_text(active,name,sizeof(name),text,sizeof(text));
    panel(15,114,289,83,INK);
    centered(FONT_BODY,GOLD,19,134,281,"%s",name);
    centered(FONT_SMALL,WHITE,22,153,275,"%s",text);
    if(!pack&&(game.negative_inv&(1u<<pick_index)))centered(FONT_TINY,GOLD,20,191,280,"%s",loc_item("edition",NEGATIVE,"name"));
    if(n>5)centered(FONT_TINY,WHITE,259,27,39,"%d/%d",pick_index+1,n);
    if(active.kind==JOKER_ITEM&&active.card.edition)centered(FONT_TINY,BLUE,20,191,280,"%s",loc_item("edition",active.card.edition,"name"));
    if(pack)centered(FONT_SMALL,WHITE,13,220,294,"A %s   |   Z %s   |   B %s",L("b_select"),L("inspect"),L("b_skip"));
    else centered(FONT_TINY,WHITE,13,220,294,"A %s   |   L %s   |   Z %s   |   B %s",L("b_use"),L("b_sell"),L("inspect"),L("b_back"));
}
static void targets_draw(void){
    Offer o=current_choice();char name[256],text[768];offer_text(o,name,sizeof(name),text,sizeof(text));
    panel(8,7,304,83,FELT);item_draw(o.id,17,15,48);
    centered(FONT_BODY,GOLD,71,29,233,"%s",name);
    centered(FONT_SMALL,WHITE,71,47,233,"%s",text);
    int n=game.hand_n,step=hard_limit(252/(n>1?n-1:1),45);
    for(int pass=0;pass<2;pass++)for(int i=0;i<n;i++){
        bool focus=target_cursor==i,up=target_mask&(1u<<i);if(focus!=pass)continue;
        int x=160+(2*i+1-n)*step/2,y=124-16*up;
        panel(x-21,y-3,42,56,focus?AMBER:up?ACTIVE:INK);
        playing_draw(game.cards[game.hand[i]],x-19,y,38);
    }
    panel(8,184,304,46,FELT);
    centered(FONT_SMALL,GOLD,12,200,296,"%s  %d/%d%s",L("k_choose"),mask_count(target_mask),target_count(o.id),o.id==DEATH?"     R < >":"");
    centered(FONT_TINY,WHITE,12,220,296,"A %s   |   L %s   |   Z %s   |   B %s",L("b_select"),L("b_use"),L("inspect"),L("b_back"));
}
static void book_draw(void){
    panel(7,6,305,226,FELT);
    centered(FONT_BODY,GOLD,14,27,292,"%s    %d/%d",L(book_mode?"b_vouchers":"b_full_deck"),book_index+1,book_count());
    for(int i=book_index/8*8;i<book_index/8*8+8&&i<book_count();i++){
        int x=27+(i%4)*71,y=37+(i%8/4)*75;
        bool on=i==book_index,owned=book_mode&&voucher(&game,i);
        panel(x,y,53,68,on?AMBER:owned?ACTIVE:INK);
        if(book_mode){
            voucher_draw(i,x+6,y+4,41);
            if(owned)panel(x+10,y+59,33,5,RGBA32(75,222,138,255));
        }else playing_draw(game.cards[book_ids[i]],x+4,y+4,45);
    }
    char name[256];
    if(book_mode)snprintf(name,sizeof(name),"%s%s",voucher(&game,book_index)?"+ ":"",loc_item("voucher",book_index,"name"));
    else card_name(game.cards[book_ids[book_index]],name,sizeof(name));
    centered(FONT_SMALL,WHITE,13,200,294,"%s",name);
    centered(FONT_TINY,MUTED,14,222,292,"A/Z %s   |   L/R   |   C < >   |   B %s",L("inspect"),L("b_back"));
}

/* Focus in the shop uses the rows 0..3, 4..6 (boosters / voucher), 7..8. */
static void reject(const char *why){message(why);sound_effect("cancel",1,.32f);}
static void open_shop(void){
    new_market(&game,&progress);
#ifdef BALATRO_LAB
    lab_shop(&game);
#endif
    cursor=0;focus_joker=false;selected=0;change_screen(SHOP);
}
static void reroll(void){
    if(!market_reroll(&game,&progress)){reject("Dinheiro insuficiente.");return;}
    sound_effect("coin1",1,.4f);checkpoint(SHOP);
}
static int cycle(int i,int d,int n){return n?(i+n+d%n)%n:0;}
static void move_joker(int delta,bool dragging){
    int next=cycle(cursor,delta,game.joker_n);
    if(dragging){
        int id=game.jokers[cursor],ed=game.joker_ed[cursor];
        game.jokers[cursor]=game.jokers[next];game.joker_ed[cursor]=game.joker_ed[next];
        game.jokers[next]=id;game.joker_ed[next]=ed;
        Motion m=joker_motion[cursor];joker_motion[cursor]=joker_motion[next];joker_motion[next]=m;
        checkpoint(screen);
    }
    cursor=next;
}
static void move_shop(int dir,bool dragging){
    int dx=dir==3?-1:1;
    if(focus_joker){
        if(dir==2){focus_joker=false;cursor=0;}
        else if(dir>=3)move_joker(dx,dragging);
    }else if(dir==1){
        if(cursor>=7)cursor=cursor==7?4:6;
        else if(cursor>=4)cursor=hard_limit(cursor-4,shop_slots(&game)-1);
        else if(game.joker_n){focus_joker=true;cursor=0;}
    }else if(dir==2){
        if(cursor<4)cursor=4+hard_limit(cursor,2);
        else if(cursor<7)cursor=cursor==4?7:8;
    }else if(cursor<4)cursor=cycle(cursor,dx,shop_slots(&game));
    else if(cursor<7)cursor=4+cycle(cursor-4,dx,3);
    else cursor=cursor==7?8:7;
}
static int pack_first(void){
    for(int i=0;i<game.shop.n;i++)if(game.shop.choices[i].kind)return i;
    return 0;
}
static void choose_pack(int i){
    if(!game.shop.packs[i]){reject("Vendido");return;}
    if(!open_pack(&game,&progress,i)){reject("Dinheiro insuficiente.");return;}
#ifdef BALATRO_LAB
    lab_pack(&game);
#endif
    focus_joker=false;cursor=0;pick_index=0;
    sound_effect("magic_crumple",1,.5f);change_screen(PACK);
}
static void inspect_offer(Offer o){
    if(o.kind==JOKER_ITEM){detail_ed=o.card.edition;begin_inspection(3,o.id);}
    if(o.kind==USE_ITEM)begin_inspection(4,o.id);
    if(o.kind==PLAYING_ITEM){detail_card=o.card;begin_inspection(5,0);}
}
static void open_book(Screen from,int mode){
    if(!mode&&!game.deck_n){reject("k_none");return;}
    book_return=from;book_mode=mode;book_index=0;
    for(int i=0;i<game.deck_n;i++){
        int id=game.deck[i],j=i;
        int key=game.cards[id].enh==STONE?-1:game.cards[id].face;
        while(j>0){
            Card prev=game.cards[book_ids[j-1]];
            int rank=prev.enh==STONE?-1:prev.face;
            if(rank>=key)break;
            book_ids[j]=book_ids[j-1];j--;
        }
        book_ids[j]=id;
    }
    change_screen(BOOK);
}
static int book_count(void){return book_mode?VOUCHER_COUNT:game.deck_n;}
static void inventory(void){
    pack_return=screen;pick_index=0;change_screen(BAG);
}
static Offer current_choice(void){
    return choosing_from==PACK?game.shop.choices[pick_index]:(Offer){.kind=USE_ITEM,.id=game.inv[pick_index]};
}
static void commit_choice(Mask targets){
    Offer o=current_choice();bool wheel=o.kind==USE_ITEM&&o.id==WHEEL;
    uint8_t old[JOKER_CAPACITY];memcpy(old,game.joker_ed,sizeof(old));
    bool ok=choosing_from==PACK?take_pack(&game,&progress,pick_index,targets):use_item(&game,&progress,pick_index,targets);
    if(!ok){reject("k_not_allowed_ex");return;}
    if(o.kind==USE_ITEM&&o.id==SOUL){
        message(loc_item("joker",game.jokers[game.joker_n-1],"name"));
        sound_effect("win",1,.46f);
    }else if(wheel&&!memcmp(old,game.joker_ed,sizeof(old)))reject("k_nope_ex");
    else if(o.kind==USE_ITEM&&o.id>=PLANET&&o.id<FAMILIAR){message("k_level_up_ex");sound_effect("multhit1",1,.4f);}
    else sound_effect(o.kind==USE_ITEM?"tarot1":"cardFan2",1,.45f);
    selected=0;target_mask=0;cursor=0;focus_joker=false;
    if(choosing_from==PACK){
        pick_index=pack_first();change_screen(game.shop.pack?PACK:SHOP);
    }else if(pack_return==PLAYING){
        if(!game.hand_n){run_active=false;change_screen(LOST);return;}
        for(int i=0;i<game.hand_n;i++)if(targets)card_motion[game.hand[i]].pulse=.55f;
        start_deal();
    }else change_screen(pack_return);
}
static uint8_t original_hand[HAND_CAPACITY];
static void select_choice(void){
    choosing_from=screen;Offer o=current_choice();
    if(!o.kind)return;
    if(o.kind==USE_ITEM&&target_count(o.id)){
        if(!game.hand_n){reject("in_round");return;}
        memcpy(original_hand,game.hand,sizeof(game.hand));
        target_cursor=0;target_mask=0;change_screen(TARGETS);
    }else commit_choice(0);
}
static void shop_input(joypad_buttons_t p){
    if(p.c_up){choose_pack(game.shop.packs[0]?0:1);return;}
    if(p.r){reroll();return;}
    if(focus_joker){
        if(p.z)begin_inspection(1,game.jokers[cursor]);
        else if(p.l){
            int jk=game.jokers[cursor];
            game_sell(&game,cursor,sale_value(&game,cursor));
            if(jk==JK_CHAOS&&!joker_count(&game,JK_CHAOS))game.shop.free_roll=false;
            if(cursor>=game.joker_n)cursor=game.joker_n-1;
            if(!game.joker_n){focus_joker=false;cursor=0;}
            sound_effect("coin1",1,.45f);checkpoint(SHOP);
        }else if(p.b){focus_joker=false;cursor=0;}
        return;
    }
    if(p.z){
        if(cursor<4)inspect_offer(game.shop.items[cursor]);
        else if(cursor==6&&game.shop.voucher<VOUCHER_COUNT)begin_inspection(6,game.shop.voucher);
        return;
    }
    if(!p.a)return;
    if(cursor<4){
        Offer o=game.shop.items[cursor];
        if(!o.kind)return;
        if(!buy_offer(&game,&progress,cursor)){reject(game.money<offer_price(&game,o)?"Dinheiro insuficiente.":"k_no_room_ex");return;}
        sound_effect("coin1",1,.4f);checkpoint(SHOP);
    }else if(cursor<6)choose_pack(cursor-4);
    else if(cursor==6){
        if(!redeem(&game,&progress)){reject(game.money<10?"Dinheiro insuficiente.":"k_not_allowed_ex");return;}
        sound_effect("coin1",1.1f,.4f);checkpoint(SHOP);
    }else if(cursor==7)reroll();
    else{
        cursor=0;if(game_next_blind(&game))change_screen(BLIND_SELECT);
        else {run_active=false;change_screen(VICTORY);}
    }
}
static void secondary_input(joypad_buttons_t p){
    if(screen==BOOK){
        if(p.b||p.start){change_screen(book_return);return;}
        if((p.c_left||p.c_right)&&game.deck_n){book_mode^=1;book_index=0;}
        if(p.l||p.r)book_index=cycle(book_index,p.l?-8:8,book_count());
        if(p.a||p.z){
            if(book_mode)begin_inspection(6,book_index);
            else {detail_card=game.cards[book_ids[book_index]];begin_inspection(5,0);}
        }
        return;
    }
    if(screen==TARGETS){
        if(p.b){memcpy(game.hand,original_hand,sizeof(game.hand));change_screen(choosing_from);return;}
        if(p.z){detail_card=game.cards[game.hand[target_cursor]];begin_inspection(5,0);return;}
        if(p.a){
            Mask bit=1u<<target_cursor;
            int max=target_count(current_choice().id);
            if(target_mask&bit)target_mask^=bit;
            else if(max==1)target_mask=bit;
            else if(mask_count(target_mask)<max)target_mask|=bit;
            else {reject("k_not_allowed_ex");return;}
            sound_effect("card1",1,.35f);
        }
        if(p.r&&current_choice().id==DEATH&&mask_count(target_mask)==2){
            int a=-1;
            for(int i=0;i<game.hand_n;i++)if(target_mask&(1u<<i)){
                if(a<0)a=i;else{uint8_t id=game.hand[a];game.hand[a]=game.hand[i];game.hand[i]=id;}
            }
            sound_effect("cardSlide1",1,.3f);
        }
        if(p.l){if(!target_mask)reject("select_cards");else commit_choice(target_mask);}
        return;
    }
    if(screen==BAG){
        if(p.b||p.c_down){change_screen(pack_return);return;}
        if(!game.inv_n)return;
        if(p.z){begin_inspection(4,game.inv[pick_index]);return;}
        if(p.l){
            sell_item(&game,pick_index);sound_effect("coin1",1,.4f);
            change_screen(pack_return);return;
        }
        if(p.a)select_choice();
    }else if(screen==PACK){
        if(p.b){leave_pack(&game);cursor=0;change_screen(SHOP);return;}
        if(p.z)inspect_offer(game.shop.choices[pick_index]);
        else if(p.a)select_choice();
    }
}

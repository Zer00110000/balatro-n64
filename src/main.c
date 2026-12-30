#include <libdragon.h>
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "core.h"
#include "data.h"
#include "presentation.h"
#include "animation.h"
#include "menu_data.h"
#include "localization.h"
#include "save_io.h"
#define BALATRO_VERSION "0.4.1"
#ifdef NATIVE_QA
#include "../tests/native_qa.h"
#endif

typedef enum {TITLE,BLIND_SELECT,PLAYING,SCORING,REWARD,SHOP,INSPECTION,COLLECTION,HELP,LOST,VICTORY,DEALING,DISCARDING,PACK,OPTIONS,LANGUAGES,HAND_LEVELS,BAG,TARGETS,BOOK} Screen;
static Game game;
static Screen screen=TITLE,modal_return=TITLE;
static int cursor,title_cursor,collection_cursor;
static bool focus_joker;
static Mask selected;
static Score score_animation;
static ScoreTrace score_trace;
static Progress progress;
static Settings settings={.language=LANGUAGE_ENGLISH,.hires=1,.audio=1};
static SaveSnapshot stable;
static bool run_active;
static int options_cursor,language_cursor,pick_index,target_cursor,detail_ed;
static int book_mode,book_index;
static uint8_t book_ids[CARD_CAP];
static Screen book_return,pack_return,choosing_from;
static Mask target_mask;
static Card detail_card,flight_faces[5];
static void begin_inspection(int kind,int id);
static Screen options_return=TITLE,language_return=TITLE,extra_return=TITLE;
enum { TITLE_COMMANDS=4 };
static void checkpoint(Screen);
static void continue_game(void);

static void refresh_names(void);
static Motion card_motion[CARD_CAP],joker_motion[JOKER_CAPACITY];
static float card_reveal[CARD_CAP];
static uint8_t flight_cards[5];
static int flight_n,score_step=-1,deal_sound=-1;
static float phase_clock,fire_amount,chip_pulse,mult_pulse,title_since;
static uint64_t shown_chips;static double shown_mult;
static int menu_choice=-1;
typedef enum {SCORE_FLIGHT,SCORE_STEPS,SCORE_COMBINE,SCORE_TRANSFER,SCORE_CLEAR} ScorePhase;
static ScorePhase score_phase;
static void start_deal(void);
static void animation_update(float dt);
static void score_advance(void);
static void hand_targets(bool include_new);
static void prepare_title(void);
static float elapsed,animation_time,notice_time,repeat_time;
static int last_direction;
static char notice[512];
static int inspect_kind,inspect_id;
static const char *hand_names[HAND_TYPES]={"Carta Alta","Par","Dois Pares","Trinca","Sequência","Flush","Full House","Quadra","Straight Flush"};
static const char *blind_names[3]={"Small Blind","Big Blind","A Algema"};
static const char *rank_names[13]={"2","3","4","5","6","7","8","9","10","Valete","Dama","Rei","Ás"};
static const char *suit_names[4]={"Copas","Paus","Ouros","Espadas"};

static void change_screen(Screen next){screen=next;checkpoint(next);if(next==TITLE)prepare_title();debugf("Screen=%d ante=%d blind=%d money=%d score=%" PRIu64 "\n",next,game.ante,game.blind,game.money,game.score);}
static void trace_hand(void){
    debugf("HAND:");for(int i=0;i<game.hand_n;i++)debugf(" %d",game.hand[i]);
    debugf(" | hands=%d discards=%d target=%" PRIu64 " score=%" PRIu64 "\n",game.hands,game.discards,game.target,game.score);
}
static void message(const char *s){snprintf(notice,sizeof(notice),"%s",L(s));notice_time=1.8f;}
#ifdef BALATRO_LAB
#include "../tests/lab.h"
#endif
#include "controls.inc"
static void new_game(void){
    uint32_t seed=(uint32_t)get_ticks()^0xBA1A6401u;
#ifdef TEST_SEED
    seed=TEST_SEED;
#endif
#ifdef BALATRO_LAB
    seed=79;
#endif
    game_new(&game,seed);
#ifdef BALATRO_LAB
    lab_setup(&game);
#endif
    run_active=true;memset(joker_motion,0,sizeof(joker_motion));title_cursor=0;refresh_names();memset(card_motion,0,sizeof(card_motion));
    cursor=0;selected=0;focus_joker=false;fire_amount=0;shown_chips=shown_mult=0;
    change_screen(BLIND_SELECT);
}
static void start_round(void){
    game_begin_round(&game);
    if(!game.hand_n){run_active=false;change_screen(LOST);return;}
#ifdef BALATRO_LAB
    lab_round(&game);
#endif
#ifdef NATIVE_QA
    native_qa_round(&game);
#endif
    memset(card_motion,0,sizeof(card_motion));cursor=0;selected=0;focus_joker=false;
    shown_chips=shown_mult=0;start_deal();
}
static void end_score(void){
 if(game.score>=game.target){
  game_reward(&game);count_round_stats(&progress,&game);sound_effect("coin1",.8f,.45f);
  if(game.ante==8&&game.blind==2){run_active=false;progress_check(&progress,&game,true);change_screen(VICTORY);sound_effect("win",1,.5f);}
  else change_screen(REWARD);
 }else if(game.hands==0||game.hand_n==0){run_active=false;change_screen(LOST);sound_effect("negative",1,.4f);}
 else start_deal();
}

static void begin_inspection(int kind,int id){inspect_kind=kind;inspect_id=id;modal_return=screen;change_screen(INSPECTION);sound_effect("button",1,.35f);}
static void open_languages(void){
    language_return=screen;
    language_cursor=settings.language;
    change_screen(LANGUAGES);
}
static void move_cursor(int direction,bool dragging){
    if(screen==SCORING||screen==DEALING||screen==DISCARDING)return;
    if(screen==TITLE){
        int language_entry=TITLE_COMMANDS+run_active;
        if(direction==4)title_cursor=language_entry;
        else if(direction==3)title_cursor=cycle(title_cursor,-1,language_entry);
        else title_cursor=cycle(title_cursor,direction==1?-1:1,language_entry+1);
    }
    else if(screen==OPTIONS){
        if(direction==1||direction==2)options_cursor=(options_cursor+(direction==1?4:1))%5;
        else if(options_cursor==1){settings.hires^=1;presentation_apply(settings.language,settings.hires);checkpoint(OPTIONS);}
        else if(options_cursor==2){settings.speed=(settings.speed+(direction==3?2:1))%3;checkpoint(OPTIONS);}
        else if(options_cursor==3){settings.audio^=1;sound_toggle();checkpoint(OPTIONS);}
    }else if(screen==LANGUAGES){
        int delta=direction==1?-3:direction==2?3:direction==3?-1:1;
        language_cursor=cycle(language_cursor,delta,LANGUAGE_COUNT);
    }

    else if(screen==PACK){
        int d=direction==1||direction==3?-1:1;
        for(int k=0;k<game.shop.n;k++){
            pick_index=cycle(pick_index,d,game.shop.n);
            if(game.shop.choices[pick_index].kind)break;
        }
    }else if(screen==BAG)pick_index=cycle(pick_index,direction==1||direction==3?-1:1,game.inv_n);
    else if(screen==BOOK)book_index=cycle(book_index,direction==1?-4:direction==2?4:direction==3?-1:1,book_count());
    else if(screen==TARGETS)target_cursor=cycle(target_cursor,direction==1||direction==3?-1:1,game.hand_n);
    else if(screen==COLLECTION)collection_cursor=cycle(collection_cursor,direction==1?-3:direction==2?3:direction==3?-1:1,JOKER_COUNT);
    else if(screen==SHOP)move_shop(direction,dragging);
    else if(screen==PLAYING){
        if(direction==1&&game.joker_n&&!focus_joker){focus_joker=true;cursor=0;}
        else if(direction==2&&focus_joker){focus_joker=false;cursor=0;}
        else if(direction>=3){
            int d=direction==3?-1:1;
            if(focus_joker)move_joker(d,dragging);
            else cursor=cycle(cursor,d,game.hand_n);
        }
    }else if(screen==INSPECTION&&direction>=3){
        int d=direction==3?-1:1;
        if(inspect_kind==0){cursor=cycle(cursor,d,game.hand_n);inspect_id=game.hand[cursor];}
        else if(inspect_kind==1){cursor=cycle(cursor,d,game.joker_n);inspect_id=game.jokers[cursor];}
        else if(inspect_kind==2){collection_cursor=cycle(collection_cursor,d,JOKER_COUNT);inspect_id=collection_cursor;}
        else if(modal_return==BOOK){
            book_index=cycle(book_index,d,book_count());
            if(book_mode)inspect_id=book_index;else detail_card=game.cards[book_ids[book_index]];
        }
    }
    sound_effect("highlight1",1,.18f);
}
static void input(float dt){
    joypad_poll();joypad_buttons_t p=joypad_get_buttons_pressed(JOYPAD_PORT_1),held=joypad_get_buttons(JOYPAD_PORT_1);
    joypad_buttons_t released=joypad_get_buttons_released(JOYPAD_PORT_1);
#define BUTTON_MASK(v) ((v).a|((v).b<<1)|((v).l<<2)|((v).r<<3)|((v).z<<4)|((v).start<<5)|((v).c_up<<6)|((v).c_down<<7)|((v).c_left<<8)|((v).c_right<<9)|((v).d_up<<10)|((v).d_down<<11)|((v).d_left<<12)|((v).d_right<<13))
    unsigned bits=BUTTON_MASK(p),up=BUTTON_MASK(released);
    if(bits||up)debugf("INPUT pressed=%u released=%u screen=%d\n",bits,up,screen);
#undef BUTTON_MASK
    joypad_inputs_t axes=joypad_get_inputs(JOYPAD_PORT_1);
    int dir=held.d_up||axes.stick_y>45?1:held.d_down||axes.stick_y<-45?2:held.d_left||axes.stick_x<-45?3:held.d_right||axes.stick_x>45?4:0;
    if(dir){repeat_time-=dt;if(dir!=last_direction||repeat_time<=0){move_cursor(dir,held.a);repeat_time=dir==last_direction?.14f:.28f;}}
    else repeat_time=0;
    last_direction=dir;
    if(screen==HELP){
        if(p.z){options_return=HELP;options_cursor=0;change_screen(OPTIONS);return;}
        if(p.c_down){sound_toggle();settings.audio=!sound_is_muted();checkpoint(HELP);}
        if(p.start||p.b||p.a)change_screen(modal_return);
        else if(p.r&&modal_return!=TITLE)new_game();
        return;
    }
    if(p.start&&screen!=TITLE&&screen!=INSPECTION&&screen!=OPTIONS&&screen!=LANGUAGES&&screen!=HAND_LEVELS&&screen!=BOOK){modal_return=screen;change_screen(HELP);return;}
    if(screen==INSPECTION){if(p.b||p.z||p.a||p.start)change_screen(modal_return);return;}
    if(screen==OPTIONS){
        if(p.b||p.start)change_screen(options_return);
        else if(p.a){
            if(options_cursor==0)open_languages();
            else if(options_cursor==1){settings.hires^=1;presentation_apply(settings.language,settings.hires);checkpoint(OPTIONS);}
            else if(options_cursor==2){settings.speed=(settings.speed+1)%3;checkpoint(OPTIONS);}
            else if(options_cursor==3){settings.audio^=1;sound_toggle();checkpoint(OPTIONS);}
            else {extra_return=OPTIONS;change_screen(HAND_LEVELS);}
        }return;
    }
    if(screen==LANGUAGES){
        if(p.b)change_screen(language_return);
        else if(p.a){
            if(settings.language!=language_cursor){
                settings.language=language_cursor;
                localization_load(settings.language);
                refresh_names();
                presentation_apply(settings.language,settings.hires);
            }
            change_screen(language_return);
        }
        return;
    }

    if(screen==HAND_LEVELS){
        if(extra_return==PLAYING&&(p.c_left||p.c_right)){open_book(PLAYING,p.c_right);return;}
        if(p.a||p.b||p.c_up||p.start)change_screen(extra_return);
        return;
    }
    if(screen==PACK||screen==BAG||screen==TARGETS||screen==BOOK){secondary_input(p);return;}
    if((screen==SHOP||screen==PLAYING||screen==BLIND_SELECT)&&p.c_down){inventory();return;}
    if((screen==SHOP||screen==BLIND_SELECT)&&(p.c_right||p.c_left)){open_book(screen,p.c_right);return;}
    if(screen==TITLE){
        if(p.a||p.start){int choice=title_cursor;sound_effect("button",1,.4f);
            if(choice==TITLE_COMMANDS+run_active){open_languages();return;}
            if(run_active){if(choice==0){continue_game();return;}choice--;}
            if(choice==0)new_game();else if(choice==1){collection_cursor=0;change_screen(COLLECTION);}
            else if(choice==2){options_return=TITLE;options_cursor=0;change_screen(OPTIONS);}
            else {modal_return=TITLE;change_screen(HELP);}
        }return;
    }
    if(screen==COLLECTION){
        if(p.b)change_screen(TITLE);
        else if(p.a||p.z)begin_inspection(2,collection_cursor);
        else if(p.l)collection_cursor=cycle(collection_cursor,-6,JOKER_COUNT);
        else if(p.r)collection_cursor=cycle(collection_cursor,6,JOKER_COUNT);
        return;
    }

    if(screen==BLIND_SELECT){
        if(p.a)start_round();
        else if(p.r&&voucher(&game,DIRECTOR)){
            if(reroll_boss(&game)){sound_effect("coin1",1,.45f);checkpoint(BLIND_SELECT);}
            else reject(game.money<10?"Dinheiro insuficiente.":"k_not_allowed_ex");
        }
        return;
    }
    if(screen==REWARD){if(p.a)open_shop();return;}
    if(screen==LOST||screen==VICTORY){if(p.a)new_game();else if(p.b)change_screen(TITLE);return;}
    if(screen==SCORING){if(p.a)score_advance();return;}
    if(screen==DEALING||screen==DISCARDING)return;
    if(screen==SHOP){shop_input(p);return;}
    if(screen==PLAYING){
        if(p.c_up){extra_return=PLAYING;change_screen(HAND_LEVELS);return;}
        if(p.b){selected=0;if(focus_joker){focus_joker=false;cursor=0;}sound_effect("cancel",1,.3f);}
        if(p.z){if(focus_joker)begin_inspection(1,game.jokers[cursor]);else if(game.hand_n)begin_inspection(0,game.hand[cursor]);return;}
        if(!focus_joker&&(p.c_left||p.c_right)){
            bool chosen[CARD_CAP]={0};int focus=game.hand[cursor];
            for(int i=0;i<game.hand_n;i++)if(selected&(1u<<i))chosen[game.hand[i]]=true;
            game_sort(&game,p.c_right);selected=0;
            for(int i=0;i<game.hand_n;i++){
                if(chosen[game.hand[i]])selected|=1u<<i;
                if(game.hand[i]==focus)cursor=i;
            }
            checkpoint(PLAYING);return;
        }
        if(focus_joker)return;
        if(p.a&&game.hand_n){
            if((selected&(1u<<cursor))||mask_count(selected)<5){selected^=1u<<cursor;sound_effect("card1",1+mask_count(selected)*.04f,.35f);}
            else message("Escolha até cinco cartas.");
        }
        if(p.l){
            game_score_trace(&game,selected,game.hands==1,&score_trace);
            int debuff=game_play_error(&game,selected);
            for(int i=0;i<score_trace.result.count;i++)flight_faces[i]=game.cards[score_trace.result.cards[i]];
            if(game_play(&game,selected,&score_animation)){
                progress.stats[PLAYED]+=score_animation.count;update_unlocks(&progress,&game);
                if(debuff>1)message(loc_item("boss",game.boss,"text"));
                flight_n=score_animation.count;memcpy(flight_cards,score_animation.cards,flight_n);
                progress.hands_played++;progress_check(&progress,&game,false);
                for(int i=0;i<flight_n;i++){
                    Motion *m=&card_motion[flight_cards[i]];
                    motion_target(m,193+(i-(flight_n-1)*.5f)*35,115,35,(i-(flight_n-1)*.5f)*.014f);
                    m->delay=i*.035f;
                }
                selected=0;cursor=0;shown_chips=shown_mult=0;score_step=-1;score_phase=SCORE_FLIGHT;phase_clock=0;
                change_screen(SCORING);hand_targets(false);sound_effect("cardSlide1",1,.4f);
            }else{message(game_play_error(&game,selected)>1?loc_item("boss",game.boss,"text"):L("select_cards"));sound_effect("cancel",1,.3f);}
        }else if(p.r){
            flight_n=0;for(int i=0;i<game.hand_n;i++)if(selected&(1u<<i)){
                if(flight_n<5)flight_cards[flight_n++]=game.hand[i];
            }
            for(int i=0;i<flight_n;i++)flight_faces[i]=game.cards[flight_cards[i]];
            int held_before=game.inv_n;
            if(game_discard(&game,selected)){
                progress.stats[DISCARDED]+=flight_n;update_unlocks(&progress,&game);
                if(game.inv_n>held_before)message("k_plus_tarot");
                for(int i=0;i<flight_n;i++){
                    motion_target(&card_motion[flight_cards[i]],355+i*13,110-i*8,30,-.65f);
                    card_motion[flight_cards[i]].delay=i*.06f;
                }
                selected=0;cursor=0;phase_clock=0;hand_targets(false);change_screen(DISCARDING);
                sound_effect("cardSlide1",.9f,.4f);
            }else{message(game.discards?"Selecione as cartas para descartar.":"Seus descartes acabaram.");sound_effect("cancel",1,.3f);}
        }
    }
}

static float clamp01(float n){return fminf(1,fmaxf(0,n));}
static void prepare_title(void){
    title_since=elapsed;menu_choice=-1;
    int eligible[MENU_CARD_COUNT],n=0;
    for(int i=0;i<MENU_CARD_COUNT;i++){
        const MenuCard *m=&MENU_CARDS[i];
        bool unlocked=m->native_id>=0?progress_unlocked(&progress,m->native_id):m->blueprint&&progress.blueprint_unlocked;
        if(m->key[0]=='v'&&i>=MENU_CARD_COUNT-16)unlocked=progress.upgrades&(1u<<(i-(MENU_CARD_COUNT-16)));
        if(!unlocked)eligible[n++]=i;
    }
    if(title_can_replace(progress.blueprint_unlocked,n))menu_choice=eligible[game_random(&game)%n];
    title_preview_set(menu_choice);
}
static void hand_targets(bool include_new){
    int n=0;for(int i=0;i<game.hand_n;i++)if(include_new||card_motion[game.hand[i]].visible)n++;
    int k=0;float step=n>1?fminf(24,170.f/(n-1)):0;
    for(int i=0;i<game.hand_n;i++){
        Motion *m=&card_motion[game.hand[i]];
        if(!include_new&&!m->visible)continue;
        float fan=(k-(n-1)*.5f)/fmaxf(1,n);
        bool chosen=screen==PLAYING&&(selected&(1u<<i));
        bool focus=screen==PLAYING&&!focus_joker&&cursor==i;
        motion_target(m,190+(k-(n-1)*.5f)*step,181+fabsf(fan)*5-(chosen?13:0)-(focus?3:0),
                      focus?37:35,-.20f*fan);
        k++;
    }
}
static void start_deal(void){
    int fresh=0;
    for(int i=0;i<game.hand_n;i++){
        Motion *m=&card_motion[game.hand[i]];
        if(!m->visible){motion_place(m,304,182,25,-.12f);m->delay=fresh++*.085f;card_reveal[game.hand[i]]=0;}
    }
    phase_clock=0;animation_time=.65f+fmaxf(0,fresh-1)*.085f;deal_sound=-1;
    change_screen(DEALING);hand_targets(true);
}
static float event_duration(const ScoreEvent *e){
    if(e->kind==SCORE_BASE)return .48f;
    if(e->kind==SCORE_X_MULT)return .75f;
    return e->joker_slot>=0?.56f:.40f;
}
static void apply_score_event(void){
    const ScoreEvent *e=&score_trace.events[score_step];
    shown_chips=e->chips;shown_mult=e->mult;
    if(e->card>=0)card_motion[score_animation.cards[e->card]].pulse=1;
    if(e->card< -1)card_motion[-2-e->card].pulse=1;
    if(e->joker_slot>=0)joker_motion[e->joker_slot].pulse=1.4f;
    if(e->kind==SCORE_CARD||e->kind==SCORE_ADD_CHIPS){chip_pulse=1;sound_effect("chips1",.85f+score_step*.028f,.4f);}
    else if(e->kind==SCORE_ADD_MULT||e->kind==SCORE_X_MULT){
        mult_pulse=1;sound_effect("multhit1",e->kind==SCORE_X_MULT?1.2f:.95f+score_step*.015f,.45f);
    }else if(e->kind==SCORE_BREAK)sound_effect("glass1",1,.55f);
    else if(e->kind==SCORE_CASH)sound_effect("gold_seal",1,.45f);
    else if(e->kind==SCORE_TAROT)sound_effect("tarot1",1,.35f);
    else sound_effect("button",.9f,.25f);
    debugf("SCORE step=%d kind=%d card=%d joker=%d amount=%.3g chips=%" PRIu64 " mult=%.6g\n",
        score_step,e->kind,e->card,e->joker_slot,e->amount,e->chips,e->mult);
}
static void score_advance(void){
    /* One press advances one visible contribution. Holding A cannot skip a
     * complete hand because input uses edge-triggered button events. */
    if(score_phase==SCORE_STEPS&&score_step>=0)phase_clock=event_duration(&score_trace.events[score_step]);
    else if(score_phase==SCORE_FLIGHT)phase_clock=.65f;
    else if(score_phase==SCORE_COMBINE)phase_clock=.85f;
    else if(score_phase==SCORE_TRANSFER)phase_clock=.7f;
}
static void animation_update(float dt){
    if(screen==HELP||screen==INSPECTION||screen==OPTIONS||screen==LANGUAGES||screen==HAND_LEVELS||screen==TARGETS||screen==BOOK||screen==BAG)return;
    if(screen==PLAYING)hand_targets(true);
    for(int i=0;i<game.joker_n;i++){
        Motion *m=&joker_motion[i];
        if(!m->visible)motion_place(m,299,110,26,0);
        bool focus=focus_joker&&cursor==i;
        float step=fminf(32,126.f/fmaxf(1,game.joker_n-1));
        motion_target(m,110+i*step,33-(focus?3:0),focus?33:29,0);
    }
    for(int i=0;i<CARD_CAP;i++){
        motion_step(&card_motion[i],dt);
        if(card_motion[i].delay<=0)card_reveal[i]=fminf(1,card_reveal[i]+dt*3.5f);
    }
    for(int i=0;i<JOKER_CAPACITY;i++)motion_step(&joker_motion[i],dt);
    chip_pulse=fmaxf(0,chip_pulse-dt*3);mult_pulse=fmaxf(0,mult_pulse-dt*3);
    float heat=0;
    if(screen==SCORING&&score_step>=0&&(double)shown_chips*shown_mult>=game.target)
        heat=fmaxf(0,logf((float)shown_chips*shown_mult)/logf(5)-2);
    fire_amount+=(heat-fire_amount)*(1-expf(-dt*4));
    phase_clock+=dt;
    if(screen==DEALING){
        int cue=(int)(phase_clock/.085f);
        if(cue!=deal_sound&&phase_clock<animation_time-.45f){deal_sound=cue;sound_effect("cardSlide1",.9f+.025f*cue,.2f);}
        if(phase_clock>=animation_time){change_screen(PLAYING);trace_hand();}
    }else if(screen==DISCARDING){
        if(phase_clock>.85f){for(int i=0;i<flight_n;i++)card_motion[flight_cards[i]].visible=false;
            if(game.hand_n)start_deal();else {run_active=false;change_screen(LOST);}}
    }else if(screen==SCORING){
        if(score_phase==SCORE_FLIGHT&&phase_clock>=.65f){
            score_phase=SCORE_STEPS;phase_clock=0;score_step=0;apply_score_event();
        }else if(score_phase==SCORE_STEPS){
            while(phase_clock>=event_duration(&score_trace.events[score_step])){
                phase_clock-=event_duration(&score_trace.events[score_step]);score_step++;
                if(score_step==score_trace.count-1){score_phase=SCORE_COMBINE;phase_clock=0;
                    chip_pulse=mult_pulse=1;sound_effect("multhit1",1.25f,.5f);break;}
                apply_score_event();
            }
        }else if(score_phase==SCORE_COMBINE&&phase_clock>=.85f){
            score_phase=SCORE_TRANSFER;phase_clock=0;sound_effect("chips1",1.1f,.5f);
        }else if(score_phase==SCORE_TRANSFER&&phase_clock>=.7f){
            score_phase=SCORE_CLEAR;phase_clock=0;
            for(int i=0;i<flight_n;i++)motion_target(&card_motion[flight_cards[i]],358+i*12,97-i*6,29,-.45f);
            sound_effect("cardSlide1",1,.3f);
        }else if(score_phase==SCORE_CLEAR&&phase_clock>=.65f){
            for(int i=0;i<flight_n;i++)card_motion[flight_cards[i]].visible=false;
            end_score();
        }
    }
}
static void animated_card(int id,bool focus){
    Motion *m=&card_motion[id];if(!m->visible||(screen==DEALING&&m->delay>0))return;
    float sway=sinf(elapsed*.666f+m->x*.12f+id*.5f);
    if(focus)panel((int)(m->x-m->w*.5f-1),(int)(m->y-m->w*.67f-1),(int)m->w+2,(int)(m->w*1.34f)+2,RGBA32(225,183,83,255));
    Card c=game.cards[id];
    if(screen==SCORING||screen==DISCARDING)for(int i=0;i<flight_n;i++)if(flight_cards[i]==id){
        c=flight_faces[i];
        if(screen==SCORING&&(score_animation.broken&(1u<<i))){
            for(int u=0;u<score_step;u++)if(score_trace.events[u].kind==SCORE_BREAK&&score_trace.events[u].card==i)return;
        }
    }
    card_turn_draw(c,m->x,m->y+sway*.65f,m->w,m->a+.018f*sinf(elapsed*2+id),m->pulse,card_reveal[id]);
}
static const char *unlock_requirement(int id){return loc_item("joker",id,"unlock");}
static void refresh_names(void){
 for(int i=0;i<HAND_TYPES;i++)hand_names[i]=loc_item("hand",i,"name");
 for(int i=0;i<13;i++)rank_names[i]=loc_item("rank",i,"name");
 for(int i=0;i<4;i++)suit_names[i]=loc_item("suit",i,"name");
 for(int i=0;i<2;i++)blind_names[i]=loc_item("blind",i,"name");
 blind_names[2]=loc_item("boss",game.boss,"name");
}

static void checkpoint(Screen next){
    if(next==BLIND_SELECT||next==PLAYING||next==REWARD||next==SHOP||next==PACK||next==VICTORY||next==LOST){
        stable.game=game;stable.progress=progress;stable.has_run=run_active;stable.stage=run_active?next:TITLE;
    }
    stable.settings=settings;save_storage_request(&stable);
}
static void continue_game(void){
    game=stable.game;progress=stable.progress;
    selected=0;cursor=0;focus_joker=false;refresh_names();pick_index=pack_first();
    memset(card_motion,0,sizeof(card_motion));memset(joker_motion,0,sizeof(joker_motion));
    fire_amount=0;
    if(stable.stage==PLAYING)start_deal();else change_screen(stable.stage);
}
static void button(int x,int y,int w,int h,const char *text,bool active,color_t color){
    panel(x,y,w,h,active?RGBA32(242,192,87,255):color);
    centered(FONT_SMALL,active?DARK:WHITE,x+2,y+(h+7)/2,w-4,"%s",text);
}

static void joker_row(void){
    panel(94,8,159,49,RGBA32(48,65,65,255));
    for(int pass=0;pass<2;pass++)for(int i=0;i<game.joker_n;i++){
        if(pass!=(focus_joker&&cursor==i))continue;
        Motion *m=&joker_motion[i];
        joker_transform(game.jokers[i],game.joker_ed[i],m->x,m->y+.7f*sinf(elapsed*.8f+i),m->w,m->a+.018f*sinf(elapsed*2+i*1.5f),m->pulse);
    }
    panel(258,8,55,49,RGBA32(48,65,65,255));
    for(int i=0;i<hard_limit(game.inv_n,3);i++)item_draw(game.inv[i],261+i*(game.inv_n>2?13:24),17,24);
    label(FONT_TINY,WHITE,95,69,130,"%s %d/%d",L("b_jokers"),game.joker_n,joker_limit(&game));
    centered(FONT_TINY,GOLD,232,69,83,"C-DOWN %d/%d",game.inv_n,inventory_limit(&game));
    if(focus_joker)centered(FONT_SMALL,GOLD,94,86,220,"%s",loc_item("joker",game.jokers[cursor],"name"));
}
static void sidebar(void){
    panel(5,6,82,228,RGBA32(62,67,68,255));
    panel(9,10,74,22,RGBA32(75,93,106,255));
    centered(FONT_SMALL,WHITE,11,25,70,"%s",blind_names[game.blind]);
    panel(9,36,74,42,RGBA32(37,47,51,255));
    if(game.blind==2)boss_draw(game.boss,12,50,22);else ui_draw(game.blind==0?"small":"big",12,50,22);
    centered(FONT_TINY,WHITE,10,46,72,"Pontue ao menos");
    centered(game.target>9999?FONT_SMALL:FONT_BODY,RED,35,62,46,"%" PRIu64,game.target);
    centered(FONT_TINY,GOLD,35,74,46,"$$%d",game.blind==2&&game.boss==BOSS_VESSEL?8:3+game.blind);
    panel(9,83,74,25,RGBA32(34,42,46,255));
    centered(FONT_TINY,WHITE,10,93,72,"Pontos da rodada");
    uint64_t visible=game.score;
    if(screen==SCORING){
        float transfer=score_phase==SCORE_TRANSFER?clamp01(phase_clock/.65f):score_phase==SCORE_CLEAR?1:0;
        if(transfer<1)visible=game.score-score_animation.total+(uint64_t)((double)score_animation.total*transfer);
    }
    centered(visible>99999?FONT_SMALL:FONT_BODY,WHITE,11,106,70,"%" PRIu64,visible);
    Score preview=game_score(&game,selected,game.hands==1);
    const char *name=screen==SCORING?hand_names[score_animation.poker.type]:selected?hand_names[preview.poker.type]:"";
    panel(9,112,74,25,RGBA32(40,46,50,255));
    centered(FONT_SMALL,WHITE,10,123,72,"%s",name);
    if(*name)centered(FONT_TINY,GOLD,10,134,72,"%s %d",L("level"),game.levels[screen==SCORING?score_animation.poker.type:preview.poker.type]);
    flame_draw(false,26,153,fire_amount,elapsed);flame_draw(true,67,153,fire_amount,elapsed+.23f);
    panel(9-(int)(chip_pulse*1),144,32+(int)(chip_pulse*2),22,RGBA32(0,147,236,255));
    panel(51-(int)(mult_pulse*1),144,32+(int)(mult_pulse*2),22,RGBA32(238,83,75,255));
    centered(FONT_SMALL,RED,40,160,14,"X");
    uint64_t chips=screen==SCORING?shown_chips:selected?preview.poker.chips:0;
    double mult=screen==SCORING?shown_mult:selected?preview.poker.mult:0;
    centered(chips>999?FONT_SMALL:FONT_BODY,WHITE,10,160,30,"%" PRIu64,chips);
    centered(mult>999?FONT_SMALL:FONT_BODY,WHITE,52,160,30,"%.4g",mult);
    panel(9,174,30,24,RGBA32(35,44,49,255));panel(43,174,40,24,RGBA32(35,44,49,255));
    centered(FONT_TINY,WHITE,10,183,28,"Mãos");centered(FONT_BODY,BLUE,10,198,28,"%d",game.hands);
    centered(FONT_TINY,WHITE,44,183,38,"Descartes");centered(FONT_BODY,RED,44,198,38,"%d",game.discards);
    panel(9,202,74,14,RGBA32(35,44,49,255));centered(FONT_BODY,GOLD,10,215,72,"$$%d",game.money);
    centered(FONT_TINY,GOLD,9,223,35,"%s",L("k_ante"));centered(FONT_TINY,GOLD,9,233,35,"%d/8",game.ante);
    centered(FONT_TINY,WHITE,47,223,36,"%s",L("round"));centered(FONT_TINY,WHITE,47,233,36,"%d",game.rounds_won+1);
}
static void title_draw(void){
    ui_draw("logo",59,-3,202);
    float age=elapsed-title_since,angle=.018f*sinf(elapsed*2);
    if(menu_choice<0||age<4.04f)card_transform(51,160,63+.6f*sinf(elapsed*.666f),44.4f,angle,0,false);
    else if(age<4.6f)card_transform(51,160,63,44.4f*fmaxf(.01f,1-(age-4.04f)/.56f),angle,0,false);
    else if(age>5.08f)title_preview_draw(160,63,44.4f*clamp01((age-5.08f)/.5f),angle);
    const char *items[TITLE_COMMANDS+1];int n=0;
    if(run_active)items[n++]=L("b_continue");
    items[n++]=L("b_new_run");items[n++]=L("b_collection");items[n++]=L("b_options");items[n++]=L("controls");
    for(int i=0;i<n;i++){
        button(66,114+(TITLE_COMMANDS+1-n+i)*18,188,16,items[i],title_cursor==i,
               i==(run_active?1:0)?RGBA32(173,66,61,255):RGBA32(54,78,85,255));
    }
    bool language_focused=title_cursor==n;
    panel(190,206,114,22,language_focused?RGBA32(242,192,87,255):RGBA32(54,78,85,255));
    centered(FONT_TINY,language_focused?DARK:WHITE,194,214,106,"> %s",L("language"));
    centered(FONT_SELECT,language_focused?DARK:WHITE,194,225,106,"%s",language_name(settings.language));
#ifdef BALATRO_LAB
    label(FONT_TINY,GOLD,8,231,160,"N64 v" BALATRO_VERSION " LAB");
#else
    label(FONT_TINY,WHITE,8,231,120,"N64 v" BALATRO_VERSION);
#endif
}

static void blind_draw(void){
    panel(8,8,304,223,RGBA32(42,57,62,255));
    centered(FONT_LARGE,WHITE,16,33,288,"Escolha seu Blind");
    centered(FONT_BODY,GOLD,16,52,288,"Ante %d de 8  |  $$%d",game.ante,game.money);
    for(int i=0;i<3;i++){
        int x=15+i*98;bool active=i==game.blind;
        panel(x,67,92,113,active?RGBA32(68,106,89,255):RGBA32(49,65,70,255));
        if(i==2)boss_draw(game.boss,x+28,78,36);else ui_draw(i==0?"small":"big",x+28,78,36);
        centered(FONT_SMALL,active?WHITE:MUTED,x+3,132,86,"%s",blind_names[i]);
        
        centered(FONT_BODY,active?RED:MUTED,x+3,151,86,"%" PRIu64,blind_target(&game,i));
        centered(FONT_SMALL,active?GOLD:MUTED,x+3,169,86,i<game.blind?"Vencido":active?"A selecionar":"Em seguida");
    }
    if(joker_count(&game,JK_CHICOT))centered(FONT_SMALL,GREEN,22,199,276,"%s   %s",loc_item("joker",JK_CHICOT,"name"),L("k_disabled_ex"));
    else centered(FONT_SMALL,WHITE,22,199,276,"%s",loc_item("boss",game.boss,"text"));
    if(voucher(&game,DIRECTOR)&&game.ante!=8&&(!game.shop.boss_rolled||voucher(&game,RETCON)))
        centered(FONT_SMALL,GOLD,17,220,286,"A %s   R %s $$10",L("b_play_hand"),L("k_reroll"));
    else centered(FONT_TINY,MUTED,12,221,296,"A %s  |  C-LEFT %s  |  C-DOWN %s",L("b_play_hand"),L("b_deck"),L("b_stat_consumables"));
}
static void play_draw(void){
    sidebar();joker_row();
    /* Deck sits at the right of the hand, like the PC layout. */
    ui_draw("back",294,170,22);ui_draw("back",292,168,22);
    centered(FONT_TINY,WHITE,290,207,27,"%d/%d",game.deck_n-game.drawn,game.deck_n);
    for(int i=0;i<game.hand_n;i++){
        bool focus=screen==PLAYING&&!focus_joker&&cursor==i;
        if(!focus)animated_card(game.hand[i],false);
    }
    if(screen==PLAYING&&game.hand_n&&!focus_joker)animated_card(game.hand[cursor],true);
    if(screen==SCORING||screen==DISCARDING){
        for(int i=0;i<flight_n;i++)animated_card(flight_cards[i],false);
    }
    if(screen==SCORING){
        if(score_phase==SCORE_STEPS&&score_step>=0){
            const ScoreEvent *e=&score_trace.events[score_step];
            bool multi=e->kind==SCORE_ADD_MULT||e->kind==SCORE_X_MULT;
            if(e->kind!=SCORE_BASE){
                int x=193,y=84,accent=multi?RED:BLUE;
                if(e->card>=0)x=(int)card_motion[score_animation.cards[e->card]].x;
                else if(e->card< -1){x=(int)card_motion[-2-e->card].x;y=154;}
                else if(e->joker_slot>=0)x=(int)joker_motion[e->joker_slot].x;
                if(e->joker_slot>=0){
                    int label_y=e->card< -1?84:153;
                    centered(FONT_SMALL,DARK,96,label_y+1,214,"%s",loc_item("joker",game.jokers[e->joker_slot],"name"));
                    centered(FONT_SMALL,WHITE,95,label_y,214,"%s",loc_item("joker",game.jokers[e->joker_slot],"name"));
                }
                char pop[192];
                if(e->kind==SCORE_AGAIN||e->kind==SCORE_BREAK||e->kind==SCORE_TAROT){
                    snprintf(pop,sizeof(pop),"%s",e->kind==SCORE_AGAIN?L("k_again_ex"):e->kind==SCORE_BREAK?loc_item("enh",GLASS,"name"):L("k_plus_tarot"));
                    accent=GOLD;
                }else if(e->kind==SCORE_CASH){snprintf(pop,sizeof(pop),"+$$%d",(int)e->amount);accent=GOLD;}
                else if(multi)snprintf(pop,sizeof(pop),"%s%.4g %s",e->kind==SCORE_X_MULT?"X":"+",e->amount,L("k_mult"));
                else snprintf(pop,sizeof(pop),"+%d",(int)e->amount);
                int minx=strlen(pop)>4?143:112,maxx=strlen(pop)>4?263:284;
                if(x<minx)x=minx;
                if(x>maxx)x=maxx;
                score_pop(x,y,FONT_BODY,accent,clamp01(phase_clock/event_duration(e)),pop);
            }
        }else if(score_phase==SCORE_COMBINE||score_phase==SCORE_TRANSFER){
            char total[32];snprintf(total,sizeof(total),"%" PRIu64,score_animation.total);
            score_pop(193,154,FONT_LARGE,GOLD,score_phase==SCORE_COMBINE?clamp01(phase_clock/.8f):1,total);
        }
    }else if(screen==PLAYING&&!focus_joker){
        if(!selected)centered(FONT_SMALL,MUTED,96,125,188,"Selecione até cinco cartas");
        centered(FONT_TINY,MUTED,125,69,103,game.sort_by_suit?"Por naipe":"Por valor");
    }
    button(95,219,66,15,"L Jogar mão",false,RGBA32(0,119,181,255));
    button(166,219,77,15,"R Descartar",false,RGBA32(185,72,63,255));
    button(248,219,65,15,"Z Descrição",false,RGBA32(60,79,84,255));
}

#include "screens.inc"
static void collection_draw(void){
    panel(6,5,308,229,RGBA32(42,58,64,255));
    centered(FONT_BODY,WHITE,12,23,296,"%s  |  %d/%d",L("b_collection"),collection_cursor+1,JOKER_COUNT);
    int page=collection_cursor/6;
    for(int k=0;k<6;k++){
        int id=page*6+k;if(id>=JOKER_COUNT)break;
        int x=10+(k%3)*102,y=30+(k/3)*91;bool focus=id==collection_cursor;
        if(focus)panel(x+18,y,66,71,RGBA32(225,179,77,255));
        if(progress_unlocked(&progress,id))joker_draw(id,0,x+27,y+3,48);
        else {ui_draw("back",x+27,y+3,48);centered(FONT_TINY,GOLD,x+3,y+35,94,"Bloqueado");}
        centered(FONT_SMALL,focus?GOLD:WHITE,x+2,y+79,94,"%s",loc_item("joker",id,"name"));
    }
    centered(FONT_SMALL,MUTED,10,231,300,"A/Z descrição  |  L/R página  |  B voltar");
}
static void help_draw(void){
    panel(8,8,304,224,RGBA32(41,57,63,255));
    centered(FONT_LARGE,WHITE,18,34,284,"%s",L("controls"));
    const char *keys[]={"D-PAD / STICK","A","B","Z","L","R","C-LEFT / RIGHT","A + D-PAD","C-UP","C-DOWN"};
    char actions[10][256];
    snprintf(actions[0],sizeof(actions[0]),"%s",L("move"));
    snprintf(actions[1],sizeof(actions[1]),"%s / %s",L("b_select"),L("b_buy"));
    snprintf(actions[2],sizeof(actions[2]),"%s",L("b_back"));
    snprintf(actions[3],sizeof(actions[3]),"%s",L("inspect"));
    snprintf(actions[4],sizeof(actions[4]),"%s / %s",L("b_play_hand"),L("b_sell"));
    snprintf(actions[5],sizeof(actions[5]),"%s / %s",L("b_discard"),L("k_reroll"));
    snprintf(actions[6],sizeof(actions[6]),"%s / %s",L("k_rank"),L("k_suit"));
    snprintf(actions[7],sizeof(actions[7]),"%s",L("reorder"));
    snprintf(actions[8],sizeof(actions[8]),"%s / %s",L("b_poker_hands"),L("b_booster_packs"));
    snprintf(actions[9],sizeof(actions[9]),"%s",L("b_stat_consumables"));
    for(int i=0;i<10;i++){
        label(FONT_TINY,GOLD,19,50+i*15,101,"%s",keys[i]);
        label(FONT_SMALL,WHITE,122,50+i*15,176,"%s",actions[i]);
    }
    centered(FONT_SMALL,GOLD,15,207,290,"Z: %s  |  C-DOWN: %s",L("b_options"),L(sound_is_muted()?"off":"on"));
    centered(FONT_TINY,MUTED,14,227,292,"A/B/START: %s  |  R: %s",L("b_continue"),L("b_new_run"));
}
static void options_draw(void){
    panel(12,10,296,220,RGBA32(41,57,63,255));
    centered(FONT_LARGE,WHITE,20,38,280,"%s",L("b_options"));
    const char *names[]={L("language"),L("resolution"),L("speed"),L("b_sounds"),L("b_poker_hands")};
    for(int i=0;i<5;i++){
        int y=49+i*30;bool active=i==options_cursor;
        panel(22,y,276,26,active?RGBA32(87,116,99,255):RGBA32(49,65,70,255));
        label(FONT_SMALL,WHITE,29,y+17,142,"%s",names[i]);
        if(i==0)centered(FONT_SELECT,GOLD,172,y+17,119,"%s",language_name(settings.language));
        else if(i==1)centered(FONT_SMALL,GOLD,174,y+17,117,settings.hires?"640 x 480":"320 x 240");
        else if(i==2)centered(FONT_SMALL,GOLD,174,y+17,117,"%dx",1<<settings.speed);
        else if(i==3)centered(FONT_SMALL,GOLD,174,y+17,117,"%s",L(settings.audio?"on":"off"));
        else centered(FONT_SMALL,GOLD,174,y+17,117,"A");
    }
    centered(FONT_TINY,MUTED,20,220,280,"A: %s | B: %s",L("b_select"),L("b_back"));
}
static void languages_draw(void){
    panel(7,8,306,224,RGBA32(41,57,63,255));
    centered(FONT_LARGE,WHITE,16,34,288,"%s",L("language"));
    for(int i=0;i<LANGUAGE_COUNT;i++){
        int x=13+(i%3)*99,y=47+(i/3)*32;
        panel(x,y,95,27,i==language_cursor?RGBA32(91,120,96,255):RGBA32(48,66,70,255));
        centered(FONT_SELECT,i==settings.language?GOLD:WHITE,x+2,y+18,91,"%s",language_name(i));
    }
    centered(FONT_TINY,MUTED,15,224,290,"A: %s | B: %s",L("b_select"),L("b_back"));
}
static void hand_levels_draw(void){
    panel(9,8,302,224,RGBA32(41,57,63,255));
    centered(FONT_BODY,WHITE,17,32,286,"%s",L("b_poker_hands"));
    for(int t=0;t<HAND_TYPES;t++){
        if(!planet_visible(&game,t))continue;
        int y=40+t*15;
        panel(18,y,284,13,RGBA32(48,65,68,255));
        label(FONT_SMALL,WHITE,23,y+11,139,"%s",hand_names[t]);
        centered(FONT_TINY,GOLD,166,y+11,43,"%s %u",L("level"),game.levels[t]);
        centered(FONT_SMALL,BLUE,212,y+11,39,"%lu",(unsigned long)hand_base_chips(&game,t));
        centered(FONT_SMALL,RED,251,y+11,47,"X%lu",(unsigned long)hand_base_mult(&game,t));
    }
    if(extra_return==PLAYING)centered(FONT_TINY,MUTED,12,228,296,"C-LEFT %s  |  C-RIGHT %s  |  B %s",L("b_deck"),L("b_vouchers"),L("b_back"));
    else centered(FONT_TINY,MUTED,15,225,290,"B %s",L("b_back"));
}
static void result_draw(bool won){
    panel(26,34,268,173,RGBA32(43,60,66,255));
    centered(FONT_LARGE,won?GREEN:RED,36,68,248,won?"Você venceu!":"Fim da tentativa");
    centered(FONT_BODY,WHITE,40,101,240,"Ante %d  |  %d blinds vencidos",game.ante,game.rounds_won);
    centered(FONT_BODY,GOLD,40,128,240,"Melhor mão: %" PRIu64,game.best_hand);
    centered(FONT_BODY,WHITE,40,166,240,"A nova tentativa");centered(FONT_SMALL,MUTED,40,192,240,"B menu principal");
}
static void draw(void){
    surface_t *fb=display_get();rdpq_attach(fb,NULL);
    blind_names[2]=loc_item("boss",game.boss,"name");
    background_draw(elapsed,screen==TITLE,game.blind==2&&screen!=TITLE?game.boss:-1);
    switch(screen){
        case TITLE:title_draw();break;case BLIND_SELECT:blind_draw();break;
        case PLAYING:case SCORING:case DEALING:case DISCARDING:play_draw();break;case REWARD:reward_draw();break;
        case SHOP:shop_draw();break;case INSPECTION:inspection_draw();break;
        case COLLECTION:collection_draw();break;case HELP:help_draw();break;
        case LOST:result_draw(false);break;case VICTORY:result_draw(true);break;
        case OPTIONS:options_draw();break;case LANGUAGES:languages_draw();break;case HAND_LEVELS:hand_levels_draw();break;case PACK:case BAG:choice_draw();break;
        case BOOK:book_draw();break;case TARGETS:targets_draw();break;
    }
    if(notice_time>0){panel(83,96,230,43,RGBA32(49,64,69,255));centered(FONT_BODY,GOLD,89,113,218,"%s",notice);}
#ifdef BALATRO_LAB
    if(screen!=TITLE){panel(291,6,23,12,RGBA32(42,57,62,255));centered(FONT_TINY,GOLD,291,15,23,"LAB");}
#endif
    if(save_storage_busy())panel(308,7,4,4,RGBA32(242,190,84,255));
    rdpq_detach_show();
}
static void load_initial_save(void){
    game_new(&game,1);progress_new(&progress);
    stable=(SaveSnapshot){.game=game,.progress=progress,.settings=settings};
    if(save_storage_init(&stable)){game=stable.game;progress=stable.progress;settings=stable.settings;run_active=stable.has_run;}
}
int main(void){
    debug_init_emulog();debug_init_usblog();joypad_init();
    load_initial_save();
    display_init(settings.hires?RESOLUTION_640x480:RESOLUTION_320x240,DEPTH_16_BPP,2,GAMMA_NONE,settings.hires?FILTERS_DISABLED:FILTERS_RESAMPLE);
#if defined(BALATRO_LAB) && !defined(HOST_UI)
    lab_banner();
#endif
    assert(dfs_init(DFS_DEFAULT_LOCATION)==DFS_ESUCCESS);rdpq_init();
    debugf("Balatro N64 v" BALATRO_VERSION " RAM=%lu video=%d language=%d\n",(unsigned long)get_memory_size(),settings.hires?640:320,settings.language);
    localization_load(settings.language);refresh_names();presentation_init(settings.language,settings.hires);sound_init();if(!settings.audio)sound_toggle();
#if defined(NATIVE_QA) && NATIVE_QA == 2
    progress.blueprint_unlocked=true;
#endif
    prepare_title();
    uint64_t last=get_ticks();
    for(;;){
        sound_pump();uint64_t now=get_ticks();float dt=(float)(now-last)/TICKS_PER_SECOND;last=now;
#ifdef NATIVE_QA
        static float measured_seconds;static int measured_frames;
        measured_seconds+=dt;measured_frames++;
        if(measured_seconds>=3){debugf("QA FPS %.1f screen=%d selected=%u\n",measured_frames/measured_seconds,screen,selected);measured_seconds=0;measured_frames=0;}
#endif
        if(dt>.1f)dt=.1f;
        elapsed+=dt;
        if(notice_time>0)notice_time-=dt;
        input(dt);
        animation_update(dt*(1<<settings.speed));
        sound_pump();save_storage_tick();
        int kind=game.shop.pack?(game.shop.pack-1)%5+1:0;
        int track=kind==CELESTIAL?2:kind?1:screen==SHOP?3:game.blind==2&&screen!=TITLE&&screen!=COLLECTION?4:0;
        sound_update(dt,track,screen==LOST);draw();sound_pump();
    }
}

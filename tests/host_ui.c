/* Exercise the actual game controller, scene code, converted art and language
 * assets on Linux. Drawing stubs approximate the compositor; no DMA, sound,
 * PIF, video timing, analog output or microcode is emulated here. */
#include "libdragon.h"
#include "../src/presentation.c"
#include "../src/localization.c"
#define main cartridge_main
#include "../src/main.c"
#undef main
static SaveSnapshot stored_snapshot;
static bool restore_snapshot;
bool save_storage_init(SaveSnapshot *s){
    if(!restore_snapshot)return false;
    *s=stored_snapshot;
    return true;
}
void save_storage_tick(void){}
bool save_storage_busy(void){return false;}
bool save_storage_available(void){return true;}
void save_storage_request(const SaveSnapshot *s){
    uint8_t b[SAVE_RECORD_SIZE];SaveSnapshot v;uint32_t serial;
    save_encode(b,s,1);assert(save_decode(b,&v,&serial));assert(serial==1);
    stored_snapshot=v;
}
static void shot(const char *name){
    frame_scale=ui_scale;render_frame=1;notice_time=0;
    draw();render_frame=0;
    char path[128];snprintf(path,sizeof(path),"build/%s.ppm",name);
    FILE *f=fopen(path,"wb");assert(f);fprintf(f,"P6\n%d %d\n255\n",320*frame_scale,240*frame_scale);
    fwrite(frame_rgb,1,320*240*3*frame_scale*frame_scale,f);fclose(f);
}
static void frame(void){elapsed+=.06f;input(.06f);animation_update(.06f);draw();}
#define press(key) do{buttons=(joypad_buttons_t){.key=1};frame();buttons=(joypad_buttons_t){0};frame();}while(0)
static void wait_ready(void){
    for(int i=0;i<2000&&(screen==DEALING||screen==SCORING||screen==DISCARDING);i++)frame();
}
int main(void){
    load_initial_save();
    assert(settings.language==LANGUAGE_ENGLISH&&!run_active);
    localization_load(settings.language);refresh_names();presentation_init(settings.language,true);sound_init();prepare_title();
    shot("title_english");press(d_right);press(a);
    assert(screen==LANGUAGES&&language_cursor==LANGUAGE_ENGLISH);
    press(d_left);press(b);
    assert(screen==TITLE&&settings.language==LANGUAGE_ENGLISH);
    press(a);press(d_left);press(a);
    assert(screen==TITLE&&settings.language==0&&stored_snapshot.settings.language==0);
    shot("title_portuguese");
    press(d_left);press(d_up);press(a);press(a);
    assert(screen==LANGUAGES&&language_return==OPTIONS);
    press(d_right);press(b);assert(screen==OPTIONS&&settings.language==0);
    press(b);press(d_up);press(d_up);press(a);
    assert(screen==BLIND_SELECT&&stored_snapshot.has_run);
    const int saved_money=game.money;
    settings.language=LANGUAGE_ENGLISH;restore_snapshot=true;
    load_initial_save();assert(settings.language==0&&run_active&&game.money==saved_money);
    change_screen(TITLE);
    press(d_right);press(a);assert(screen==LANGUAGES);
    press(d_right);press(a);
    assert(screen==TITLE&&settings.language==LANGUAGE_ENGLISH);
    assert(stored_snapshot.has_run&&stored_snapshot.game.money==saved_money);
    shot("title_continue");press(d_left);press(d_down);press(d_down);press(a);
    assert(screen==BLIND_SELECT&&run_active&&game.money==saved_money);
    puts("Title language entry, default English, cancel routes, saved preference and Continue passed.");
    shot("blind");
    press(a);wait_ready();assert(screen==PLAYING);shot("play");
#ifdef BALATRO_LAB
    assert(game.money==50&&game.hand_n==8&&game.hand[0]==51&&game.cards[game.hand[4]].seal==BLUE_SEAL);
    shot("lab_table");press(z);shot("lab_glass");press(b);
    for(int i=0;i<4;i++){press(a);press(d_right);}
    press(z);shot("lab_gold");press(b);press(l);
    for(int t=0;t<2000&&screen==SCORING;t++){
        frame();
        if(score_phase==SCORE_STEPS&&score_step==1&&phase_clock>=.15f&&phase_clock<.21f)shot("lab_pop");
        if(score_phase==SCORE_COMBINE&&phase_clock<.061f)shot("lab_score");
    }
    assert(screen==REWARD&&game.reward_cards==3&&game.inv_n==2&&game.inv[1]==PLANET+FOUR_KIND);
    shot("lab_reward");press(a);assert(screen==SHOP&&game.shop.voucher==CRYSTAL);shot("lab_shop");
    press(d_down);press(a);assert(screen==PACK&&game.shop.picks==2);
    shot("lab_soul");press(a);assert(screen==PACK&&game.jokers[2]>=JK_CANIO);
    press(a);assert(screen==TARGETS);press(a);press(l);assert(screen==SHOP);
    press(d_down);press(d_right);press(a);press(a);press(a);press(l);assert(screen==PACK);
    press(b);assert(screen==SHOP);
    printf("LAB controller sequence passed: four Aces, score %llu, Gold and Blue seal, Mars, Soul -> Joker %d, Justice, Trance.\n",(unsigned long long)game.score,game.jokers[2]);
    return 0;
#endif
    press(a);press(r);wait_ready();assert(screen==PLAYING&&game.discards==3);
    press(c_up);press(c_left);assert(screen==BOOK);press(z);assert(screen==INSPECTION);press(b);press(b);
    assert(screen==PLAYING);
    /* Dedicated fixture only on the host. */
    game.cards[game.hand[1]]=(Card){12,GOLD_CARD,BLUE_SEAL,HOLO};
    game.cards[game.hand[2]]=(Card){22,STEEL,RED_SEAL,POLY};
    game.cards[game.hand[3]]=(Card){1,GLASS,PURPLE_SEAL,FOIL};
    game.cards[game.hand[4]]=(Card){31,STONE,NO_SEAL,0};
    game.joker_n=3;game.jokers[0]=JK_BARON;game.jokers[1]=JK_JOKER;game.jokers[2]=JK_PHOTO;
    game.money=40;game.target=1;
    for(int i=0;i<20;i++)frame();
    press(d_right);shot("modified");press(z);shot("inspect");press(b);press(d_left);
    press(a);press(l);wait_ready();assert(screen==REWARD&&game.inv_n==1);shot("reward");
    press(a);assert(screen==SHOP);shot("shop");press(c_down);shot("inventory");
    press(a);assert(screen==SHOP&&game.inv_n==0);
    press(d_down);press(d_right);press(a);assert(screen==PACK&&game.shop.pack==ARCANA);
    shot("pack");
    game.shop.choices[0]=(Offer){.kind=USE_ITEM,.id=DEATH};
    int left=game.hand[0],right=game.hand[1];
    press(a);press(a);press(d_right);press(a);press(r);assert(game.hand[0]==right);shot("death");press(b);
    assert(screen==PACK&&game.hand[0]==left&&game.hand[1]==right&&game.shop.picks==1);
    game.shop.choices[0]=(Offer){.kind=USE_ITEM,.id=JUSTICE};
    checkpoint(PACK);continue_game();press(a);assert(screen==TARGETS);press(a);shot("targets");
    int id=game.hand[0];press(l);assert(screen==SHOP&&game.cards[id].enh==GLASS);
    press(c_left);shot("deck");press(c_right);shot("vouchers");press(b);
    press(d_down);press(d_right);press(d_right);press(z);shot("coupon");press(b);
    press(a);assert(game.vouchers);
    press(d_down);press(a);assert(screen==BLIND_SELECT);
    press(a);wait_ready();press(start);shot("controls");press(z);press(d_down);press(a);press(b);press(b);
    assert(screen==PLAYING&&!settings.hires);shot("low");
    press(start);press(z);press(d_down);press(a);press(b);press(b);
    game.inv_n=8;game.negative_inv=0xfc;
    for(int i=0;i<8;i++)game.inv[i]=i;
    press(c_down);press(d_left);assert(pick_index==7);shot("bag_page");press(l);
    assert(game.inv_n==7&&game.negative_inv==124&&screen==PLAYING);
    game.inv_n=0;game.negative_inv=0;
    progress.legendary=31;game.yorick=24;
    begin_inspection(6,LIQUIDATION);shot("unavailable");press(b);
    begin_inspection(6,OMEN);shot("omen");press(b);
    begin_inspection(2,JK_YORICK);shot("yorick");press(b);
    for(int l=0;l<LANGUAGE_COUNT;l++){
        settings.language=l;localization_load(l);refresh_names();presentation_apply(l,1);
        shot("locale");assert(screen==PLAYING);
        press(c_up);press(b);
        for(int id=0;id<CONSUMABLE_COUNT;id++){begin_inspection(4,id);draw();press(b);}
        for(int id=0;id<JOKER_COUNT;id++){begin_inspection(2,id);draw();press(b);}
        for(int id=0;id<VOUCHER_COUNT;id++){begin_inspection(6,id);draw();press(b);}
    }
    settings.language=0;localization_load(0);refresh_names();presentation_apply(0,1);
    game.cards[game.hand[0]]=(Card){.face=11};
    for(int i=1;i<4;i++)game.cards[game.hand[i]]=(Card){.face=(uint8_t)(i*13+11)};
    game.joker_n=0;cursor=0;selected=0;
    for(int i=0;i<4;i++){press(a);press(d_right);}
    press(l);
    for(int i=0;i<400&&screen==SCORING;i++){
        frame();
        if(score_phase==SCORE_STEPS&&score_step==3&&phase_clock>=.15f&&phase_clock<.21f){
            assert(score_trace.events[score_step].kind==SCORE_CARD&&score_trace.events[score_step].amount==10);
            shot("white_10");
            int white=0;
            for(int y=142;y<178;y++)for(int x=390;x<450;x++){
                const unsigned char *pixel=frame_rgb+3*(y*640+x);
                white+=pixel[0]==255&&pixel[1]==255&&pixel[2]==255;
            }
            assert(white>=50);
            printf("White +10 preview above third King: %d pure white pixels.\n",white);break;
        }
    }
    puts("Host input smoke: deal, discard, deck, inspect, play, reward, market, bag, pack resume, target, voucher, next blind, 320/640 and 15 locales passed.");
}

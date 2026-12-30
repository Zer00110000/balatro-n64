#ifndef BALATRO_PRESENTATION_H
#define BALATRO_PRESENTATION_H
#include <libdragon.h>
#include <stdbool.h>
#include "core.h"
enum {FONT_SMALL=1,FONT_BODY,FONT_LARGE,FONT_TINY,FONT_SELECT};
enum {WHITE,RED,BLUE,GOLD,MUTED,GREEN,DARK,POP_WHITE};
void presentation_init(int,bool);
void presentation_apply(int,bool);
void planet_draw(int,float,float,float);
void boss_draw(int,float,float,float);
void background_draw(float elapsed,bool menu,int boss);
void panel(int x,int y,int w,int h,color_t color);
void label(int font,int style,int x,int y,int width,const char *format,...) __attribute__((format(printf,6,7)));
void centered(int font,int style,int x,int y,int width,const char *format,...) __attribute__((format(printf,6,7)));
void item_draw(int,float,float,float);
void pack_draw(int,float,float,float);
void voucher_draw(int,float,float,float);
void playing_draw(Card card,float x,float y,float width);
void joker_draw(int joker,int ed,float x,float y,float width);
void card_transform(int card,float cx,float cy,float width,float angle,float pulse,bool back);
void card_turn_draw(Card card,float cx,float cy,float width,float angle,float pulse,float reveal);
void joker_transform(int joker,int ed,float cx,float cy,float width,float angle,float pulse);
void score_pop(int x,int baseline,int font,int accent,float age,const char *text);
void flame_draw(bool mult,float cx,float bottom,float amount,float elapsed);
void title_preview_set(int pool_index);
void title_preview_draw(float cx,float cy,float width,float angle);
void ui_draw(const char *name,float x,float y,float width);
void sound_init(void);
void sound_update(float dt,int track,bool lost);
void sound_pump(void);
void sound_effect(const char *name,float pitch,float volume);
void sound_toggle(void);
bool sound_is_muted(void);
#endif

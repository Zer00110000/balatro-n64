#include "presentation.h"
#include "localization.h"
#include <malloc.h>
#include <assert.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static sprite_t *logo,*back,*shop,*blind[3];
static sprite_t *flames[2][3];
static sprite_t *title_preview,*boss_icons[8];
static rdpq_font_t *fonts[5];
static int ui_scale=2;
static surface_t background[2];
static FILE *banks[2];
static uint16_t palette[256] __attribute__((aligned(16)));
static uint16_t menu_palette[256] __attribute__((aligned(16)));
static int current_buffer,last_frame=-1,last_scene=-1,last_boss=-2;
static wav64_t music[5],effects[10];
static bool effect_open[10];
static const char *effect_names[]={"button","cancel","highlight1","card1","cardSlide1","chips1","multhit1","coin1","win","negative","gold_seal","tarot1","tarot2","glass1","foil1","holo1","polychrome1","magic_crumple","cardFan2","crumple1","paper1"};
static float levels[5]={.35f,0,0,0,0},pitch_mod=1;
static bool muted=false;
static int effect_channel;

static void textv(bool center,int font,int style,int x,int y,int width,const char *fmt,va_list args){
    rdpq_set_mode_standard();
    x*=ui_scale;y*=ui_scale;width*=ui_scale;
    char str[2048];vsnprintf(str,sizeof(str),loc_text(fmt),args);
    const char *translated=loc_text(str);if(translated!=str)snprintf(str,sizeof(str),"%s",translated);
    if(center){
        /* Measure labels without truncation. Apart from cutting off translated
         * words, the SDK ellipsis fallback cannot handle very narrow labels. */
        rdpq_paragraph_t *text;
        for(;;){
            int bytes=strlen(str);
            text=rdpq_paragraph_build(&(rdpq_textparms_t){.disable_aa_fix=true,.style_id=style},font,str,&bytes);
            if(text->advance_x<=width+1||font==FONT_TINY||font==FONT_SELECT)break;
            rdpq_paragraph_free(text);
            font=font==FONT_LARGE?FONT_BODY:font==FONT_BODY?FONT_SMALL:FONT_TINY;
        }
        if(text->advance_x>width+8){
            rdpq_paragraph_free(text);int bytes=strlen(str);
            text=rdpq_paragraph_build(&(rdpq_textparms_t){.disable_aa_fix=true,.style_id=style,.width=width,.wrap=language_cjk()?WRAP_CHAR:WRAP_WORD,.align=ALIGN_CENTER},font,str,&bytes);
            rdpq_paragraph_render(text,x,y);
        }else rdpq_paragraph_render(text,x+(width-text->advance_x)*.5f,y);
        rdpq_paragraph_free(text);rdpq_set_mode_standard();return;
    }
    rdpq_text_print(&(rdpq_textparms_t){.disable_aa_fix=true,.style_id=style,.width=width,.wrap=language_cjk()?WRAP_CHAR:WRAP_WORD,
        .align=ALIGN_LEFT},font,x,y,str);
    rdpq_set_mode_standard();
}
void label(int font,int style,int x,int y,int width,const char *fmt,...){
    va_list args;va_start(args,fmt);textv(false,font,style,x,y,width,fmt,args);va_end(args);
}
void centered(int font,int style,int x,int y,int width,const char *fmt,...){
    va_list args;va_start(args,fmt);textv(true,font,style,x,y,width,fmt,args);va_end(args);
}
static void box(int x,int y,int w,int h,color_t c){rdpq_set_mode_fill(c);rdpq_fill_rectangle(x*ui_scale,y*ui_scale,(x+w)*ui_scale,(y+h)*ui_scale);}
/* The PC status text has white foreground and a coloured burst behind it.
 * Use a small stepped flash and a high-contrast offset shadow in both modes. */
void score_pop(int x,int baseline,int font,int accent,float age,const char *text){
    color_t tint=accent==RED?RGBA32(237,74,64,255):accent==BLUE?RGBA32(0,145,236,255):RGBA32(239,185,71,255);
    int y=baseline-(int)(age*4.f),radius=age<.12f?2:age<.55f?4:age<.78f?3:1;
    if(age<.9f){
        box(x-radius,y-4-radius,radius*2,radius*2,tint);
        box(x-radius-1,y-3,2*radius+2,2,tint);
        if(age<.55f){
            int sp=radius+2+(int)(age*9);
            box(x-sp-2,y-6,2,2,tint);box(x+sp,y-2,2,2,tint);
        }
    }
    centered(font,DARK,x-49,y+2,100,"%s",text);
    centered(font,POP_WHITE,x-50,y,100,"%s",text);
}
void panel(int x,int y,int w,int h,color_t c){
    box(x+2,y+3,w-2,h,RGBA32(15,22,25,255));
    box(x+2,y,w-4,h,c);box(x,y+2,w,h-4,c);
}
static void sprite_draw(sprite_t *s,float x,float y,float width){
    /* Text uploads can leave several tiles referring to the same TMEM.
     * Finish those consumers before a large sprite replaces the whole TMEM. */
    rdpq_sync_pipe();rdpq_sync_tile();rdpq_sync_load();
    rdpq_set_mode_standard();rdpq_mode_filter(FILTER_POINT);rdpq_mode_alphacompare(1);
    float scale=width*ui_scale/s->width;
    rdpq_sprite_blit(s,x*ui_scale,y*ui_scale,&(rdpq_blitparms_t){.scale_x=scale,.scale_y=scale});
}
#include "art.inc"
static void transform_flip(sprite_t *s,float x,float y,float width,float angle,float pulse,float flip){
    float scale=width*ui_scale/s->width;
    rdpq_blitparms_t p={.cx=s->width/2,.cy=s->height/2,.scale_x=scale*(1+.07f*pulse)*flip,
        .scale_y=scale*(1-.035f*pulse),.theta=angle};
    /* A flat rotated quad gives the same offset shadow without streaming the
     * 71x95 texture twice for every animated card. */
    float hw=(s->width*.5f-.8f)*p.scale_x,hh=(s->height*.5f-.8f)*p.scale_y;
    const float local[4][2]={{-hw,-hh},{hw,-hh},{hw,hh},{-hw,hh}};
    float v[4][2],c=cosf(angle),sn=sinf(angle);
    for(int i=0;i<4;i++){
        v[i][0]=(x+2)*ui_scale+local[i][0]*c-local[i][1]*sn;
        v[i][1]=(y+3)*ui_scale+local[i][0]*sn+local[i][1]*c;
    }
    rdpq_set_mode_standard();rdpq_mode_combiner(RDPQ_COMBINER_FLAT);
    rdpq_set_prim_color(RGBA32(24,31,31,255));
    rdpq_triangle(&TRIFMT_FILL,v[0],v[1],v[2]);rdpq_triangle(&TRIFMT_FILL,v[0],v[2],v[3]);
    rdpq_sync_pipe();rdpq_sync_tile();rdpq_sync_load();
    rdpq_set_mode_standard();rdpq_mode_alphacompare(1);rdpq_mode_filter(FILTER_POINT);
    rdpq_sprite_blit(s,x*ui_scale,y*ui_scale,&p);
}
static void transform(sprite_t *s,float x,float y,float width,float angle,float pulse){
    transform_flip(s,x,y,width,angle,pulse,1);
}
void card_turn_draw(Card card,float x,float y,float width,float angle,float pulse,float reveal){
    if(card.face>=52)return;
    float flip=fmaxf(.04f,fabsf(cosf(reveal*3.14159265f)));
    transform_flip(reveal<.5f?back:playing_card(card),x,y,width,angle,pulse,flip);
}
void card_transform(int id,float cx,float cy,float w,float angle,float pulse,bool facedown){
    if(id>=0&&id<52)transform(facedown?back:art(ART_CARD,id,0,0,0),cx,cy,w,angle,pulse);
}
void joker_transform(int id,int ed,float cx,float cy,float w,float angle,float pulse){
    if(id>=0&&id<JOKER_COUNT)transform(art(ART_JOKER,id,0,0,ed),cx,cy,w,angle,pulse);
}
void title_preview_set(int index){
    rdpq_sync_full(NULL,NULL);rspq_wait();
    if(title_preview){sprite_free(title_preview);title_preview=NULL;}
    if(index>=0){char path[80];snprintf(path,sizeof(path),"rom:/ui/title_locked%02d.sprite",index);
        title_preview=sprite_load(path);assert(title_preview);}
}
void title_preview_draw(float cx,float cy,float width,float angle){
    if(title_preview&&width>.5f)transform(title_preview,cx,cy,width,angle,0);
}
void flame_draw(bool mult,float cx,float bottom,float amount,float elapsed){
    if(amount<.12f)return;
    int level=amount<2.5f?0:amount<4.7f?1:2;
    float scale=fminf(1.7f,.8f+amount*.13f)*ui_scale;
    rdpq_set_mode_standard();rdpq_mode_alphacompare(1);rdpq_mode_filter(FILTER_POINT);
    rdpq_sprite_blit(flames[mult][level],cx*ui_scale,bottom*ui_scale,&(rdpq_blitparms_t){
        .s0=0,.t0=((int)(elapsed*20)%16)*40,.width=32,.height=40,
        .cx=16,.cy=37,.scale_x=scale,.scale_y=scale});
}
void ui_draw(const char *name,float x,float y,float width){
    sprite_t *s=back;
    if(!strcmp(name,"logo"))s=logo;else if(!strcmp(name,"shop"))s=shop;
    else if(!strcmp(name,"small"))s=blind[0];else if(!strcmp(name,"big"))s=blind[1];else if(!strcmp(name,"boss"))s=blind[2];
    sprite_draw(s,x,y,width);
}

static void load_fonts(int lang){
 const char *names[]={"small","body","large","tiny","selector"};
 const color_t colors[]={RGBA32(243,242,231,255),RGBA32(239,84,75,255),RGBA32(0,146,235,255),RGBA32(242,190,84,255),RGBA32(159,177,178,255),RGBA32(80,190,142,255),RGBA32(48,64,68,255),RGBA32(255,255,255,255)};
 for(int i=0;i<5;i++)if(fonts[i]){rdpq_text_unregister_font(i+1);rdpq_font_free(fonts[i]);fonts[i]=NULL;}
 for(int i=0;i<5;i++){
  char path[100];if(i==4)snprintf(path,sizeof(path),"rom:/fonts/selector_%d/selector.font64",ui_scale);
  else snprintf(path,sizeof(path),"rom:/fonts/%s_%d/%s.font64",language_code(lang),ui_scale,names[i]);
  fonts[i]=rdpq_font_load(path);assert(fonts[i]);for(int j=0;j<8;j++)rdpq_font_style(fonts[i],j,&(rdpq_fontstyle_t){.color=colors[j]});rdpq_text_register_font(i+1,fonts[i]);
 }
}
static void free_card_art(void){
 reset_art();
 if(back){sprite_free(back);back=NULL;}
}
static void load_card_art(void){
 back=sprite_load(ui_scale==1?"rom:/ui/back_small.sprite":"rom:/ui/back.sprite");assert(back);
}
void presentation_apply(int lang,bool hi){
 rdpq_sync_full(NULL,NULL);rspq_wait();
 for(int i=0;i<5;i++)if(fonts[i]){rdpq_text_unregister_font(i+1);rdpq_font_free(fonts[i]);fonts[i]=NULL;}
 title_preview_set(-1);
 bool changed=ui_scale!=(hi?2:1);
 if(changed)free_card_art();else reset_art();
 if(ui_scale!=(hi?2:1)){display_close();ui_scale=hi?2:1;display_init(hi?RESOLUTION_640x480:RESOLUTION_320x240,DEPTH_16_BPP,2,GAMMA_NONE,hi?FILTERS_DISABLED:FILTERS_RESAMPLE);}
 if(changed)load_card_art();
 load_fonts(lang);struct mallinfo m=mallinfo();debugf("VIDEO scale=%d language=%d heap=%d free=%d\n",ui_scale,lang,m.uordblks,m.fordblks);
}
void planet_draw(int id,float x,float y,float w){item_draw(PLANET+id,x,y,w);}
void boss_draw(int id,float x,float y,float w){if(id>=0&&id<8)sprite_draw(boss_icons[id],x,y,w);}
void presentation_init(int lang,bool hi){
 ui_scale=hi?2:1;load_fonts(lang);
    load_card_art();
    logo=sprite_load("rom:/ui/balatro.sprite");
    shop=sprite_load("rom:/ui/ShopSignAnimation.sprite");
    blind[0]=sprite_load("rom:/ui/small.sprite");blind[1]=sprite_load("rom:/ui/big.sprite");blind[2]=sprite_load("rom:/ui/boss.sprite");
    for(int colour=0;colour<2;colour++)for(int level=0;level<3;level++){
        char p[80];snprintf(p,sizeof(p),"rom:/ui/flame_%s%d.sprite",colour?"red":"blue",level);
        flames[colour][level]=sprite_load(p);assert(flames[colour][level]);
    }
    for(int i=0;i<8;i++){char p[80];snprintf(p,sizeof(p),"rom:/ui/boss%02d.sprite",i);boss_icons[i]=sprite_load(p);assert(boss_icons[i]);}
    background[0]=surface_alloc(FMT_CI8,320,240);background[1]=surface_alloc(FMT_CI8,320,240);
    banks[0]=fopen("rom:/background/game.ci8","rb");banks[1]=fopen("rom:/background/menu.ci8","rb");
    assert(banks[0]&&banks[1]);
    FILE *p=fopen("rom:/background/menu.pal","rb");assert(p);assert(fread(menu_palette,1,512,p)==512);fclose(p);
    data_cache_hit_writeback(menu_palette,512);
    debugf("Art and fonts loaded; RAM: %lu bytes\n",(unsigned long)get_memory_size());
}

static void game_palette(int boss){
    float normal[3]={80.f/255,132.f/255,110.f/255};
    float c1[3],c2[3],c3[3];float contrast=boss>=0?2.f:1.f;
    for(int j=0;j<3;j++){
        if(boss>=0){static const uint32_t colors[]={0x575757,0x8a59a5,0xc6e0eb,0x5c6e31,0xefc03c,0x4b71e4,0xae718e,0x8a71e1};float v=((colors[boss]>>(16-8*j))&255)/255.f;
            float dark=(j==0?55.f:j==1?66.f:68.f)/255;
            float newcol=(v*.3f+dark*.7f)*.9f+.1f;
            c1[j]=v;c2[j]=newcol*1.3f;c3[j]=newcol*.4f;
        }else{c1[j]=normal[j]*.9f;c2[j]=normal[j]*1.3f;c3[j]=normal[j]*.7f;}
    }
    float mod=.25f*contrast+1.2f;
    for(int i=0;i<256;i++){
        float paint=fminf(2.f,(2.f*i/255)*mod);
        float a=fmaxf(0,1-mod*fabsf(1-paint)),b=fmaxf(0,1-mod*fabsf(paint));
        float c=1-fminf(1,a+b);int rgb[3];
        for(int j=0;j<3;j++){
            float v=.3f/contrast*c1[j]+(1-.3f/contrast)*(c1[j]*a+c2[j]*b+c3[j]*c);
            rgb[j]=(int)(fminf(1.f,fmaxf(0,v))*31+.5f);
        }
        palette[i]=(rgb[0]<<11)|(rgb[1]<<6)|(rgb[2]<<1)|1;
    }
    data_cache_hit_writeback(palette,sizeof(palette));
}
void background_draw(float elapsed,bool menu,int boss){
    drained=false;int scene=menu?1:0,frame=(int)(elapsed*20)%160;
    if(frame!=last_frame||scene!=last_scene){
        rdpq_sync_full(NULL,NULL);rspq_wait();
        drained=true;last_sync=tick;current_buffer^=1;
        assert(fseek(banks[scene],frame*320*240,SEEK_SET)==0);
        assert(fread(background[current_buffer].buffer,1,320*240,banks[scene])==320*240);
        /* surface_alloc returns uncached memory; no cache writeback is needed. */
        last_frame=frame;last_scene=scene;
    }
    if(last_boss!=(int)boss){game_palette(boss);last_boss=boss;}
    rdpq_set_mode_standard();rdpq_mode_filter(FILTER_POINT);rdpq_mode_tlut(TLUT_RGBA16);
    rdpq_tex_upload_tlut(menu?menu_palette:palette,0,256);
    rdpq_tex_blit(&background[current_buffer],0,0,&(rdpq_blitparms_t){.scale_x=ui_scale,.scale_y=ui_scale});
}

void sound_init(void){
    audio_init(32000,8);mixer_init(24);
    for(int i=0;i<5;i++){
        char p[80];snprintf(p,sizeof(p),"rom:/audio/music%d.wav64",i+1);
        wav64_open(&music[i],p);wav64_set_loop(&music[i],true);wav64_play(&music[i],i*2);
        mixer_ch_set_freq(i*2,music[i].wave.frequency*.7f);mixer_ch_set_vol(i*2,levels[i],levels[i]);
    }
}
void sound_effect(const char *name,float pitch,float volume){
    if(muted)return;
    for(unsigned i=0;i<sizeof(effect_names)/sizeof(*effect_names);i++)if(!strcmp(name,effect_names[i])){
        int voice=effect_channel++%10,ch=10+voice;
        /* Each voice owns its file cursor. Sharing a streaming decoder between
         * overlapping cues makes the cursors interfere. Clear the mixer cache
         * before reusing this voice object for a different source file. */
        if(effect_open[voice])wav64_close(&effects[voice]);
        mixer_ch_set_limits(ch,16,32000,0);
        char path[80];snprintf(path,sizeof(path),"rom:/audio/%s.wav64",name);
        wav64_open(&effects[voice],path);effect_open[voice]=true;
        wav64_play(&effects[voice],ch);
        mixer_ch_set_freq(ch,fminf(32000,effects[voice].wave.frequency*pitch));mixer_ch_set_vol(ch,volume,volume);return;
    }
}
void sound_pump(void){
    while(audio_can_write()){
        short *b=audio_write_begin();mixer_poll(b,audio_get_buffer_length());audio_write_end();
    }
}
void sound_update(float dt,int track,bool lost){
    float k=fminf(1,dt*3),target_pitch=lost?.5f:1.f;pitch_mod+=(target_pitch-pitch_mod)*fminf(1,dt);
    for(int i=0;i<5;i++){
        float target=i==track&&!muted?.35f:0;
        levels[i]+=(target-levels[i])*k;
        mixer_ch_set_vol(i*2,levels[i],levels[i]);mixer_ch_set_freq(i*2,music[i].wave.frequency*.7f*pitch_mod);
    }
}
void sound_toggle(void){muted=!muted;}
bool sound_is_muted(void){return muted;}

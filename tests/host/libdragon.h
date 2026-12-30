/* Local smoke test facade for the game's actual screen and controller code.
 * This is not a hardware emulator. The drawing subset is deliberately small. */
#ifndef HOST_SIM_DRAGON
#define HOST_SIM_DRAGON
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <assert.h>
#include <string.h>
typedef uint32_t color_t;
#define RGBA32(r,g,b,a) ((color_t)(r)<<16|(color_t)(g)<<8|(b))
typedef struct {uint16_t width,height;uint8_t misc[4];uint16_t data[];} sprite_t;
typedef struct {uint8_t *buffer;} surface_t;
typedef struct {float scale_x,scale_y,cx,cy,theta;int s0,t0,width,height;} rdpq_blitparms_t;
typedef struct {int disable_aa_fix,style_id,width,wrap,align;} rdpq_textparms_t;
typedef struct {int advance_x;int font;rdpq_textparms_t opt;char text[2048];} rdpq_paragraph_t;
typedef struct {color_t color;} rdpq_fontstyle_t;
typedef struct {unsigned char *bytes; color_t style[8];} rdpq_font_t;
typedef struct {struct {int frequency;} wave;} wav64_t;
typedef struct {int a,b,l,r,z,start,c_up,c_down,c_left,c_right,d_up,d_down,d_left,d_right;} joypad_buttons_t;
typedef struct {int stick_x,stick_y;} joypad_inputs_t;
static joypad_buttons_t buttons;
#define get_ticks() (1234567ull)
#define TICKS_PER_SECOND 1000000
#define debugf(...) do{if(0)printf(__VA_ARGS__);}while(0)
#define WRAP_WORD 1
#define WRAP_CHAR 2
#define ALIGN_CENTER 1
#define ALIGN_LEFT 0
#define display_close()
#define display_init(...)
#define display_get() ((surface_t*)0)
#define debug_init_emulog()
#define debug_init_usblog()
#define joypad_init()
#define joypad_poll()
#define joypad_get_buttons_pressed(p) buttons
#define joypad_get_buttons(p) buttons
#define joypad_get_buttons_released(p) (joypad_buttons_t){0}
#define joypad_get_inputs(p) (joypad_inputs_t){0}
#define rdpq_init()
#define rdpq_attach(fb,...) ((void)(fb))
#define dfs_init(...) 0
#define DFS_ESUCCESS 0
#define rdpq_detach_show()
#define rdpq_set_mode_standard()
#define rdpq_mode_filter(...)
#define rdpq_mode_combiner(...)
#define rdpq_set_prim_color(...)
#define rdpq_triangle(...)
#define rdpq_sync_full(...)
#define rdpq_sync_pipe()
#define rdpq_sync_tile()
#define rdpq_sync_load()
#define rdpq_mode_alphacompare(...)
#define rdpq_mode_tlut(...)
#define data_cache_hit_writeback(...)
#define rspq_wait()
#define surface_alloc(fmt,w,h) ((surface_t){calloc((w)*(h),1)})
#define rdpq_text_unregister_font(...)
#define get_memory_size() 4194304ul
#define audio_init(...)
#define mixer_init(...)
#define wav64_set_loop(...)
#define wav64_play(...)
#define wav64_close(...)
#define mixer_ch_set_freq(...)
#define mixer_ch_set_vol(...)
#define mixer_ch_set_limits(...)
#define audio_can_write() 0
#define audio_write_begin() NULL
#define mixer_poll(...)
#define audio_write_end()
static FILE *open_asset(const char *path,const char *mode){
    char local[256];if(strncmp(path,"rom:/",5))return fopen(path,mode);
    snprintf(local,sizeof(local),"filesystem/%s",path+5);FILE *fp=fopen(local,mode);
    if(!fp)fprintf(stderr,"Missing %s\n",local);
    assert(fp);return fp;
}
static void wav64_open(wav64_t *w,const char *fn){FILE *f=open_asset(fn,"rb");fclose(f);w->wave.frequency=32000;}
#define fopen open_asset
extern int LZ4_decompress_safe(const void *,void *,int,int);
typedef unsigned char U;
static unsigned be32(const U *p){return (unsigned)p[0]<<24|p[1]<<16|p[2]<<8|p[3];}
static unsigned be16(const U *p){return p[0]<<8|p[1];}
static U *load_dca(const char *path){
    FILE *f=fopen(path,"rb");U h[20];assert(fread(h,1,20,f)==20&&!memcmp(h,"DCA3",4));
    size_t a=be32(h+8),b=be32(h+12);U *data=malloc(b),*raw=malloc(a);
    assert(fread(raw,1,a,f)==a);fclose(f);
    assert(LZ4_decompress_safe(raw,data,a,b)==(int)b);
    free(raw);return data;
}
static sprite_t *sprite_load(const char *path){
    U *raw=load_dca(path);sprite_t *s=(void*)raw;
    s->width=be16(raw);s->height=be16(raw+2);
    for(int i=0;i<s->width*s->height;i++)s->data[i]=be16(raw+8+2*i);
    return s;
}
#define sprite_free free
static rdpq_font_t *registered[6];
#define rdpq_text_register_font(i,font) (registered[i]=(font))
#define rdpq_font_style(f,i,s) ((f)->style[i]=(s)->color)
static rdpq_font_t *rdpq_font_load(const char *path){
    rdpq_font_t *f=calloc(1,sizeof(*f));f->bytes=load_dca(path);return f;
}
static void rdpq_font_free(rdpq_font_t *f){free(f->bytes);free(f);}
static int frame_scale=2,render_frame;
static U frame_rgb[480*640*3];
static color_t fill;
static const uint16_t *tlut;
static void plot(int x,int y,color_t rgb){
    if(x<0||y<0||x>=320*frame_scale||y>=240*frame_scale)return;
    U *p=frame_rgb+3*(y*320*frame_scale+x);
    p[0]=rgb>>16;p[1]=rgb>>8;p[2]=rgb;
}
static color_t pixel(unsigned c){return ((c>>11)<<19)|((c>>6&31)<<11)|((c>>1&31)<<3);}
#define rdpq_set_mode_fill(c) (fill=(c))
static void rdpq_fill_rectangle(int x,int y,int r,int b){
    if(render_frame)for(int py=y;py<b;py++)for(int px=x;px<r;px++)plot(px,py,fill);
}
#define rdpq_tex_upload_tlut(colors,...) (tlut=(colors))
#define rdpq_tex_blit(s,...) bgblit(s)
static void bgblit(surface_t *s){
    if(render_frame)for(int y=0;y<240*frame_scale;y++)for(int x=0;x<320*frame_scale;x++)
        plot(x,y,pixel(tlut[s->buffer[y/frame_scale*320+x/frame_scale]]));
}
static void rdpq_sprite_blit(sprite_t *s,float x,float y,rdpq_blitparms_t *p){
    if(!render_frame)return;
    int w=p->width?p->width:s->width,h=p->height?p->height:s->height;
    int a=(int)(x-p->cx*p->scale_x),b=(int)(y-p->cy*p->scale_y);
    for(int j=0;j<h*p->scale_y;j++)for(int i=0;i<w*p->scale_x;i++){
        int sx=p->s0+(int)(i/p->scale_x),sy=p->t0+(int)(j/p->scale_y);
        if(sx>=s->width||sy>=s->height)continue;
        unsigned c=s->data[sy*s->width+sx];if(c&1)plot(a+i,b+j,pixel(c));
    }
}
static uint32_t mix(uint32_t x){
    x=(x^(x>>16))*0x85ebca6b;x=(x^(x>>13))*0xc2b2ae35;return x^(x>>16);
}
static uint32_t step_hash(uint32_t k,uint32_t v){
    k*=0xcc9e2d51;k=(k<<15|k>>17)*0x1b873593;v^=k;return (v<<13|v>>19)*5+0xe6546b64;
}
static U *glyph(U *font,unsigned c){
    U *r=font+be32(font+72);
    for(unsigned i=0;i<be32(font+36);i++,r+=12){
        if(c-be32(r)>=be32(r+4))continue;
        int g=be32(r+8);
        if(g<0){
            U *t=font+be32(font+76);uint32_t seed=be32(t);
            unsigned pos=(uint64_t)mix(step_hash(c,seed))*be32(t+4)>>32;
            unsigned d=be16(font+be32(t+12)+2*pos);
            unsigned idx=(uint64_t)mix(step_hash(c,step_hash(d,seed)))*be32(t+8)>>32;
            g=be16(font+be32(t+16)+2*idx);
        }else g+=c-be32(r);
        if((unsigned)g<be32(font+40))return font+be32(font+80)+g*8;
    }
    return NULL;
}
static int width_line(int f,const char *str,int left,int y,int style,int paint){
    U *font=registered[f]->bytes;const U *p=(const U*)str;
    int dx=0;
    while(*p){
        unsigned c=*p++;
        if(c=='$'&&*p=='$')p++;
        if(c>=192){
            int k=c<224?1:c<240?2:3;c&=(1u<<(6-k))-1;
            while(k--&&*p)c=(c<<6)|(*p++&63);
        }
        U *g=glyph(font,c);if(!g)continue;
        if(paint&&render_frame&&c!=32){
            int8_t *off=(int8_t*)g;
            U *t=font+be32(font+88)+12*(g[7]>>2),*a=font+be32(t);
            int width=be16(a),layer=g[7]&3;
            for(int j=0;j<off[4]-off[2];j++)for(int i=0;i<off[3]-off[1];i++){
                int bit=(g[6]+j)*width+g[5]+i;
                if(bit<width*(int)be16(a+2)&&(a[8+bit/2]&(1u<<(7-4*(bit&1)-layer))))
                    plot(left+dx+off[1]+i,y+off[2]+j,registered[f]->style[style]);
            }
        }
        dx+=*g;
    }
    return dx;
}
static rdpq_paragraph_t *rdpq_paragraph_build(rdpq_textparms_t *p,int f,const char *str,int *bytes){
    assert(f>0&&f<=5&&registered[f]);rdpq_paragraph_t *t=calloc(1,sizeof(*t));t->font=f;t->opt=*p;
    assert(*bytes<2048);memcpy(t->text,str,*bytes);t->advance_x=width_line(f,str,0,0,0,0);return t;
}
static void rdpq_paragraph_render(rdpq_paragraph_t *t,int x,int y){
    if(!render_frame)return;
    char *q=t->text;int w=t->opt.width,f=t->font;
    while(*q){
        int n=strlen(q);
        if(w&&width_line(f,q,0,0,0,0)>w){
            for(char *s=q+1;*s;s++)if(*s==' '||(t->opt.wrap==WRAP_CHAR&&(*s&0xc0)!=0x80)){
                char a=*s;*s=0;int dx=width_line(f,q,0,0,0,0);*s=a;
                if(dx>w)break;
                n=s-q;
            }
        }
        char a=q[n];q[n]=0;int dx=width_line(f,q,0,0,0,0);
        width_line(f,q,x+(t->opt.align?(w-dx)/2:0),y,t->opt.style_id,1);
        if(!a)break;
        q[n]=a;q+=n+(a==' ');y+=be32(registered[f]->bytes+8);
    }
}
#define rdpq_paragraph_free free
static void rdpq_text_print(rdpq_textparms_t *opt,int f,int x,int y,const char *str){
    int len=strlen(str);rdpq_paragraph_t *p=rdpq_paragraph_build(opt,f,str,&len);rdpq_paragraph_render(p,x,y);free(p);
}
#endif

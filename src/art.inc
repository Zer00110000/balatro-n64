/* At most 28 full card-sized sprites (~372 KiB) can be resident. One
 * entry is a final RGBA16 image including all layers. The bridge never
 * swaps or frees data the RDP may still be reading. */
enum { ART_CARD=1,ART_JOKER,ART_ITEM,ART_VOUCHER,ART_PACK,ART_CACHE=28 };
typedef struct {uint32_t key,stamp; sprite_t *spr;} ArtEntry;
static ArtEntry cache[ART_CACHE];
static uint32_t tick;
static bool drained;
static uint32_t last_sync;
static void reset_art(void){
    for(int i=0;i<ART_CACHE;i++)if(cache[i].spr){
        sprite_free(cache[i].spr);cache[i]=(ArtEntry){0};
    }
}
static sprite_t *read_layer(const char *folder,const char *name,int n,bool scaled){
    char path[96];snprintf(path,sizeof(path),"rom:/%s%s/%s%02d.sprite",folder,scaled&&ui_scale==1?"_small":"",name,n);
    sprite_t *s=sprite_load(path);assert(s);return s;
}
static void overlay(sprite_t *to,sprite_t *from){
    assert(to->width==from->width&&to->height==from->height);
    uint16_t *dst=(uint16_t *)to->data,*src=(uint16_t *)from->data;
    for(int i=0;i<to->width*to->height;i++)if(src[i]&1)dst[i]=src[i];
    sprite_free(from);
}
static unsigned mix5(unsigned a,unsigned b,int k){return (a*(8-k)+b*k)>>3;}
static void finish(sprite_t *s,int ed){
    static const uint8_t spectrum[8][3]={{31,7,8},{31,18,3},{31,30,5},{8,30,16},{3,28,30},{5,16,31},{19,8,31},{31,8,22}};
    uint16_t *pixels=(uint16_t *)s->data;
    for(int y=0;y<s->height;y++)for(int x=0;x<s->width;x++){
        int i=y*s->width+x;uint16_t v=pixels[i];if(!(v&1))continue;
        unsigned r=v>>11,g=v>>6&31,b=v>>1&31;
        if(ed==NEGATIVE){r=31-r;g=31-g;b=31-b;}
        else{
            int stripe=(x+2*y)*72/s->width,hue=(stripe/15)&7;
            int edge=x<2||x>=s->width-2||y<2||y>=s->height-2;
            unsigned red=9,green=23,blue=31;
            if(ed==POLY){red=spectrum[hue][0];green=spectrum[hue][1];blue=spectrum[hue][2];}
            else if(ed==HOLO){red=hue<4?30:10;green=hue<4?14:28;}
            else if(stripe%39<6)red=green=31;
            int k=edge?7:(r+g+b<32?1:stripe%39<6?5:ed==POLY?4:3);
            r=mix5(r,red,k);g=mix5(g,green,k);b=mix5(b,blue,k);
        }
        pixels[i]=(r<<11)|(g<<6)|(b<<1)|1;
    }
}
static sprite_t *art(int kind,int id,int enh,int seal,int ed){
    uint32_t key=(kind<<24)|(id<<16)|(enh<<12)|(seal<<8)|ed;
    int slot=0;
    for(int i=0;i<ART_CACHE;i++){
        if(cache[i].key==key){cache[i].stamp=++tick;return cache[i].spr;}
        if(cache[i].stamp<cache[slot].stamp)slot=i;
    }
    if(cache[slot].spr){
        if(!drained||cache[slot].stamp>last_sync){rdpq_sync_full(NULL,NULL);rspq_wait();drained=true;last_sync=tick;}
        sprite_free(cache[slot].spr);
    }
    sprite_t *s=NULL;
    switch(kind){
        case ART_CARD:
            if(!enh)s=read_layer("cards","card",id,true);
            else{
                s=read_layer("layers","layer",enh,true);
                if(enh!=STONE)overlay(s,read_layer("faces","face",id,true));
            }
            break;
        case ART_JOKER:s=read_layer("jokers","joker",id,true);break;
        case ART_ITEM:
            s=id>=PLANET&&id<FAMILIAR?read_layer("planets","planet",id-PLANET,false):read_layer("items","item",id,false);
            break;
        case ART_VOUCHER:s=read_layer("vouchers","v",id,false);break;
        case ART_PACK:s=read_layer("packs","p",id,false);break;
    }
    assert(s);
    if(ed)finish(s,ed);
    if(seal)overlay(s,read_layer("layers","layer",8+seal,true));
    if(enh||ed||seal)data_cache_hit_writeback(s->data,s->width*s->height*2);
    cache[slot]=(ArtEntry){key,++tick,s};return s;
}
static sprite_t *playing_card(Card c){return art(ART_CARD,c.face,c.enh,c.seal,c.edition);}
void playing_draw(Card c,float x,float y,float w){if(c.face<52)sprite_draw(playing_card(c),x,y,w);}
void item_draw(int id,float x,float y,float w){if(id>=0&&id<CONSUMABLE_COUNT)sprite_draw(art(ART_ITEM,id,0,0,0),x,y,w);}
void voucher_draw(int id,float x,float y,float w){if(id>=0&&id<VOUCHER_COUNT)sprite_draw(art(ART_VOUCHER,id,0,0,0),x,y,w);}
void pack_draw(int id,float x,float y,float w){if(id>0&&id<=15)sprite_draw(art(ART_PACK,id,0,0,0),x,y,w);}
void joker_draw(int id,int ed,float x,float y,float width){if(id>=0&&id<JOKER_COUNT)sprite_draw(art(ART_JOKER,id,0,0,ed),x,y,width);}

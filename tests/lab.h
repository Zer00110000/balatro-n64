/* Optional standalone cartridge for exercising rare effects on real hardware.
 * No hooks into the release build. The lab build has no EEPROM driver. */
#ifndef BALATRO_LAB_H
#define BALATRO_LAB_H
#ifndef HOST_UI
/* Direct CPU framebuffer. No DFS, audio, RDP or graphics microcode here. */
static void lab_banner(void){
    surface_t *fb=display_get();
    uint32_t bg=graphics_make_color(29,46,53,255),fg=graphics_make_color(253,252,245,255);
    graphics_fill_screen(fb,bg);
    graphics_set_color(graphics_make_color(244,185,78,255),bg);
    graphics_draw_text(fb,228,215,"BALATRO N64   LAB " BALATRO_VERSION);
    graphics_set_color(fg,bg);
    graphics_draw_text(fb,232,240,"CPU / VIDEO          OK");
    graphics_draw_text(fb,232,255,"PROXIMO   RDP E AUDIO");
    display_show(fb);wait_ms(1600);
}
#endif
static void lab_setup(Game *g){
    g->money=50;
    g->joker_n=2;g->jokers[0]=JK_SCHOLAR;g->jokers[1]=JK_FIBONACCI;
    g->cards[51]=(Card){51,GLASS,RED_SEAL,0};
    g->cards[12]=(Card){12,BONUS,GOLD_SEAL,BASE};
    g->cards[25]=(Card){25,MULT,0,FOIL};
    g->cards[38]=(Card){38,LUCKY,0,POLY};
    g->cards[50]=(Card){50,GOLD_CARD,BLUE_SEAL,HOLO};
    g->cards[11]=(Card){11,STEEL,NO_SEAL,0};
    g->cards[24]=(Card){24,WILD,PURPLE_SEAL,0};
    g->cards[37]=(Card){37,STONE,0,0};
    store_item(g,DEATH);
}
static void lab_round(Game *g){
    if(g->rounds_won)return;
    const uint8_t cards[]={51,12,25,38,50,11,24,37};
    bool used[52]={0};int n=0;
    for(int i=0;i<8;i++){g->hand[i]=g->deck[n++]=cards[i];used[cards[i]]=true;}
    for(int i=0;i<52;i++)if(!used[i])g->deck[n++]=i;
    game_sort(g,false);
}
static void lab_shop(Game *g){
    if(g->rounds_won!=1)return;
    g->shop.packs[0]=10+ARCANA;g->shop.packs[1]=10+SPECTRAL;
    g->shop.voucher=CRYSTAL;
}
static void lab_pack(Game *g){
    if(g->rounds_won!=1)return;
    const uint8_t arcana[]={SOUL,JUSTICE,CHARIOT,DEVIL,HANGED};
    const uint8_t spectral[]={TRANCE,DEJA_VU,MEDIUM,CRYPTID};
    int k=g->shop.pack;
    if(k!=10+ARCANA&&k!=10+SPECTRAL)return;
    for(int i=0;i<g->shop.n;i++)g->shop.choices[i]=(Offer){.kind=USE_ITEM,.id=k==10+ARCANA?arcana[i]:spectral[i]};
}
#endif

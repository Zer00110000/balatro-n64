/* Deterministic, isolated emulator fixture. NOT enabled in release builds.
 * Four aces exercise per-card Scholar/Fibonacci, followed by independent
 * Joker +4, The Duo X2, Banner +120 and the high-score flame threshold. */
#ifndef BALATRO_NATIVE_QA_H
#define BALATRO_NATIVE_QA_H
static void native_qa_round(Game *g){
    const uint8_t fixture[]={51,12,25,38,50,11,24,37};
    bool used[52]={0};int k=0;
    for(int i=0;i<8;i++){g->hand[i]=fixture[i];g->deck[k++]=fixture[i];used[fixture[i]]=true;}
    for(int i=0;i<52;i++)if(!used[i])g->deck[k++]=i;
    g->drawn=g->hand_n=8;game_sort(g,false);
    const int jokers[]={JK_SCHOLAR,JK_JOKER,JK_DUO,JK_FIBONACCI,JK_BANNER};
    for(int i=0;i<5;i++)g->jokers[i]=jokers[i];
    g->joker_n=5;
}
#endif

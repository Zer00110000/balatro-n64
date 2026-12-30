#ifndef BALATRO_CORE_H
#define BALATRO_CORE_H
#include <stdbool.h>
#include <stdint.h>

/* Hand and draw pile entries are physical IDs. Two identical faces can have
 * different seals, editions, motion and lifetimes. Empty IDs are reused. */
enum { HAND_CAPACITY=16, JOKER_CAPACITY=10, DECK_SIZE=52, CARD_CAP=160,
       JOKER_COUNT=69, EMPTY_FACE=255, INV_MAX=32, ITEM_MAX=5 };
typedef uint16_t Mask;
typedef enum { HIGH_CARD, PAIR, TWO_PAIR, THREE_KIND, STRAIGHT, FLUSH,
               FULL_HOUSE, FOUR_KIND, STRAIGHT_FLUSH, FIVE_KIND, FLUSH_HOUSE, FLUSH_FIVE, HAND_TYPES } HandType;
typedef enum {BOSS_MANACLE,BOSS_WALL,BOSS_WATER,BOSS_NEEDLE,BOSS_PSYCHIC,BOSS_EYE,BOSS_MOUTH,BOSS_VESSEL,BOSS_TYPES} BossType;
typedef enum {
    JK_JOKER, JK_GREEDY, JK_LUSTY, JK_WRATHFUL, JK_GLUTTONOUS,
    JK_JOLLY, JK_ZANY, JK_MAD, JK_CRAZY, JK_DROLL,
    JK_SLY, JK_WILY, JK_CLEVER, JK_DEVIOUS, JK_CRAFTY,
    JK_HALF, JK_BANNER, JK_ABSTRACT, JK_SCARY, JK_FIBONACCI,
    JK_SCHOLAR, JK_EVEN, JK_ODD, JK_SMILEY, JK_BLUE,
    JK_DUO, JK_TRIO, JK_FAMILY, JK_ORDER, JK_TRIBE, JK_BLACKBOARD, JK_ACROBAT,
    JK_STENCIL, JK_MIME, JK_SUMMIT, JK_EIGHT, JK_DUSK, JK_FIST, JK_CHAOS, JK_STEEL,
    JK_DELAYED, JK_HACK, JK_BUSINESS, JK_SUPERNOVA, JK_SPLASH, JK_FACELESS, JK_SHARP,
    JK_BARON, JK_CLOUD, JK_PHOTO, JK_EROSION, JK_PARKING, JK_MOON, JK_FORTUNE,
    JK_JUGGLER, JK_DRUNKARD, JK_STONE, JK_GOLDEN, JK_BULL, JK_TRADING, JK_WALKIE,
    JK_PAREIDOLIA, JK_BLUEPRINT, JK_CHAD, JK_CANIO, JK_TRIBOULET, JK_YORICK, JK_CHICOT, JK_PERKEO
} JokerId;
enum { NORMAL, BONUS, MULT, WILD, GLASS, STEEL, STONE, GOLD_CARD, LUCKY };
enum { NO_SEAL, GOLD_SEAL, RED_SEAL, BLUE_SEAL, PURPLE_SEAL };
enum { BASE, FOIL, HOLO, POLY, NEGATIVE };
typedef struct { uint8_t face,enh,seal,edition; } Card;
enum { FOOL, MAGICIAN, PRIESTESS, EMPRESS, EMPEROR, HIEROPHANT, LOVERS, CHARIOT,
       JUSTICE, HERMIT, WHEEL, STRENGTH, HANGED, DEATH, TEMPERANCE, DEVIL, TOWER,
       STAR, MOON, SUN, JUDGEMENT, WORLD, TAROT_COUNT, PLANET=TAROT_COUNT,
       FAMILIAR=PLANET+HAND_TYPES, GRIM, INCANTATION, TALISMAN, AURA, WRAITH,
       SIGIL, OUIJA, ECTOPLASM, IMMOLATE, ANKH, DEJA_VU, HEX, TRANCE, MEDIUM,
       CRYPTID, BLACK_HOLE, SOUL, CONSUMABLE_COUNT, NO_ITEM=255 };
enum { OVERSTOCK, SALE, HONE, SURPLUS, CRYSTAL, TELESCOPE, GRABBER, WASTEFUL,
       TAROT_MERCHANT, PLANET_MERCHANT, SEED_MONEY, BLANK, MAGIC_TRICK, HIEROGLYPH,
       DIRECTOR, BRUSH, OVERSTOCK_PLUS, LIQUIDATION, GLOW, GLUT, OMEN, OBSERVATORY,
       NACHO, RECYCLOMANCY, TAROT_TYCOON, PLANET_TYCOON, TREE, ANTIMATTER,
       ILLUSION, PETROGLYPH, RETCON, PALETTE, VOUCHER_COUNT };
enum { NO_PACK, ARCANA, CELESTIAL, STANDARD, SPECTRAL, BUFFOON };
enum { SOLD, JOKER_ITEM, USE_ITEM, PLAYING_ITEM };
typedef struct { uint8_t kind,id; Card card; } Offer;
typedef struct {
    Offer items[4],choices[ITEM_MAX];
    uint8_t packs[2],voucher,pack,n,picks;
    int reroll;
    bool free_roll,boss_rolled;
} Market;
typedef struct {
    HandType type;
    uint16_t contains;
    uint8_t scoring;
    uint32_t chips, mult;
} PokerHand;
typedef struct {
    uint32_t rng;
    uint8_t deck[CARD_CAP], hand[HAND_CAPACITY];
    Card cards[CARD_CAP];
    int deck_n,drawn,hand_n;
    int jokers[JOKER_CAPACITY],joker_n;
    uint8_t joker_ed[JOKER_CAPACITY];
    int ante,blind,money,hands,discards,rounds_won;
    uint64_t score,target,best_hand;
    int reward_blind,reward_hands,reward_interest,reward_cards,reward_jokers;
    bool sort_by_suit;
    uint16_t played_types, levels[HAND_TYPES],round_played_types,played[HAND_TYPES];
    int boss,first_round_type;
    uint8_t bosses_seen,last_type,reward_planets;
    uint8_t inv[INV_MAX],inv_n,last_used,hand_penalty,ecto,discarded;
    uint16_t tarot_used,canio,yorick;
    uint32_t negative_inv;
    uint32_t vouchers;
    Market shop;
} Game;
typedef struct {
    PokerHand poker;
    uint64_t chips,total;
    double mult;
    uint8_t cards[5],broken;
    int count;
} Score;
typedef enum { SCORE_BASE, SCORE_CARD, SCORE_ADD_CHIPS, SCORE_ADD_MULT,
               SCORE_X_MULT, SCORE_TOTAL, SCORE_CASH, SCORE_BREAK, SCORE_TAROT, SCORE_AGAIN } ScoreEventKind;
enum { SCORE_EVENTS_MAX=512 };
typedef struct {
    ScoreEventKind kind;
    int card,joker_slot;
    double amount;
    uint64_t chips;
    double mult;
} ScoreEvent;
typedef struct { Score result; int count; ScoreEvent events[SCORE_EVENTS_MAX]; } ScoreTrace;
enum { SPENT,REROLLS,ARCANA_OPENED,CELESTIAL_OPENED,PLAYED,DISCARDED,TAROTS_BOUGHT,
       PLANETS_BOUGHT,INTEREST_STREAK,BLANKS,CARDS_BOUGHT,STAT_COUNT };
typedef struct {
    uint32_t unlocked,hands_played; bool blueprint_unlocked,chad;
    uint16_t upgrades;
    uint8_t legendary;
    uint32_t stats[STAT_COUNT];
} Progress;
static inline bool voucher(const Game *g,int v){ return (g->vouchers & (1u<<v))!=0; }
static inline bool planet_visible(const Game *g,int i){return i<FIVE_KIND||((g->played_types>>i)&1);}
static inline int inventory_limit(const Game *g){
    int n=2+voucher(g,CRYSTAL);
    for(uint32_t mask=g->negative_inv;mask;mask&=mask-1)n++;
    return n<INV_MAX?n:INV_MAX;
}
static inline int shop_slots(const Game *g){return 2+voucher(g,OVERSTOCK)+voucher(g,OVERSTOCK_PLUS);}
static inline int hard_limit(int n,int maximum){return n<maximum?n:maximum;}
uint32_t hand_base_chips(const Game *,int);
uint32_t hand_base_mult(const Game *,int);
int hand_level_chips(int);
int hand_level_mult(int);
bool game_level_up(Game *,int);
uint64_t blind_target(const Game *,int);
int game_play_error(const Game *,Mask);
PokerHand poker_evaluate(const uint8_t *cards,int count);
Score game_score(const Game *,Mask,bool);
void game_score_trace(const Game *,Mask,bool,ScoreTrace *);
void progress_new(Progress *);
bool progress_unlocked(const Progress *,int joker);
uint32_t progress_check(Progress *,const Game *,bool won_run);
bool title_can_replace(bool blueprint_unlocked,int locked_jokers_and_vouchers);
void game_new(Game *,uint32_t seed);
void game_begin_round(Game *);
bool game_play(Game *,Mask,Score *);
bool game_discard(Game *,Mask);
void game_sort(Game *,bool by_suit);
void game_reward(Game *);
bool game_next_blind(Game *);
bool game_buy(Game *,int joker,int price);
bool game_sell(Game *,int slot,int price);
uint32_t game_random(Game *);
int card_value(uint8_t card);
int mask_count(Mask);
int joker_limit(const Game *);
int hand_limit(const Game *);
int joker_count(const Game *,int);
int effective_joker(const Game *,int);
int enhancement_count(const Game *,int);
int add_card(Game *,Card,bool);
void destroy_card(Game *,int);
void refill(Game *);
void shuffle_deck(Game *);
bool reroll_boss(Game *);
bool store_item(Game *,int);
int random_tarot(Game *,int);
int sale_value(const Game *,int);
void new_market(Game *,Progress *);
bool market_reroll(Game *,Progress *);
int offer_price(const Game *,Offer);
int pack_price(const Game *,int);
bool buy_offer(Game *,Progress *,int);
bool redeem(Game *,Progress *);
bool open_pack(Game *,Progress *,int);
bool take_pack(Game *,Progress *,int,Mask);
void leave_pack(Game *);
int target_count(int);
bool use_item(Game *,Progress *,int,Mask);
bool sell_item(Game *,int);
int joker_dynamic(const Game *,int);
void update_unlocks(Progress *,const Game *);
void count_round_stats(Progress *,const Game *);
#endif

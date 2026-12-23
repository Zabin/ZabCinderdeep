// Cinderdeep shared definitions.
#ifndef COMMON_H
#define COMMON_H
#include "gba.h"
#include "art.h"

#define MAP_W 64
#define MAP_H 64
#define TOWN_W 30
#define TOWN_H 22
#define MAX_MON 32
#define MAX_PROJ 24
#define MAX_GROUND 24
#define BAG_SIZE 16
#define FX_SHIFT 8
#define TO_FX(p) ((s32)(p) << FX_SHIFT)
#define FX_PX(f) ((f) >> FX_SHIFT)

enum { MODE_TITLE, MODE_CLASS, MODE_TOWN, MODE_DUNGEON, MODE_DEAD, MODE_VICTORY };
enum { MENU_NONE, MENU_BAG, MENU_HERO, MENU_SKILLS, MENU_SHOP, MENU_HEALER, MENU_WAYSTONE, MENU_MAP, MENU_STASH };
enum { DIR_DOWN, DIR_UP, DIR_LEFT, DIR_RIGHT };
enum { CLS_VANGUARD, CLS_ASHCALLER, CLS_STALKER, CLS_COUNT };
#define NSKILL 12
#define NDIFF 3
enum { MON_RAT, MON_MINER, MON_IMP, MON_CRAWLER, MON_WARDEN, MON_BAT, MON_SHAMAN, MON_BRUTE, MON_LURKER, MON_SPITTER, MON_TYPES };
enum { RAR_COMMON, RAR_MAGIC, RAR_RARE, RAR_RELIC };
enum { SLOT_WEAPON, SLOT_HELM, SLOT_BODY, SLOT_GLOVES, SLOT_BOOTS, SLOT_RING, SLOT_AMULET, SLOT_COUNT };
enum { G_ITEM, G_GOLD, G_LIFEPOT, G_MANAPOT, G_SHARD, G_CHEST, G_PORTAL, G_EXIT };  // G_EXIT: the way out after the boss
enum { MF_ALIVE = 1, MF_CHAMP = 2, MF_ELITE = 4, MF_BOSS = 8, MF_AWAKE = 16, MF_MINION = 32, MF_HIDDEN = 64 };
enum { TRAIT_NONE, TRAIT_SWIFT, TRAIT_BURNING, TRAIT_HARDENED, TRAIT_THORNED, TRAIT_VAMPIRIC, TRAIT_BLINKING, TRAIT_VOLATILE, TRAIT_COUNT };
enum { DIFF_NORMAL, DIFF_VETERAN, DIFF_INFERNO };

typedef struct {   // 12 bytes
    u8 base, rarity, ilvl, naff;
    u8 aff[4];
    u8 val[4];
} Item;

typedef struct {
    s32 x, y;          // fixed 24.8, feet position
    s16 hp, hpmax;
    s16 dlo, dhi;
    u8 type, flags, state, dir;
    u8 trait, anim, hitflash, pack;
    s16 timer, cd;
    s16 stun, xp;
    s32 vx, vy;
    u8 dot_t, sunder; s16 dot_dmg;   // poison ticks left, damage-taken debuff timer
} Monster;

typedef struct {
    s32 x, y, vx, vy;
    s16 dlo, dhi;
    u8 type, owner, life, radius;
    u8 alive, pierce, cd, pad1;
    u32 hitmask;
} Proj;

typedef struct {
    s16 x, y;          // pixels
    u8 kind, alive, anim, pad;
    u16 amount, pad2;
    Item it;
} Ground;

typedef struct {
    s32 x, y;
    s16 hp, hpmax, mp, mpmax;
    u8 dir, cls, level, moving;
    u32 xp, gold;
    u8 might, agi, will, vig;
    u8 skill[NSKILL];
    s8 skillB, skillR;
    u8 skillpts, lifepots, manapots, shards;
    u8 pad_s;
    s16 atk_cd, atk_anim, invuln, ward;
    s16 rally, bulwark, step_cd, regen_acc;
    s16 mregen_acc, hregen_acc, potion_heal, potion_mana;
    // derived
    s16 dlo, dhi, armor, firedmg_lo, firedmg_hi;
    s16 dmg_pct, spell_pct, atkspd, movespd, leech, mending, thorns, focus, warding, fireres, gold_pct, mf_pct;
    s16 dodge, crit, allskills, lifekill, manakill, stunpct, ambush, pad_d;
    Item equip[SLOT_COUNT];
    Item bag[BAG_SIZE];
} Player;

// Test hook block: fixed at 0x02000000 so tests and bots can read game state.
typedef struct {
    u32 magic;            // 0  'CDHK'
    u32 version;          // 4
    u32 frame;            // 8  main loop iterations
    u8 mode, menu, cls, floor;       // 12
    u8 level, deepest, waystones, boss_phase; // 16
    s16 hp, hpmax, mp, mpmax;        // 20
    s32 px, py;                      // 28 pixels
    u32 gold, xp;                    // 36
    u16 kills, deaths;               // 44
    u16 drops[4];                    // 48 by rarity
    u16 potions_used, levelups;      // 56
    u8 skillpts, bag_count, nmon, nproj;  // 60
    u8 nground, cursor, lifepots, manapots; // 64
    u32 seed;                        // 68
    u32 seed_override;               // 72
    u32 map_addr, mon_addr, ground_addr, proj_addr; // 76
    u16 map_w, map_h;                // 92
    s16 stairs_x, stairs_y;          // 96 cells
    s16 entry_x, entry_y;            // 100
    s32 boss_hp;                     // 104
    u32 err_flags;                   // 108
    u32 err_count;                   // 112
    u32 player_addr;                 // 116
    u16 gold_drops, chests_opened;   // 120
    u16 damage_taken_hits, boss_kills; // 124
    u32 rng_draws;                   // 128
    u8 skill[NSKILL];                // 132
    s8 skillB, skillR; u8 difficulty, diff_unlocked; // 144
    u32 dmg_dealt;                   // 148
    u16 shards, act_clears;          // 152
    u16 town_visits, portal_uses;    // 156
    u32 state_hash;                  // 160
    u32 crits;                       // 164
    u16 trap_triggers, lava_hits;    // 168
    u8 skill_casts[NSKILL];          // 172
    u16 kills_type[MON_TYPES];       // 184
    u8 debug_diff, debug_level;      // 204 written by test tools before choosing a class
    u16 heals_cast;                  // 206 shaman heals
    u8 clears[NDIFF], pad_h;         // 208 boss kills per difficulty
    u16 blinks, explosions;          // 212 elite traits fired
} Hooks;                             // 216
extern Hooks hooks;

// globals
extern Player pl;
extern Monster mons[MAX_MON];
extern Proj projs[MAX_PROJ];
extern Ground grounds[MAX_GROUND];
extern u8 dmap[MAP_H * MAP_W];
extern u8 dseen[MAP_H * MAP_W];
extern u8 tmap[TOWN_H * TOWN_W];
extern u8 *cmap; extern int cmap_w, cmap_h;
extern u8 mode, menu, floor_no, deepest, waystones, dungeon_live, act_clear;
extern u8 difficulty, diff_unlocked;
int eff_floor(void);
void set_difficulty(int d);
extern u32 frame;
extern u16 keys_now, keys_hit;
extern s32 cam_x, cam_y;
extern s16 stairs_cx, stairs_cy, entry_cx, entry_cy;
extern s16 portal_x, portal_y; extern u8 portal_floor;

// rng
u32 rnd(void); int rndr(int lo, int hi); void rnd_seed(u32 s);
// world
void world_init_gfx(void);
void gen_floor(int f);
void gen_town(void);
int cell_solid(int cx, int cy);
int box_free(s32 x, s32 y, int hw);
int mt_at(int cx, int cy);
void world_render(void);
void world_flush(void);
void reveal_around(void);
int find_floor_near(int *cx, int *cy);
// actors
void actors_clear(void);
void spawn_monster(int type, int cx, int cy, u8 flags, u8 trait, u8 pack);
void player_update(void);
void monsters_update(void);
void projs_update(void);
void grounds_update(void);
void actors_draw(void);
void drop_loot(s16 x, s16 y, int mlvl, int quality);
void place_ground(int kind, s16 x, s16 y, u16 amount, const Item *it);
int count_alive(void);
void player_reset_at(int cx, int cy);
extern u8 oam_count;
extern u16 oam_shadow[128 * 4];
void oam_clear(void);
// items
void item_roll(Item *it, int ilvl, int rarity);
int item_roll_rarity(int quality, int mf);
void item_name(const Item *it, char *out);
int item_slot(const Item *it);
int item_icon(const Item *it);
int item_value(const Item *it);
void item_desc(const Item *it, int line, char *out);
void player_recalc(void);
int skill_level(int s);
int item_kind(const Item *it);
int skill_is_passive(int s);
int item_valid(const Item *it);
void item_make_base(Item *it, int base);
extern const u8 BASE_COUNT;
// ui
void ui_init(void);
void text(int col, int row, const char *s, int pal);
void text_clear_row(int row);
void ui_clear(void);
void hud_draw(void);
void msg(const char *s, int pal);
void menu_open(int m);
void menu_update(void);
void menu_draw(void);
void title_draw(int sel, int has_save);
void class_draw(int sel);
void dead_draw(void);
void victory_draw(void);
void num_to_str(s32 v, char *out);
extern u8 menu_cursor;
// sound
void sfx(int id);
enum { SFX_HIT, SFX_PICK, SFX_LEVEL, SFX_POTION, SFX_DIE, SFX_CAST, SFX_MENU, SFX_STAIRS };
// game
void enter_town(int via_portal);
void enter_floor(int f, int from_town);
void player_died(void);
void save_game(void);
void give_xp(int x);
#endif

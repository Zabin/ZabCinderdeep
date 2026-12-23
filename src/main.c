// Cinderdeep: main loop, game state, saving and test hooks.
#include "common.h"
#include <string.h>

Hooks hooks __attribute__((section(".hooks")));
#include <stddef.h>
_Static_assert(sizeof(Hooks) == 216 && offsetof(Hooks, debug_diff) == 204 && offsetof(Hooks, skill_casts) == 172, "hook layout must match harness/emu.py");
_Static_assert(sizeof(Monster) == 44, "monster layout must match harness/emu.py");
_Static_assert(offsetof(Player, equip) == 126 && offsetof(Player, bag) == 210, "player layout must match harness/bots.py");
__attribute__((used)) const char save_tag[] = "SRAM_V113";
u8 mode, menu, floor_no, deepest, waystones, dungeon_live, act_clear;
u8 difficulty, diff_unlocked;
static u8 ways_d[NDIFF], deep_d[NDIFF];   // waystones and deepest floor reached on each difficulty
int eff_floor(void) { return floor_no + 5 * difficulty; }  // monster and item level: Veteran floor 1 plays like floor 6
void set_difficulty(int d) {
    if (d < 0 || d > diff_unlocked || d >= NDIFF) return;
    ways_d[difficulty] = waystones; deep_d[difficulty] = deepest;
    difficulty = d; waystones = ways_d[d]; deepest = deep_d[d];
    act_clear = 0; dungeon_live = 0;
    player_recalc();
}
u32 frame;
u16 keys_now, keys_hit;
s32 cam_x, cam_y;
s16 portal_x, portal_y; u8 portal_floor;
extern Item stash[BAG_SIZE];
extern Item shop[6];
void sfx_init(void);
static u32 rng_state = 0x1234567;
static u8 title_sel, has_save;

u32 rnd(void) { u32 x = rng_state; x ^= x << 13; x ^= x >> 17; x ^= x << 5; rng_state = x; hooks.rng_draws++; return x; }
int rndr(int lo, int hi) { if (hi <= lo) return lo; return lo + (int)(rnd() % (u32)(hi - lo + 1)); }
void rnd_seed(u32 s) { rng_state = s ? s : 0x9E3779B9; }

// ---------------- save ----------------
#define SAVE_MAGIC 0x33534443
typedef struct {
    u32 magic; u8 version, cls, level, skillpts;
    u32 xp, gold;
    u8 might, agi, will, vig;
    u8 skill[NSKILL]; s8 skillB, skillR;
    u8 lifepots, manapots, shards, waystones, deepest, act_clear, difficulty, diff_unlocked;
    u8 ways_d[NDIFF], deep_d[NDIFF], pad[2];
    u16 kills, deaths;
    Item equip[SLOT_COUNT], bag[BAG_SIZE], stash[BAG_SIZE];
    u32 sum;
} Save;
static Save sv EWRAM;
static u32 save_sum(const Save *s) { const u8 *p = (const u8 *)s; u32 h = 2166136261u; for (u32 i = 0; i < sizeof(Save) - 4; i++) h = (h ^ p[i]) * 16777619u; return h; }
void save_game(void) {
    memset(&sv, 0, sizeof(sv));
    sv.magic = SAVE_MAGIC; sv.version = 1; sv.cls = pl.cls; sv.level = pl.level; sv.skillpts = pl.skillpts;
    sv.xp = pl.xp; sv.gold = pl.gold; sv.might = pl.might; sv.agi = pl.agi; sv.will = pl.will; sv.vig = pl.vig;
    memcpy(sv.skill, pl.skill, NSKILL); sv.skillB = pl.skillB; sv.skillR = pl.skillR;
    sv.lifepots = pl.lifepots; sv.manapots = pl.manapots; sv.shards = pl.shards; sv.waystones = waystones; sv.deepest = deepest; sv.act_clear = act_clear;
    sv.kills = hooks.kills; sv.deaths = hooks.deaths;
    ways_d[difficulty] = waystones; deep_d[difficulty] = deepest;
    sv.difficulty = difficulty; sv.diff_unlocked = diff_unlocked; memcpy(sv.ways_d, ways_d, NDIFF); memcpy(sv.deep_d, deep_d, NDIFF);
    memcpy(sv.equip, pl.equip, sizeof(sv.equip)); memcpy(sv.bag, pl.bag, sizeof(sv.bag)); memcpy(sv.stash, stash, sizeof(sv.stash));
    sv.sum = save_sum(&sv);
    const u8 *p = (const u8 *)&sv; for (u32 i = 0; i < sizeof(Save); i++) MEM_SRAM[i] = p[i];
}
static int load_save(int apply) {
    u8 *p = (u8 *)&sv; for (u32 i = 0; i < sizeof(Save); i++) p[i] = MEM_SRAM[i];
    if (sv.magic != SAVE_MAGIC || sv.sum != save_sum(&sv)) return 0;
    if (!apply) return 1;
    memset(&pl, 0, sizeof(pl));
    pl.cls = sv.cls; pl.level = sv.level; pl.skillpts = sv.skillpts; pl.xp = sv.xp; pl.gold = sv.gold;
    pl.might = sv.might; pl.agi = sv.agi; pl.will = sv.will; pl.vig = sv.vig;
    memcpy(pl.skill, sv.skill, NSKILL); pl.skillB = sv.skillB; pl.skillR = sv.skillR;
    pl.lifepots = sv.lifepots; pl.manapots = sv.manapots; pl.shards = sv.shards; waystones = sv.waystones; deepest = sv.deepest; act_clear = sv.act_clear;
    hooks.kills = sv.kills; hooks.deaths = sv.deaths;
    difficulty = sv.difficulty < NDIFF ? sv.difficulty : 0; diff_unlocked = sv.diff_unlocked < NDIFF ? sv.diff_unlocked : 0;
    memcpy(ways_d, sv.ways_d, NDIFF); memcpy(deep_d, sv.deep_d, NDIFF);
    memcpy(pl.equip, sv.equip, sizeof(sv.equip)); memcpy(pl.bag, sv.bag, sizeof(sv.bag)); memcpy(stash, sv.stash, sizeof(sv.stash));
    player_recalc(); pl.hp = pl.hpmax; pl.mp = pl.mpmax;
    return 1;
}

// ---------------- game flow ----------------
static void empty_item(Item *it) { memset(it, 0, sizeof(*it)); it->base = 0xFF; }

static void new_game(int cls) {
    memset(&pl, 0, sizeof(pl));
    for (int i = 0; i < SLOT_COUNT; i++) empty_item(&pl.equip[i]);
    for (int i = 0; i < BAG_SIZE; i++) { empty_item(&pl.bag[i]); empty_item(&stash[i]); }
    pl.cls = cls; pl.level = 1; pl.skill[0] = 1; pl.skillB = 0; pl.skillR = -1;
    if (cls == CLS_VANGUARD) { pl.might = 10; pl.agi = 6; pl.will = 4; pl.vig = 10; item_make_base(&pl.equip[SLOT_WEAPON], 0); pl.lifepots = 3; pl.manapots = 1; }
    else if (cls == CLS_ASHCALLER) { pl.might = 4; pl.agi = 6; pl.will = 10; pl.vig = 8; item_make_base(&pl.equip[SLOT_WEAPON], 4); pl.lifepots = 2; pl.manapots = 2; }
    else { pl.might = 6; pl.agi = 10; pl.will = 4; pl.vig = 8; item_make_base(&pl.equip[SLOT_WEAPON], 5); pl.lifepots = 3; pl.manapots = 1; }
    pl.shards = 1; pl.gold = 30;
    waystones = 0; deepest = 0; act_clear = 0; dungeon_live = 0;
    difficulty = 0; diff_unlocked = 0; memset(ways_d, 0, NDIFF); memset(deep_d, 0, NDIFF);
    player_recalc(); pl.hp = pl.hpmax; pl.mp = pl.mpmax;
}

static u32 xp_for(int lv) { return 40 * lv * lv + 10 * lv; }
static void level_up_stats(void) {
    if (pl.cls == CLS_VANGUARD) { pl.might += 2; pl.vig += 2; } else if (pl.cls == CLS_ASHCALLER) { pl.will += 2; pl.vig += 1; pl.agi += 1; } else { pl.agi += 2; pl.vig += 1; pl.might += 1; }
}

// Test tools can start a hero on a harder difficulty at a set level with gear of that depth,
// so Veteran and Inferno get played without a full run through the levels below.
static void apply_debug_start(void) {
    int d = hooks.debug_diff < NDIFF ? hooks.debug_diff : NDIFF - 1, lv = hooks.debug_level;
    if (lv > 30) lv = 30;
    while (pl.level < lv) { pl.level++; pl.skillpts++; level_up_stats(); }
    if (pl.level > 1) pl.xp = xp_for(pl.level - 1);
    diff_unlocked = d; difficulty = d;
    if (d || lv > 1) {
        int ilvl = d ? 5 * d : (lv / 3 > 1 ? lv / 3 : 1);
        for (int s = 0; s < SLOT_COUNT; s++) {
            Item *it = &pl.equip[s];
            for (int tries = 0; tries < 400; tries++) {
                item_roll(it, ilvl, RAR_MAGIC);
                if (it->rarity == RAR_RELIC || item_slot(it) != s) continue;
                if (s == SLOT_WEAPON && item_kind(it) != pl.cls) continue;  // weapon kinds follow class order
                break;
            }
            if (item_slot(it) != s) memset(it, 0, sizeof(*it)), it->base = 0xFF;
        }
        pl.lifepots = 6; pl.manapots = 4; pl.shards = 3; pl.gold = 500 * (d + 1);
    }
    player_recalc(); pl.hp = pl.hpmax; pl.mp = pl.mpmax;
}

static void restock_shop(void) {
    int lv = (deepest > 1 ? deepest : 1) + 5 * difficulty;
    for (int i = 0; i < 6; i++) item_roll(&shop[i], lv, rndr(0, 9) < 7 ? RAR_COMMON : RAR_MAGIC);
}

static void camera_update(void) {
    int px = FX_PX(pl.x) - 120, py = FX_PX(pl.y) - 84;
    int mw = cmap_w * 16 - 240, mh = cmap_h * 16 - 160;
    if (px < 0) px = 0; if (py < 0) py = 0; if (px > mw) px = mw; if (py > mh) py = mh;
    cam_x = px; cam_y = py - 8;  // HUD row on top
    if (cam_y < -8) cam_y = -8;
}

void enter_town(int via_portal) {
    mode = MODE_TOWN; menu = MENU_NONE;
    cmap = tmap; cmap_w = TOWN_W; cmap_h = TOWN_H;
    if (via_portal) player_reset_at(16, 11); else player_reset_at(14, 11);
    hooks.town_visits++;
    restock_shop();
    save_game();
    ui_clear();
}

void enter_floor(int f, int from_town) {
    menu = MENU_NONE; ui_clear();
    if (from_town && dungeon_live && floor_no == f) {
        cmap = dmap; cmap_w = MAP_W; cmap_h = MAP_H; mode = MODE_DUNGEON;
        int found = 0;
        for (int i = 0; i < MAX_GROUND; i++) if (grounds[i].alive && grounds[i].kind == G_PORTAL) {
            int cx = grounds[i].x >> 4, cy = grounds[i].y >> 4; find_floor_near(&cx, &cy); player_reset_at(cx, cy); found = 1;
            grounds[i].alive = 0;  // the portal closes behind the hero
        }
        if (!found) { int cx = entry_cx, cy = entry_cy + 1; find_floor_near(&cx, &cy); player_reset_at(cx, cy); }
        return;
    }
    gen_floor(f);
    dungeon_live = 1; mode = MODE_DUNGEON;
    if (f > deepest) deepest = f;
    int cx = entry_cx, cy = entry_cy + 1;
    if (cell_solid(cx, cy)) find_floor_near(&cx, &cy);
    player_reset_at(cx, cy);
    if (f == 5) msg("THE KILN BURNS AHEAD", 12);
}

void player_died(void) {
    mode = MODE_DEAD; hooks.deaths++; sfx(SFX_DIE); dead_draw();
}

void give_xp(int x) {
    if (pl.level >= 30) return;
    int over = pl.level - (eff_floor() * 3 + 2);   // heroes far above the floor's level learn little there
    if (over > 0) { int pct = 100 - 15 * over; if (pct < 5) pct = 5; x = x * pct / 100; if (x < 1) x = 1; }
    pl.xp += x;
    while (pl.level < 30 && pl.xp >= xp_for(pl.level)) {
        pl.level++; pl.skillpts++; hooks.levelups++;
        level_up_stats();
        player_recalc(); pl.hp = pl.hpmax; pl.mp = pl.mpmax;
        msg("LEVEL UP! NEW SKILL POINT", 13); sfx(SFX_LEVEL);
    }
}

// ---------------- checks and hooks ----------------
static void check_invariants(void) {
    u32 e = 0;
    if (mode != MODE_TOWN && mode != MODE_DUNGEON) return;
    if (pl.hp < 0 || pl.hp > pl.hpmax) e |= 1;
    if (pl.mp < 0 || pl.mp > pl.mpmax) e |= 2;
    if ((mode == MODE_TOWN || mode == MODE_DUNGEON) && !box_free(pl.x, pl.y, 5)) e |= 4;
    for (int i = 0; i < MAX_MON; i++) if (mons[i].flags & MF_ALIVE) {
        int x = FX_PX(mons[i].x), y = FX_PX(mons[i].y);
        if (x < 0 || y < 0 || x >= MAP_W * 16 || y >= MAP_H * 16 || mons[i].hp <= 0 || mons[i].hp > mons[i].hpmax) e |= 8;
    }
    for (int i = 0; i < SLOT_COUNT; i++) if (!item_valid(&pl.equip[i]) || (pl.equip[i].base != 0xFF && item_slot(&pl.equip[i]) != i)) e |= 16;
    for (int i = 0; i < BAG_SIZE; i++) if (!item_valid(&pl.bag[i]) || !item_valid(&stash[i])) e |= 16;
    if (pl.gold > 9999999) e |= 32;
    for (int i = 0; i < MAX_GROUND; i++) if (grounds[i].alive && grounds[i].kind == G_ITEM && !item_valid(&grounds[i].it)) e |= 64;
    if (mode > MODE_VICTORY || menu > MENU_STASH) e |= 256;
    if (pl.level < 1 || pl.level > 30 || pl.skillpts > 30 || pl.cls >= CLS_COUNT) e |= 512;
    if (difficulty >= NDIFF || diff_unlocked >= NDIFF || difficulty > diff_unlocked) e |= 2048;
    for (int i = 0; i < NSKILL; i++) if (pl.skill[i] > 5) e |= 512;
    if (pl.skillB >= NSKILL || pl.skillR >= NSKILL || skill_is_passive(pl.skillB) || skill_is_passive(pl.skillR)) e |= 1024;
    u32 nw = e & ~hooks.err_flags;
    if (nw) hooks.err_count++;
    hooks.err_flags |= e;
}

static void hooks_update(void) {
    hooks.magic = 0x4B484443; hooks.version = 1; hooks.frame = frame;
    hooks.mode = mode; hooks.menu = menu; hooks.cls = pl.cls; hooks.floor = floor_no;
    hooks.level = pl.level; hooks.deepest = deepest; hooks.waystones = waystones;
    hooks.hp = pl.hp; hooks.hpmax = pl.hpmax; hooks.mp = pl.mp; hooks.mpmax = pl.mpmax;
    hooks.px = FX_PX(pl.x); hooks.py = FX_PX(pl.y); hooks.gold = pl.gold; hooks.xp = pl.xp;
    hooks.skillpts = pl.skillpts; int bc = 0; for (int i = 0; i < BAG_SIZE; i++) if (pl.bag[i].base != 0xFF) bc++; hooks.bag_count = bc;
    hooks.nmon = mode == MODE_DUNGEON ? count_alive() : 0;
    int np = 0, ng = 0; for (int i = 0; i < MAX_PROJ; i++) np += projs[i].alive; for (int i = 0; i < MAX_GROUND; i++) ng += grounds[i].alive;
    hooks.nproj = np; hooks.nground = ng; hooks.cursor = menu_cursor; hooks.lifepots = pl.lifepots; hooks.manapots = pl.manapots;
    hooks.map_addr = (u32)cmap; hooks.mon_addr = (u32)mons; hooks.ground_addr = (u32)grounds; hooks.proj_addr = (u32)projs; hooks.player_addr = (u32)&pl;
    hooks.map_w = cmap_w; hooks.map_h = cmap_h; hooks.stairs_x = stairs_cx; hooks.stairs_y = stairs_cy; hooks.entry_x = entry_cx; hooks.entry_y = entry_cy;
    hooks.boss_hp = 0; for (int i = 0; i < MAX_MON; i++) if ((mons[i].flags & MF_ALIVE) && (mons[i].flags & MF_BOSS)) hooks.boss_hp = mons[i].hp;
    memcpy(hooks.skill, pl.skill, NSKILL); hooks.skillB = pl.skillB; hooks.skillR = pl.skillR; hooks.shards = pl.shards;
    hooks.difficulty = difficulty; hooks.diff_unlocked = diff_unlocked;
    u32 h = 2166136261u; h = (h ^ (u32)pl.x) * 16777619u; h = (h ^ (u32)pl.y) * 16777619u; h = (h ^ (u32)pl.hp) * 16777619u; h = (h ^ pl.gold) * 16777619u;
    h = (h ^ pl.xp) * 16777619u; h = (h ^ rng_state) * 16777619u; h = (h ^ (mode | menu << 8 | floor_no << 16 | difficulty << 24)) * 16777619u;
    hooks.state_hash = h;
}

// ---------------- main ----------------
void main(void) {
    REG_WAITCNT = 0x4317;
    REG_DISPCNT = DCNT_MODE0 | DCNT_OBJ_1D;
    dma3_copy32((void *)MEM_PAL, pal_bg, 128);
    dma3_copy32((void *)MEM_PAL_OBJ, pal_obj, 128);
    dma3_copy32((void *)OBJ_TILES, tiles_obj, OBJ_TILE_COUNT * 8);
    world_init_gfx();
    ui_init();
    sfx_init();
    oam_clear();
    gen_town();
    REG_DISPSTAT = 1 << 3; REG_IE = 1; REG_IME = 1;
    has_save = load_save(0);
    mode = MODE_TITLE; title_sel = has_save ? 1 : 0;
    title_draw(title_sel, has_save);
    REG_DISPCNT = DCNT_MODE0 | DCNT_OBJ_1D | DCNT_BG0 | DCNT_BG1 | DCNT_OBJ;
    u16 prev = 0;
    for (;;) {
        vblank_wait();
        dma3_copy32((void *)MEM_OAM, oam_shadow, 256);
        int world_on = (mode == MODE_TOWN || mode == MODE_DUNGEON) && menu == MENU_NONE;
        if (world_on) world_flush();
        keys_now = ~REG_KEYINPUT & 0x3FF;
        keys_hit = keys_now & ~prev; prev = keys_now;
        frame++;
        switch (mode) {
        case MODE_TITLE:
            if (keys_hit & (KEY_UP | KEY_DOWN)) { if (has_save) title_sel ^= 1; sfx(SFX_MENU); title_draw(title_sel, has_save); }
            if (keys_hit & (KEY_A | KEY_START)) {
                rnd_seed(hooks.seed_override ? hooks.seed_override : frame * 2654435761u ^ 0xC1DE);
                hooks.seed = rng_state;
                if (title_sel == 1 && load_save(1)) enter_town(0);
                else { mode = MODE_CLASS; title_sel = 0; class_draw(0); }
            }
            break;
        case MODE_CLASS:
            if (keys_hit & KEY_RIGHT) { title_sel = (title_sel + 1) % CLS_COUNT; sfx(SFX_MENU); class_draw(title_sel); }
            if (keys_hit & KEY_LEFT) { title_sel = (title_sel + CLS_COUNT - 1) % CLS_COUNT; sfx(SFX_MENU); class_draw(title_sel); }
            oam_clear();
            {   // hero previews
                static const u16 T[CLS_COUNT] = {SPR_HEROV_down_0, SPR_HEROA_down_0, SPR_HEROS_down_0};
                static const u8 PALS[CLS_COUNT] = {0, 1, 14};
                for (int c = 0; c < CLS_COUNT; c++) {
                    oam_shadow[c * 4] = 56; oam_shadow[c * 4 + 1] = (24 + c * 80) | (1 << 14);
                    oam_shadow[c * 4 + 2] = (T[c] + ((frame >> 4) & 1) * 4) | (PALS[c] << 12);
                }
            }
            if (keys_hit & (KEY_A | KEY_START)) { new_game(title_sel); if (hooks.debug_diff || hooks.debug_level) apply_debug_start(); oam_clear(); enter_town(0); }
            break;
        case MODE_TOWN:
        case MODE_DUNGEON:
            if (menu != MENU_NONE) { menu_update(); oam_clear(); break; }
            player_update();
            if (mode != MODE_TOWN && mode != MODE_DUNGEON) break;
            if (menu != MENU_NONE) { oam_clear(); break; }
            if (mode == MODE_DUNGEON) { monsters_update(); projs_update(); grounds_update(); reveal_around(); }
            if (mode != MODE_TOWN && mode != MODE_DUNGEON) break;
            camera_update();
            world_render();
            actors_draw();
            hud_draw();
            break;
        case MODE_DEAD:
            oam_clear();
            if (keys_hit & KEY_A) {
                pl.gold -= pl.gold / 10; pl.hp = pl.hpmax; pl.mp = pl.mpmax; pl.potion_heal = pl.potion_mana = 0; pl.ward = 0;
                dungeon_live = 0; enter_town(0);
            }
            break;
        case MODE_VICTORY:
            oam_clear();
            if (frame & 1) victory_draw();
            if (keys_hit & KEY_A) {
                int unlocked = 0;
                if (difficulty == diff_unlocked && diff_unlocked < NDIFF - 1) { diff_unlocked++; set_difficulty(diff_unlocked); unlocked = 1; }
                dungeon_live = 0; enter_town(0);
                if (unlocked) msg(difficulty == DIFF_VETERAN ? "VETERAN UNLOCKED" : "INFERNO UNLOCKED", 12);
            }
            break;
        }
        check_invariants();
        hooks_update();
    }
}

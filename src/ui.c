// UI: text, HUD, menus (bag, hero, skills, smith, healer, stash, waystone, map), title screens.
#include "common.h"
#include <string.h>

#define SB1 SCREENBLOCK(29)
u8 menu_cursor;
static u8 menu_scroll, shop_mode;
static char msgbuf[31]; static u8 msgpal; static u16 msgtime;
Item stash[BAG_SIZE] EWRAM;
Item shop[6] EWRAM;
static const char *const SKILL_NAMES[CLS_COUNT][NSKILL] = {
    {"CLEAVE", "SHIELD BASH", "WHIRL", "IRON SKIN", "RALLY CRY", "BULWARK", "CHARGE", "GROUND STOMP", "EARTHSPLITTER", "WAR CRY", "IRON WILL", "AVALANCHE"},
    {"EMBER BOLT", "FLAME WAVE", "METEOR SEED", "WARM BLOOD", "CINDER WARD", "ASH STEP", "FIRE RING", "LIVING FLAME", "FIRESTORM", "KILN HEART", "EMBER ORBIT", "CATACLYSM"},
    {"QUICK SHOT", "SPLIT ARROW", "ARROW RAIN", "SPIKE TRAP", "SNARE", "BLAST TRAP", "KEEN EYE", "EVASION", "SHADOW STEP", "VENOM ARROW", "HAWK CALL", "VOLLEY"}};
static const char *const TREE_NAMES[CLS_COUNT][4] = {{"BLADE", "IRON", "WRATH", "VALOR"}, {"FIRE", "WARD", "PYRE", "KILN"}, {"BOW", "TRAPS", "SHADOW", "WILD"}};
static const char *const DIFF_NAMES[NDIFF] = {"NORMAL", "VETERAN", "INFERNO"};
static const char *const CLASS_NAMES[CLS_COUNT] = {"VANGUARD", "ASHCALLER", "STALKER"};
static const u8 SKILL_REQ[NSKILL] = {1, 4, 8, 1, 4, 8, 1, 4, 8, 12, 16, 20};
static const char *const SLOT_NAMES[SLOT_COUNT] = {"WEAPON", "HELM", "BODY", "GLOVES", "BOOTS", "RING", "AMULET"};

void ui_init(void) {
    dma3_copy32((void *)CHARBLOCK(1), tiles_ui, UI_TILE_COUNT * 8);
    REG_BG1CNT = 1 << 2 | (29 << 8) | 0;
    ui_clear();
}
void ui_clear(void) { for (int i = 0; i < 32 * 32; i++) SB1[i] = 0; }
static void fill_panel(void) { for (int i = 0; i < 32 * 20; i++) SB1[i] = UI_PANEL | (15 << 12); }
void text(int col, int row, const char *s, int pal) {
    volatile u16 *d = &SB1[row * 32 + col];
    while (*s && col < 30) { char c = *s++; if (c >= 'a' && c <= 'z') c -= 32; if (c < 32 || c > 95) c = '?'; *d++ = (UI_FONT + c - 32) | (pal << 12); col++; }
}
static void textn(int col, int row, s32 v, int pal) { char b[12]; num_to_str(v, b); text(col, row, b, pal); }
void text_clear_row(int row) { for (int i = 0; i < 32; i++) SB1[row * 32 + i] = 0; }
static void panel_row(int row) { for (int i = 0; i < 30; i++) SB1[row * 32 + i] = UI_PANEL | (15 << 12); }
void msg(const char *s, int pal) { int i = 0; while (s[i] && i < 30) { msgbuf[i] = s[i]; i++; } msgbuf[i] = 0; msgpal = pal; msgtime = 150; }

static void bar(int col, int row, int tiles, int val, int max, int base) {
    int px = max > 0 ? val * tiles * 8 / max : 0;
    if (val > 0 && px == 0) px = 1;
    for (int i = 0; i < tiles; i++) { int f = px - i * 8; f = f < 0 ? 0 : f > 8 ? 8 : f; SB1[row * 32 + col + i] = (base + f) | (15 << 12); }
}

static u32 xp_need(int l) { return 40 * l * l + 10 * l; }

void hud_draw(void) {
    panel_row(0);
    bar(0, 0, 7, pl.hp, pl.hpmax, UI_LIFE0);
    bar(8, 0, 5, pl.mp, pl.mpmax, UI_MANA0);
    if (mode == MODE_TOWN) text(14, 0, "TOWN", 15); else { text(14, 0, "F", 15); textn(15, 0, floor_no, 15); }
    if (difficulty) text(17, 0, difficulty == DIFF_VETERAN ? "V" : "I", difficulty == DIFF_VETERAN ? 13 : 12);
    text(19, 0, "L", 15); textn(20, 0, pl.level, 15);
    char b[12]; num_to_str(pl.gold, b); int n = strlen(b); text(29 - n, 0, b, 13); text(29, 0, "G", 13);
    // xp strip and belt on the bottom row
    panel_row(19);
    u32 lo = pl.level > 1 ? xp_need(pl.level - 1) : 0, hi = xp_need(pl.level);
    bar(0, 19, 4, pl.xp - lo, hi - lo, UI_XP0);
    SB1[19 * 32 + 5] = UI_DOT_RED | (15 << 12); textn(6, 19, pl.lifepots, 15);
    SB1[19 * 32 + 8] = UI_DOT_BLUE | (15 << 12); textn(9, 19, pl.manapots, 15);
    SB1[19 * 32 + 11] = UI_DOT_TEAL | (15 << 12); textn(12, 19, pl.shards, 15);
    text(14, 19, "B:", 11); text(16, 19, pl.skillB >= 0 ? SKILL_NAMES[pl.cls][pl.skillB] : "-", 15);
    if (pl.skillpts) text(28, 19, "+", 12); 
    if (msgtime) { msgtime--; panel_row(18); text(0, 18, msgbuf, msgpal); if (!msgtime) text_clear_row(18); }
    else text_clear_row(18);
}

// ---- minimap ----
#define MAPT 16
static u32 mapt[MAPT * MAPT * 8] EWRAM;
static void map_px(int x, int y, int c) {
    int t = (y >> 3) * MAPT + (x >> 3);
    u32 *w = &mapt[t * 8 + (y & 7)];
    int sh = (x & 7) * 4; *w = (*w & ~(15u << sh)) | ((u32)c << sh);
}
static void draw_map(void) {
    fill_panel();
    text(9, 0, "HOLLOW MINE", 15); textn(21, 0, floor_no, 15);
    for (int i = 0; i < MAPT * MAPT * 8; i++) mapt[i] = 0x11111111;
    int pcx = FX_PX(pl.x) >> 4, pcy = FX_PX(pl.y) >> 4;
    for (int y = 0; y < MAP_H; y++)
        for (int x = 0; x < MAP_W; x++) {
            if (!dseen[y * MAP_W + x]) continue;
            int m = dmap[y * MAP_W + x], c;
            if (m == MT_STAIRS) c = 9; else if (m == MT_ENTRY) c = 12; else if (m == MT_WAYSTONE) c = 7; else if (m == MT_LAVA) c = 10; else if (m == MT_POOL) c = 8;
            else if (cell_solid(x, y)) { c = 13; int any = 0; for (int k = 0; k < 4; k++) { int nx = x + (k == 0) - (k == 1), ny = y + (k == 2) - (k == 3); if (nx >= 0 && ny >= 0 && nx < MAP_W && ny < MAP_H && !cell_solid(nx, ny)) any = 1; } if (!any) continue; }
            else c = 4;
            map_px(x * 2, y * 2, c); map_px(x * 2 + 1, y * 2, c); map_px(x * 2, y * 2 + 1, c); map_px(x * 2 + 1, y * 2 + 1, c);
        }
    for (int dy = -1; dy <= 2; dy++) for (int dx = -1; dx <= 2; dx++) if (pcx * 2 + dx >= 0 && pcy * 2 + dy >= 0 && pcx * 2 + dx < MAP_W * 2 && pcy * 2 + dy < MAP_H * 2) map_px(pcx * 2 + dx, pcy * 2 + dy, 5);
    dma3_copy32((void *)(CHARBLOCK(1) + UI_MAPBASE * 16), mapt, MAPT * MAPT * 8);
    for (int ty = 0; ty < MAPT; ty++) for (int tx = 0; tx < MAPT; tx++) SB1[(2 + ty) * 32 + 7 + tx] = (UI_MAPBASE + ty * MAPT + tx) | (15 << 12);
    text(5, 19, "ANY BUTTON TO CLOSE", 11);
}

// ---- menus ----
static int bag_entries(void) { return SLOT_COUNT + BAG_SIZE + 1; }
static Item *bag_item(int i) { return i < SLOT_COUNT ? &pl.equip[i] : i < SLOT_COUNT + BAG_SIZE ? &pl.bag[i - SLOT_COUNT] : 0; }
static int rar_pal(const Item *it) { return it->rarity == RAR_COMMON ? 15 : 15 - it->rarity; }

static void item_details(const Item *it, int row) {
    if (!it || it->base == 0xFF) return;
    char b[32]; item_name(it, b); text(1, row, b, rar_pal(it));
    for (int l = 0; l < 5; l++) { item_desc(it, l, b); if (b[0]) text(2, row + 1 + l, b, l ? 14 : 15); }
}

static int skill_can_learn(int s) {
    if (!pl.skillpts || pl.skill[s] >= 5 || pl.level < SKILL_REQ[s]) return 0;
    if (s % 3 && pl.skill[s - 1] == 0) return 0;
    return 1;
}

static int has_bag_space(void) { for (int i = 0; i < BAG_SIZE; i++) if (pl.bag[i].base == 0xFF) return i; return -1; }

static void waystone_list(int *out, int *n) {
    *n = 0; out[(*n)++] = 1;
    if (waystones & 4) out[(*n)++] = 2;
    if (waystones & 16) out[(*n)++] = 4;
    if (mode == MODE_DUNGEON) out[(*n)++] = 0;  // town
}

void menu_draw(void) {
    char b[32];
    if (menu == MENU_MAP) { draw_map(); return; }
    fill_panel();
    if (menu == MENU_BAG || menu == MENU_HERO || menu == MENU_SKILLS) {
        text(0, 0, "<L", 11); text(28, 0, "R>", 11);
        text(5, 0, "BAG", menu == MENU_BAG ? 13 : 11); text(11, 0, "HERO", menu == MENU_HERO ? 13 : 11); text(18, 0, "SKILLS", menu == MENU_SKILLS ? 13 : 11);
    }
    if (menu == MENU_BAG) {
        int n = bag_entries();
        if (menu_cursor < menu_scroll) menu_scroll = menu_cursor;
        if (menu_cursor >= menu_scroll + 10) menu_scroll = menu_cursor - 9;
        for (int r = 0; r < 10 && menu_scroll + r < n; r++) {
            int i = menu_scroll + r, row = 2 + r;
            if (i == menu_cursor) SB1[row * 32] = UI_CURSOR | (15 << 12);
            if (i < SLOT_COUNT) text(1, row, SLOT_NAMES[i], 11);
            Item *it = bag_item(i);
            if (it) { if (it->base == 0xFF) text(8, row, "-", 11); else { item_name(it, b); b[21] = 0; text(8, row, b, rar_pal(it)); } }
            else { text(1, row, "EMBER SHARD X", 14); textn(14, row, pl.shards, 14); }
        }
        Item *it = bag_item(menu_cursor);
        if (it) item_details(it, 13);
        else text(1, 13, "OPENS A PORTAL TO TOWN", 15);
        text(0, 19, "A:USE B:BACK SEL:DROP", 11);
    } else if (menu == MENU_HERO) {
        text(1, 2, CLASS_NAMES[pl.cls], 13); text(14, 2, "LEVEL", 15); textn(20, 2, pl.level, 15);
        text(1, 3, "XP", 11); textn(4, 3, pl.xp, 15); text(12, 3, "NEXT", 11); textn(17, 3, xp_need(pl.level), 15);
        static const char *const SN[4] = {"MIGHT", "AGILITY", "WILL", "VIGOR"};
        u8 sv[4] = {pl.might, pl.agi, pl.will, pl.vig};
        for (int i = 0; i < 4; i++) { text(1, 5 + i, SN[i], 11); textn(10, 5 + i, sv[i], 15); }
        text(15, 5, "LIFE", 11); textn(22, 5, pl.hpmax, 15); text(15, 6, "MANA", 11); textn(22, 6, pl.mpmax, 15);
        text(15, 7, "ARMOR", 11); textn(22, 7, pl.armor, 15); text(15, 8, "DODGE%", 11); textn(22, 8, pl.dodge, 15);
        text(1, 10, "DAMAGE", 11); textn(10, 10, pl.dlo * pl.dmg_pct / 100, 15); text(13, 10, "-", 15); textn(14, 10, pl.dhi * pl.dmg_pct / 100 + pl.firedmg_hi, 15);
        text(1, 11, "SPELL%", 11); textn(10, 11, pl.spell_pct, 15); text(15, 11, "ATK SPD+", 11); textn(24, 11, pl.atkspd, 15);
        text(1, 12, "FIRE RES%", 11); textn(10, 12, pl.fireres, 15); text(1, 13, "CRIT%", 11); textn(10, 13, pl.crit, 15); text(15, 12, "MAGIC FIND", 11); textn(26, 12, pl.mf_pct, 15);
        text(1, 14, "KILLS", 11); textn(10, 14, hooks.kills, 15); text(15, 14, "DEEPEST", 11); textn(24, 14, deepest, 15);
        text(1, 15, "DIFFICULTY", 11); text(12, 15, DIFF_NAMES[difficulty], difficulty ? 12 : 15);
        text(1, 17, "STATS RISE BY THEMSELVES.", 11);
    } else if (menu == MENU_SKILLS) {
        text(1, 1, "POINTS", 11); textn(8, 1, pl.skillpts, pl.skillpts ? 12 : 15);
        if (pl.allskills) { text(12, 1, "ALL SKILLS +", 14); textn(24, 1, pl.allskills, 14); }
        for (int s = 0; s < NSKILL; s++) {
            int row = 2 + s + s / 3;
            if (s % 3 == 0) text(24, row, TREE_NAMES[pl.cls][s / 3], 11);
            if (s == menu_cursor) SB1[row * 32] = UI_CURSOR | (15 << 12);
            text(1, row, SKILL_NAMES[pl.cls][s], pl.skill[s] ? 15 : 11);
            textn(15, row, pl.skill[s], 15); text(16, row, "/5", 11);
            if (pl.level < SKILL_REQ[s]) { text(19, row, "LV", 11); textn(21, row, SKILL_REQ[s], 11); }
            else if (skill_is_passive(s)) text(19, row, "P", 11);
            if (pl.skillB == s) text(19, row, "B", 13);
            if (pl.skillR == s) text(21, row, "R", 13);
        }
        text(0, 17, "A:LEARN SEL:SET B ST:SET R", 11);
        text(0, 18, "B:BACK", 11);
    } else if (menu == MENU_SHOP) {
        text(1, 0, "SMITH", 13); text(10, 0, shop_mode ? "SELL" : "BUY", 15); text(16, 0, "L/R SWITCH", 11);
        textn(24, 1, pl.gold, 13); text(29, 1, "G", 13);
        int n = shop_mode ? BAG_SIZE : 6;
        if (menu_cursor < menu_scroll) menu_scroll = menu_cursor;
        if (menu_cursor >= menu_scroll + 10) menu_scroll = menu_cursor - 9;
        for (int r = 0; r < 10 && menu_scroll + r < n; r++) {
            int i = menu_scroll + r, row = 2 + r;
            Item *it = shop_mode ? &pl.bag[i] : &shop[i];
            if (i == menu_cursor) SB1[row * 32] = UI_CURSOR | (15 << 12);
            if (it->base == 0xFF) { text(1, row, "-", 11); continue; }
            item_name(it, b); b[21] = 0; text(1, row, b, rar_pal(it));
            textn(24, row, shop_mode ? item_value(it) : item_value(it) * 4, 13);
        }
        item_details(shop_mode ? &pl.bag[menu_cursor] : &shop[menu_cursor], 13);
        text(0, 19, shop_mode ? "A:SELL B:BACK" : "A:BUY B:BACK", 11);
    } else if (menu == MENU_HEALER) {
        text(1, 0, "HEALER", 13); text(1, 1, "YOUR WOUNDS ARE MENDED.", 15);
        textn(24, 1, pl.gold, 13); text(29, 1, "G", 13);
        static const char *const W[3] = {"LIFE POTION", "MANA POTION", "EMBER SHARD"};
        static const u8 P[3] = {20, 20, 40};
        for (int i = 0; i < 3; i++) {
            if (i == menu_cursor) SB1[(4 + i * 2) * 32] = UI_CURSOR | (15 << 12);
            text(1, 4 + i * 2, W[i], 15); textn(20, 4 + i * 2, P[i], 13); text(23, 4 + i * 2, "G", 13);
        }
        text(1, 12, "BELT", 11); textn(7, 12, pl.lifepots, 15); text(9, 12, "LIFE", 11); textn(15, 12, pl.manapots, 15); text(17, 12, "MANA", 11);
        text(1, 13, "SHARDS", 11); textn(8, 13, pl.shards, 15);
        text(0, 19, "A:BUY B:BACK", 11);
    } else if (menu == MENU_STASH) {
        text(1, 0, "STASH", 13); text(8, 0, shop_mode ? "STASH TO BAG" : "BAG TO STASH", 15); text(22, 0, "L/R", 11);
        Item *list = shop_mode ? stash : pl.bag;
        if (menu_cursor < menu_scroll) menu_scroll = menu_cursor;
        if (menu_cursor >= menu_scroll + 10) menu_scroll = menu_cursor - 9;
        for (int r = 0; r < 10; r++) {
            int i = menu_scroll + r, row = 2 + r;
            if (i == menu_cursor) SB1[row * 32] = UI_CURSOR | (15 << 12);
            if (list[i].base == 0xFF) { text(1, row, "-", 11); continue; }
            item_name(&list[i], b); b[26] = 0; text(1, row, b, rar_pal(&list[i]));
        }
        item_details(&list[menu_cursor], 13);
        text(0, 19, "A:MOVE B:BACK", 11);
    } else if (menu == MENU_WAYSTONE) {
        text(1, 0, "WAYSTONE", 13); text(1, 1, "TRAVEL TO", 15);
        text(12, 0, DIFF_NAMES[difficulty], difficulty ? 12 : 15);
        if (diff_unlocked && mode == MODE_TOWN) text(1, 17, "LEFT/RIGHT: DIFFICULTY", 11);
        int l[5], n; waystone_list(l, &n);
        for (int i = 0; i < n; i++) {
            if (i == menu_cursor) SB1[(3 + i * 2) * 32] = UI_CURSOR | (15 << 12);
            if (l[i]) { text(1, 3 + i * 2, "HOLLOW MINE", 15); textn(13, 3 + i * 2, l[i], 15); }
            else text(1, 3 + i * 2, "EMBERWICK", 15);
        }
        text(0, 19, "A:GO B:BACK", 11);
    }
}

void menu_open(int m) {
    menu = m; menu_cursor = 0; menu_scroll = 0; shop_mode = 0;
    if (m == MENU_HEALER) { pl.hp = pl.hpmax; pl.mp = pl.mpmax; }
    sfx(SFX_MENU);
    menu_draw();
}

static void menu_close(void) { menu = MENU_NONE; ui_clear(); }

static void use_shard(void) {
    if (!pl.shards) return;
    if (mode != MODE_DUNGEON) { msg("ONLY IN THE MINE", 11); return; }
    pl.shards--;
    for (int i = 0; i < MAX_GROUND; i++) if (grounds[i].alive && grounds[i].kind == G_PORTAL) grounds[i].alive = 0;
    portal_floor = floor_no;
    place_ground(G_PORTAL, FX_PX(pl.x), FX_PX(pl.y) + 2, 0, 0);
    menu_close();
    enter_town(1);
}

void menu_update(void) {
    u16 k = keys_hit;
    if (!k) return;
    if (menu == MENU_MAP) { menu_close(); return; }
    if (menu == MENU_BAG || menu == MENU_HERO || menu == MENU_SKILLS) {
        if (k & KEY_B) { menu_close(); return; }
        if (k & (KEY_L | KEY_R)) {
            int t = menu == MENU_BAG ? 0 : menu == MENU_HERO ? 1 : 2;
            t = (t + ((k & KEY_R) ? 1 : 2)) % 3;
            menu = t == 0 ? MENU_BAG : t == 1 ? MENU_HERO : MENU_SKILLS; menu_cursor = 0; menu_scroll = 0;
            sfx(SFX_MENU); menu_draw(); return;
        }
    } else if ((k & KEY_B) || (k & KEY_START)) { menu_close(); return; }
    int n = menu == MENU_BAG ? bag_entries() : menu == MENU_SKILLS ? NSKILL : menu == MENU_SHOP ? (shop_mode ? BAG_SIZE : 6) :
            menu == MENU_HEALER ? 3 : menu == MENU_STASH ? BAG_SIZE : menu == MENU_WAYSTONE ? 4 : 1;
    if (menu == MENU_WAYSTONE && mode == MODE_TOWN && diff_unlocked && (k & (KEY_LEFT | KEY_RIGHT))) {
        int d = difficulty + ((k & KEY_RIGHT) ? 1 : diff_unlocked);
        set_difficulty(d % (diff_unlocked + 1)); menu_cursor = 0; sfx(SFX_MENU); ui_clear(); menu_draw(); return;
    }
    if (menu == MENU_WAYSTONE) { int l[5]; int c; waystone_list(l, &c); n = c; }
    if (k & KEY_DOWN) { menu_cursor = (menu_cursor + 1) % n; }
    if (k & KEY_UP) { menu_cursor = (menu_cursor + n - 1) % n; }
    if ((menu == MENU_SHOP || menu == MENU_STASH) && (k & (KEY_L | KEY_R))) { shop_mode ^= 1; menu_cursor = 0; menu_scroll = 0; }
    if (k & KEY_A) {
        if (menu == MENU_BAG) {
            Item *it = bag_item(menu_cursor);
            if (!it) { use_shard(); return; }
            if (menu_cursor < SLOT_COUNT) {
                if (it->base != 0xFF && menu_cursor != SLOT_WEAPON) {
                    int f = has_bag_space(); if (f >= 0) { pl.bag[f] = *it; it->base = 0xFF; it->naff = 0; it->rarity = 0; player_recalc(); }
                }
            } else if (it->base != 0xFF) {
                int s = item_slot(it); Item t = pl.equip[s]; pl.equip[s] = *it; *it = t; player_recalc(); sfx(SFX_PICK);
            }
        } else if (menu == MENU_SKILLS) {
            if (skill_can_learn(menu_cursor)) {
                pl.skill[menu_cursor]++; pl.skillpts--; player_recalc();
                if (!skill_is_passive(menu_cursor)) {
                    if (pl.skillB < 0) pl.skillB = menu_cursor;
                    else if (pl.skillR < 0 && pl.skillB != menu_cursor) pl.skillR = menu_cursor;
                }
                sfx(SFX_LEVEL);
            }
        } else if (menu == MENU_SHOP) {
            if (shop_mode) {
                Item *it = &pl.bag[menu_cursor];
                if (it->base != 0xFF) { pl.gold += item_value(it); it->base = 0xFF; it->naff = 0; it->rarity = 0; sfx(SFX_PICK); }
            } else {
                Item *it = &shop[menu_cursor]; int price = item_value(it) * 4; int f = has_bag_space();
                if (it->base != 0xFF && pl.gold >= (u32)price && f >= 0) { pl.gold -= price; pl.bag[f] = *it; it->base = 0xFF; sfx(SFX_PICK); }
            }
        } else if (menu == MENU_HEALER) {
            static const u8 P[3] = {20, 20, 40};
            if (pl.gold >= P[menu_cursor]) {
                if (menu_cursor == 0 && pl.lifepots < 6) { pl.lifepots++; pl.gold -= 20; }
                else if (menu_cursor == 1 && pl.manapots < 6) { pl.manapots++; pl.gold -= 20; }
                else if (menu_cursor == 2 && pl.shards < 9) { pl.shards++; pl.gold -= 40; }
                sfx(SFX_PICK);
            }
        } else if (menu == MENU_STASH) {
            Item *src = shop_mode ? stash : pl.bag, *dst = shop_mode ? pl.bag : stash;
            if (src[menu_cursor].base != 0xFF)
                for (int i = 0; i < BAG_SIZE; i++) if (dst[i].base == 0xFF) { dst[i] = src[menu_cursor]; src[menu_cursor].base = 0xFF; src[menu_cursor].naff = 0; src[menu_cursor].rarity = 0; break; }
        } else if (menu == MENU_WAYSTONE) {
            int l[5], c; waystone_list(l, &c);
            int f = l[menu_cursor];
            menu_close();
            if (f == 0) enter_town(0); else enter_floor(f, 1);
            return;
        }
    }
    if (menu == MENU_BAG && (k & KEY_SELECT)) {
        Item *it = bag_item(menu_cursor);
        if (it && menu_cursor >= SLOT_COUNT && it->base != 0xFF) {
            if (mode == MODE_DUNGEON) { place_ground(G_ITEM, FX_PX(pl.x), FX_PX(pl.y) + 6, 0, it); it->base = 0xFF; it->naff = 0; it->rarity = 0; }
            else msg("SELL IT AT THE SMITH", 11);
        }
    }
    if (menu == MENU_SKILLS && (k & (KEY_SELECT | KEY_START))) {
        int s = menu_cursor;
        if (pl.skill[s] && !skill_is_passive(s)) {
            if (k & KEY_SELECT) { if (pl.skillR == s) pl.skillR = pl.skillB; pl.skillB = s; }
            else { if (pl.skillB == s) pl.skillB = pl.skillR; pl.skillR = s; }
        }
    }
    sfx(SFX_MENU);
    menu_draw();
}

void title_draw(int sel, int has_save) {
    fill_panel();
    text(10, 3, "CINDERDEEP", 12);
    text(6, 5, "THE HOLLOW MINE  ACT 1", 11);
    text(10, 10, "NEW GAME", sel == 0 ? 13 : 15);
    if (has_save) text(10, 12, "CONTINUE", sel == 1 ? 13 : 15);
    SB1[(10 + sel * 2) * 32 + 8] = UI_CURSOR | (15 << 12);
    text(5, 17, "PRESS A OR START", 11);
}
void class_draw(int sel) {
    fill_panel();
    text(7, 1, "CHOOSE YOUR HERO", 15);
    for (int c = 0; c < CLS_COUNT; c++) text(1 + c * 10, 10, CLASS_NAMES[c], sel == c ? 13 : 11);
    static const char *const D1[CLS_COUNT] = {"SHIELD AND SWORD. HIGH LIFE,", "FIRE MAGIC. LOW LIFE, STRIKES", "BOW AND TRAPS. QUICK AND HARD"};
    static const char *const D2[CLS_COUNT] = {"FIGHTS UP CLOSE.", "FROM RANGE.", "TO PIN DOWN."};
    text(1, 13, D1[sel], 15); text(1, 14, D2[sel], 15);
    text(4, 18, "LEFT/RIGHT, A TO CHOOSE", 11);
}
void dead_draw(void) {
    fill_panel();
    text(8, 7, "YOU HAVE FALLEN", 12);
    text(4, 10, "YOU WAKE IN EMBERWICK,", 15); text(4, 11, "A LITTLE GOLD LIGHTER.", 15);
    text(9, 16, "PRESS A", 11);
}
void victory_draw(void) {
    fill_panel();
    text(5, 4, "THE KILN GROWS COLD", 12);
    text(3, 7, "EMBERWICK IS SAFE, FOR NOW.", 15);
    text(5, 10, "LEVEL", 11); textn(14, 10, pl.level, 15);
    text(5, 11, "KILLS", 11); textn(14, 11, hooks.kills, 15);
    text(5, 12, "DEATHS", 11); textn(14, 12, hooks.deaths, 15);
    text(5, 13, "GOLD", 11); textn(14, 13, pl.gold, 15);
    if (difficulty == diff_unlocked && difficulty < NDIFF - 1) { text(4, 15, DIFF_NAMES[difficulty + 1], 12); text(5 + strlen(DIFF_NAMES[difficulty + 1]), 15, "AWAITS BELOW", 15); }
    else if (difficulty == NDIFF - 1) text(4, 15, "THE INFERNO IS QUENCHED", 12);
    text(3, 17, "ACT 1 COMPLETE. PRESS A", 13);
}

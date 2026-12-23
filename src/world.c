// World: dungeon floor generation, the town map, collision and background drawing.
#include "common.h"
#include <string.h>
#include <stdlib.h>
#include "town_map.inc"

u8 dmap[MAP_H * MAP_W] EWRAM;
u8 dseen[MAP_H * MAP_W] EWRAM;
u8 tmap[TOWN_H * TOWN_W] EWRAM;
u8 *cmap; int cmap_w, cmap_h;
s16 stairs_cx, stairs_cy, entry_cx, entry_cy;
static u16 bgbuf[32 * 32] EWRAM;
static u16 dist[MAP_H * MAP_W] EWRAM;

static const u8 SOLID[MT_COUNT] = {
    [MT_VOID] = 1, [MT_WALLTOP] = 1, [MT_WALLFACE] = 1, [MT_WALLTORCH] = 1, [MT_HOUSE] = 1, [MT_WINDOW] = 1,
    [MT_ROOF] = 1, [MT_WATER] = 1, [MT_FENCE] = 1, [MT_TREE] = 1, [MT_BRAZIER] = 1, [MT_DOOR] = 1,
    [MT_CAVETOP] = 1, [MT_CAVEFACE] = 1, [MT_POOL] = 1,
};

void world_init_gfx(void) {
    dma3_copy32((void *)CHARBLOCK(0), tiles_world, WORLD_TILE_COUNT * 8);
    REG_BG0CNT = 0 | (28 << 8) | 2;            // charblock 0, screenblock 28, priority 2
}

int mt_at(int cx, int cy) {
    if (cx < 0 || cy < 0 || cx >= cmap_w || cy >= cmap_h) return MT_VOID;
    return cmap[cy * cmap_w + cx];
}
int cell_solid(int cx, int cy) { return SOLID[mt_at(cx, cy)]; }

int box_free(s32 x, s32 y, int hw) {
    int px = FX_PX(x), py = FX_PX(y);
    int x0 = (px - hw) >> 4, x1 = (px + hw - 1) >> 4, y0 = (py - 4) >> 4, y1 = (py + 3) >> 4;
    if (px - hw < 0 || py - 4 < 0) return 0;
    for (int cy = y0; cy <= y1; cy++)
        for (int cx = x0; cx <= x1; cx++)
            if (cell_solid(cx, cy)) return 0;
    return 1;
}

int find_floor_near(int *cx, int *cy) {
    for (int r = 0; r < 12; r++)
        for (int dy = -r; dy <= r; dy++)
            for (int dx = -r; dx <= r; dx++) {
                int x = *cx + dx, y = *cy + dy;
                if (x > 0 && y > 0 && x < cmap_w - 1 && y < cmap_h - 1 && !cell_solid(x, y)) { *cx = x; *cy = y; return 1; }
            }
    return 0;
}

void gen_town(void) {
    for (int y = 0; y < TOWN_H; y++)
        for (int x = 0; x < TOWN_W; x++) {
            int m;
            switch (TOWN_ROWS[y][x]) {
            case 'T': m = MT_TREE; break;       case ';': m = MT_GRASS1; break;
            case 'R': m = MT_ROOF; break;       case 'H': m = MT_HOUSE; break;
            case 'W': m = MT_WINDOW; break;     case 'D': m = MT_DOOR; break;
            case '.': m = MT_PATH; break;       case 'C': m = MT_COBBLE; break;
            case 'w': m = MT_WATER; break;      case 'f': m = MT_FENCE; break;
            case 'M': m = MT_MINE; break;       case 'B': m = MT_BRAZIER; break;
            case 'S': m = MT_WAYSTONE; break;   default: m = MT_GRASS0; break;
            }
            tmap[y * TOWN_W + x] = m;
        }
}

typedef struct { u8 x, y, w, h; } Room;
static Room rooms[16];
static int nrooms;

static void carve(int x, int y) { if (x > 0 && y > 0 && x < MAP_W - 1 && y < MAP_H - 1) dmap[y * MAP_W + x] = MT_FLOOR0; }

static void corridor(int x0, int y0, int x1, int y1) {
    int x = x0, y = y0, horiz_first = rnd() & 1;
    if (horiz_first) {
        while (x != x1) { carve(x, y); carve(x, y + 1); x += x1 > x ? 1 : -1; }
        while (y != y1) { carve(x, y); carve(x + 1, y); y += y1 > y ? 1 : -1; }
    } else {
        while (y != y1) { carve(x, y); carve(x + 1, y); y += y1 > y ? 1 : -1; }
        while (x != x1) { carve(x, y); carve(x, y + 1); x += x1 > x ? 1 : -1; }
    }
    carve(x, y); carve(x + 1, y); carve(x, y + 1); carve(x + 1, y + 1);
}

static u8 lava_blocks;
static void bfs_from(int sx, int sy) {
    static u16 q[MAP_W * MAP_H] EWRAM;
    memset(dist, 255, sizeof(dist));  // 0xFFFF = unreached
    int h = 0, t = 0;
    dist[sy * MAP_W + sx] = 0; q[t++] = sy * MAP_W + sx;
    while (h < t) {
        int c = q[h++], cx = c % MAP_W, cy = c / MAP_W; u16 d = dist[c];
        static const s8 D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        for (int i = 0; i < 4; i++) {
            int nx = cx + D[i][0], ny = cy + D[i][1];
            if (nx < 0 || ny < 0 || nx >= MAP_W || ny >= MAP_H) continue;
            int n = ny * MAP_W + nx;
            if (dist[n] != 0xFFFF || SOLID[dmap[n]] || (lava_blocks && dmap[n] == MT_LAVA)) continue;
            dist[n] = d + 1; q[t++] = n;
        }
    }
}

static void bake_walls(void) {
    for (int y = 0; y < MAP_H; y++)
        for (int x = 0; x < MAP_W; x++) {
            u8 *c = &dmap[y * MAP_W + x];
            if (*c != MT_WALLTOP && *c != MT_CAVETOP) continue;
            if (y + 1 < MAP_H && !SOLID[dmap[(y + 1) * MAP_W + x]])
                *c = *c == MT_CAVETOP ? MT_CAVEFACE : ((x * 7 + y * 13 + floor_no) % 9 == 0) ? MT_WALLTORCH : MT_WALLFACE;
        }
}

static const u8 FLOOR_MONS[6][6] = {{0}, {MON_RAT, MON_MINER, MON_RAT, MON_MINER, MON_BAT, MON_RAT},
                                     {MON_RAT, MON_MINER, MON_IMP, MON_BAT, MON_LURKER, MON_RAT},
                                     {MON_MINER, MON_IMP, MON_CRAWLER, MON_SHAMAN, MON_LURKER, MON_SPITTER},
                                     {MON_IMP, MON_CRAWLER, MON_BRUTE, MON_SHAMAN, MON_SPITTER, MON_IMP}, {0}};
#define FLOOR_MON(f) FLOOR_MONS[f][rndr(0, 5)]

static void gen_boss_floor(void) {
    for (int i = 0; i < MAP_W * MAP_H; i++) dmap[i] = MT_WALLTOP;
    for (int y = 10; y < 30; y++) for (int x = 12; x < 36; x++) dmap[y * MAP_W + x] = MT_KILN;
    for (int y = 30; y < 38; y++) for (int x = 22; x < 26; x++) dmap[y * MAP_W + x] = MT_FLOOR0;
    entry_cx = 23; entry_cy = 36; dmap[36 * MAP_W + 23] = MT_ENTRY;
    stairs_cx = -1; stairs_cy = -1;
    bake_walls();
    cmap = dmap; cmap_w = MAP_W; cmap_h = MAP_H;
    spawn_monster(MON_WARDEN, 24, 15, MF_BOSS, TRAIT_NONE, 0);
}

static u8 is_cave_floor(int m) { return m == MT_CAVE0 || m == MT_CAVE1; }

static void cave_pack(int f, int cx, int cy, u8 flags, u8 trait, u8 pack, int n) {
    int type = FLOOR_MON(f);
    for (int k = 0, tries = 0; k < n && tries < 40; tries++) {
        int x = cx + rndr(-3, 3), y = cy + rndr(-3, 3);
        if (x <= 0 || y <= 0 || x >= MAP_W - 1 || y >= MAP_H - 1 || !is_cave_floor(dmap[y * MAP_W + x])) continue;
        u8 fl = flags; if (flags == MF_ELITE && k > 0) fl = MF_MINION;
        spawn_monster((k == 0 || flags) ? type : FLOOR_MON(f), x, y, fl, fl & MF_ELITE ? trait : 0, pack);
        k++;
    }
}

static int gen_caves(int f) {
    u16 *tmp = dist;
    for (int y = 0; y < MAP_H; y++)
        for (int x = 0; x < MAP_W; x++)
            dmap[y * MAP_W + x] = (x < 2 || y < 2 || x >= MAP_W - 2 || y >= MAP_H - 2 || rndr(0, 99) < 45) ? MT_CAVETOP : MT_CAVE0;
    for (int it = 0; it < 5; it++) {
        for (int y = 1; y < MAP_H - 1; y++)
            for (int x = 1; x < MAP_W - 1; x++) {
                int w = 0;
                for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) w += dmap[(y + dy) * MAP_W + x + dx] == MT_CAVETOP;
                tmp[y * MAP_W + x] = (w >= 5) ? MT_CAVETOP : MT_CAVE0;
            }
        for (int y = 1; y < MAP_H - 1; y++) for (int x = 1; x < MAP_W - 1; x++) dmap[y * MAP_W + x] = tmp[y * MAP_W + x];
    }
    // keep the largest connected cave
    static u8 label[MAP_W * MAP_H] EWRAM;
    memset(label, 0, sizeof(label));
    int best = 0, bestn = 0, sx = 0, sy = 0;
    for (int i = 0; i < MAP_W * MAP_H; i++) {
        if (dmap[i] != MT_CAVE0 || label[i]) continue;
        bfs_from(i % MAP_W, i / MAP_W);
        int n = 0; for (int j = 0; j < MAP_W * MAP_H; j++) if (dist[j] != 0xFFFF) { label[j] = 1; n++; }
        if (n > bestn) { bestn = n; best = i; }
    }
    if (bestn < 900) return 0;
    bfs_from(best % MAP_W, best / MAP_W);
    for (int i = 0; i < MAP_W * MAP_H; i++) if (dmap[i] == MT_CAVE0 && dist[i] == 0xFFFF) dmap[i] = MT_CAVETOP;
    // entry: a random open cell; stairs: the farthest cell from it
    for (;;) { int i = rndr(0, MAP_W * MAP_H - 1); if (dmap[i] == MT_CAVE0) { sx = i % MAP_W; sy = i / MAP_W; if (!SOLID[dmap[(sy + 1) * MAP_W + sx]]) break; } }
    entry_cx = sx; entry_cy = sy;
    bfs_from(sx, sy);
    int far = 0, fd = 0;
    for (int i = 0; i < MAP_W * MAP_H; i++) if (dist[i] != 0xFFFF && dist[i] > fd) { fd = dist[i]; far = i; }
    stairs_cx = far % MAP_W; stairs_cy = far / MAP_W;
    for (int i = 0; i < MAP_W * MAP_H; i++) if (dmap[i] == MT_CAVE0 && (rnd() & 7) == 0) dmap[i] = MT_CAVE1;
    // lava pools (walkable, but they burn); a pool that would cut the lava-free way to the stairs is undone
    static u16 base[MAP_W * MAP_H] EWRAM;
    memcpy(base, dist, sizeof(base));
    for (int k = 0; k < 6; k++) {
        int i = rndr(0, MAP_W * MAP_H - 1);
        if (!is_cave_floor(dmap[i]) || base[i] < 8 || abs((int)base[i] - fd) < 6) continue;
        int cx = i % MAP_W, cy = i / MAP_W, r = rndr(1, 2);
        u16 changed[25]; int nc = 0;
        for (int y = cy - r; y <= cy + r; y++) for (int x = cx - r; x <= cx + r; x++)
            if (x > 0 && y > 0 && x < MAP_W - 1 && y < MAP_H - 1 && is_cave_floor(dmap[y * MAP_W + x]) && (abs(x - cx) + abs(y - cy) <= r + 1) && nc < 25) {
                changed[nc++] = y * MAP_W + x; dmap[y * MAP_W + x] = MT_LAVA;
            }
        lava_blocks = 1; bfs_from(sx, sy); lava_blocks = 0;
        if (dist[stairs_cy * MAP_W + stairs_cx] == 0xFFFF) for (int j = 0; j < nc; j++) dmap[changed[j]] = MT_CAVE0;
    }
    memcpy(dist, base, sizeof(base));
    dmap[sy * MAP_W + sx] = MT_ENTRY;
    dmap[stairs_cy * MAP_W + stairs_cx] = MT_STAIRS;
    if (f == 4) for (int d = 0; d < 8; d++) {
        static const s8 DX[8] = {1, -1, 0, 0, 1, -1, 1, -1}, DY[8] = {0, 0, 1, -1, 1, 1, -1, -1};
        int x = sx + DX[d] * 2, y = sy + DY[d] * 2;
        if (is_cave_floor(dmap[y * MAP_W + x])) { dmap[y * MAP_W + x] = MT_WAYSTONE; break; }
    }
    bake_walls();
    cmap = dmap; cmap_w = MAP_W; cmap_h = MAP_H;
    // monster packs spread through the cave, an elite pack near the stairs
    int packs = 0;
    for (int tries = 0; tries < 400 && packs < 12; tries++) {
        int i = rndr(0, MAP_W * MAP_H - 1);
        if (!is_cave_floor(dmap[i]) || dist[i] < 10) continue;
        u8 fl = rndr(0, 99) < 22 ? MF_CHAMP : 0;
        cave_pack(f, i % MAP_W, i / MAP_W, fl, 0, packs + 1, rndr(2, 4) + 1);
        packs++;
    }
    for (int tries = 0; tries < 400; tries++) {
        int i = rndr(0, MAP_W * MAP_H - 1);
        if (!is_cave_floor(dmap[i]) || dist[i] * 5 < fd * 4) continue;
        cave_pack(f, i % MAP_W, i / MAP_W, MF_ELITE, rndr(1, TRAIT_COUNT - 1), 20, 4); break;
    }
    for (int k = 0, tries = 0; k < 3 && tries < 200; tries++) {
        int i = rndr(0, MAP_W * MAP_H - 1);
        if (!is_cave_floor(dmap[i]) || dist[i] < 12) continue;
        place_ground(G_CHEST, (i % MAP_W) * 16 + 8, (i / MAP_W) * 16 + 10, 0, 0); k++;
    }
    return 1;
}

void gen_floor(int f) {
    floor_no = f;
    actors_clear();
    memset(dseen, 0, sizeof(dseen));
    if (f >= 5) { gen_boss_floor(); return; }
    if (f == 3 || f == 4) { while (!gen_caves(f)) actors_clear(); return; }
    for (;;) {
        for (int i = 0; i < MAP_W * MAP_H; i++) dmap[i] = MT_WALLTOP;
        nrooms = 0;
        for (int tries = 0; tries < 300 && nrooms < 14; tries++) {
            int w = rndr(5, 11), h = rndr(4, 9);
            int x = rndr(2, MAP_W - w - 3), y = rndr(2, MAP_H - h - 3);
            int ok = 1;
            for (int i = 0; i < nrooms && ok; i++) {
                Room *r = &rooms[i];
                if (x < r->x + r->w + 2 && x + w + 2 > r->x && y < r->y + r->h + 2 && y + h + 2 > r->y) ok = 0;
            }
            if (!ok) continue;
            rooms[nrooms++] = (Room){x, y, w, h};
            for (int yy = y; yy < y + h; yy++) for (int xx = x; xx < x + w; xx++) carve(xx, yy);
        }
        for (int i = 1; i < nrooms; i++) {
            // connect to the nearest earlier room
            int best = 0, bd = 9999;
            for (int j = 0; j < i; j++) {
                int d = abs((rooms[i].x + rooms[i].w / 2) - (rooms[j].x + rooms[j].w / 2)) + abs((rooms[i].y + rooms[i].h / 2) - (rooms[j].y + rooms[j].h / 2));
                if (d < bd) { bd = d; best = j; }
            }
            corridor(rooms[i].x + rooms[i].w / 2, rooms[i].y + rooms[i].h / 2, rooms[best].x + rooms[best].w / 2, rooms[best].y + rooms[best].h / 2);
            if (i > 3 && (rnd() & 3) == 0) {  // occasional loop
                int j = rndr(0, i - 1);
                corridor(rooms[i].x + 1, rooms[i].y + 1, rooms[j].x + 1, rooms[j].y + 1);
            }
        }
        if (nrooms >= 5) break;
    }
    // decorate floor variants
    for (int i = 0; i < MAP_W * MAP_H; i++)
        if (dmap[i] == MT_FLOOR0) { int r = rnd() & 15; dmap[i] = r < 2 ? MT_FLOOR1 : r < 4 ? MT_FLOOR2 : MT_FLOOR0; }
    Room *s = &rooms[0];
    entry_cx = s->x + s->w / 2; entry_cy = s->y + s->h / 2;
    dmap[entry_cy * MAP_W + entry_cx] = MT_ENTRY;
    bfs_from(entry_cx, entry_cy);
    int far = 1, fd = -1;
    for (int i = 1; i < nrooms; i++) {
        int c = (rooms[i].y + rooms[i].h / 2) * MAP_W + rooms[i].x + rooms[i].w / 2;
        if (dist[c] != 0xFFFF && dist[c] > fd) { fd = dist[c]; far = i; }
    }
    stairs_cx = rooms[far].x + rooms[far].w / 2; stairs_cy = rooms[far].y + rooms[far].h / 2;
    dmap[stairs_cy * MAP_W + stairs_cx] = MT_STAIRS;
    for (int i = 1; i < nrooms; i++) {
        Room *r = &rooms[i];
        if (f == 2 && i % 3 == 0 && i != far && r->w >= 7 && r->h >= 6)
            for (int y = r->y + 2; y < r->y + r->h - 2; y++) for (int x = r->x + 2; x < r->x + r->w - 2; x++) dmap[y * MAP_W + x] = MT_POOL;
        if (f == 1 && (rnd() & 1)) dmap[(r->y + r->h - 1) * MAP_W + r->x + r->w - 1] = MT_BONES;
    }
    if (f == 2 || f == 4) {
        int wx = s->x + 1, wy = s->y + 1;
        if (wx == entry_cx && wy == entry_cy) wx++;
        dmap[wy * MAP_W + wx] = MT_WAYSTONE;
    }
    bake_walls();
    cmap = dmap; cmap_w = MAP_W; cmap_h = MAP_H;
    // monsters: one pack per room except the start room
    int elite_room = far;
    for (int i = 1; i < nrooms; i++) {
        Room *r = &rooms[i];
        int n = rndr(2, 4) + (f >= 3);
        u8 fl = 0; u8 trait = 0;
        if (i == elite_room) { fl = MF_ELITE; trait = rndr(1, TRAIT_COUNT - 1); n = 4; }
        else if (rndr(0, 99) < 22) fl = MF_CHAMP;
        int type = FLOOR_MON(f);
        for (int k = 0; k < n; k++) {
            int cx = rndr(r->x, r->x + r->w - 1), cy = rndr(r->y, r->y + r->h - 1);
            if (cell_solid(cx, cy) || (cx == stairs_cx && cy == stairs_cy)) continue;
            u8 flags = fl;
            if (fl == MF_ELITE && k > 0) flags = MF_MINION;
            int t = (k == 0 || fl) ? type : FLOOR_MON(f);
            spawn_monster(t, cx, cy, flags, flags & MF_ELITE ? trait : 0, i);
        }
    }
    // chests
    int nch = rndr(2, 3);
    for (int k = 0; k < nch; k++) {
        Room *r = &rooms[rndr(1, nrooms - 1)];
        int cx = r->x, cy = r->y;
        if (rnd() & 1) cx = r->x + r->w - 1;
        if (!cell_solid(cx, cy) && !(cx == stairs_cx && cy == stairs_cy)) place_ground(G_CHEST, cx * 16 + 8, cy * 16 + 10, 0, 0);
    }
}

void reveal_around(void) {
    if (cmap != dmap) return;
    int cx = FX_PX(pl.x) >> 4, cy = FX_PX(pl.y) >> 4;
    for (int y = cy - 5; y <= cy + 5; y++)
        for (int x = cx - 7; x <= cx + 7; x++)
            if (x >= 0 && y >= 0 && x < MAP_W && y < MAP_H) dseen[y * MAP_W + x] = 1;
}

void world_render(void) {
    int px = cam_x, py = cam_y;
    int mx0 = px >> 4, my0 = py >> 4;
    for (int my = my0; my <= my0 + 10; my++)
        for (int mx = mx0; mx <= mx0 + 15; mx++) {
            int m = mt_at(mx, my);
            const u16 *t = metatiles[m];
            int tx = (mx * 2) & 31, ty = (my * 2) & 31;
            bgbuf[ty * 32 + tx] = t[0]; bgbuf[ty * 32 + tx + 1] = t[1];
            bgbuf[(ty + 1) * 32 + tx] = t[2]; bgbuf[(ty + 1) * 32 + tx + 1] = t[3];
        }
}
void world_flush(void) {
    dma3_copy32((void *)SCREENBLOCK(28), bgbuf, 32 * 32 / 2);
    REG_BG0HOFS = cam_x & 511; REG_BG0VOFS = cam_y & 511;
}

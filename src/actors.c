// Actors: the hero, monsters, projectiles, ground items, combat and skills.
#include "common.h"
#include <string.h>
#include <stdlib.h>

Player pl;
Monster mons[MAX_MON] EWRAM;
Proj projs[MAX_PROJ] EWRAM;
Ground grounds[MAX_GROUND] EWRAM;
u16 oam_shadow[128 * 4] EWRAM;
u8 oam_count;
static s8 face_x = 0, face_y = 1;
static u8 trigger_armed;

typedef struct { s16 hp, dlo, dhi, speed, xp; u8 ranged, spr, big; } MonDef;
static const MonDef MDEF[MON_TYPES] = {
    {7, 1, 3, 280, 6, 0, SPR_RAT0, 0},
    {20, 3, 6, 140, 14, 0, SPR_MINER0, 0},
    {12, 2, 4, 205, 12, 1, SPR_IMP0, 0},
    {40, 4, 8, 128, 24, 0, SPR_CRAWLER0, 0},
    {2200, 10, 18, 150, 400, 0, SPR_WARDEN0, 1},
};
static const s8 COST[CLS_COUNT][NSKILL] = {{2, 3, 5, 0, 6, 6, 4, 6, 8}, {2, 5, 8, 0, 6, 4, 5, 6, 12}, {1, 4, 8, 4, 5, 8, 0, 0, 5}};

static int isqrt(int v) { int r = 0, b = 1 << 14; while (b > v) b >>= 2; while (b) { if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; } return r; }
static int dist_px(s32 ax, s32 ay, s32 bx, s32 by) { int dx = FX_PX(ax - bx), dy = FX_PX(ay - by); return isqrt(dx * dx + dy * dy); }

void actors_clear(void) {
    memset(mons, 0, sizeof(mons)); memset(projs, 0, sizeof(projs)); memset(grounds, 0, sizeof(grounds));
}

void spawn_monster(int type, int cx, int cy, u8 flags, u8 trait, u8 pack) {
    for (int i = 0; i < MAX_MON; i++) {
        Monster *m = &mons[i];
        if (m->flags & MF_ALIVE) continue;
        memset(m, 0, sizeof(*m));
        const MonDef *d = &MDEF[type];
        int f = floor_no < 1 ? 1 : floor_no;
        int hpm = 100 + 45 * (f - 1), dm = 100 + 30 * (f - 1), xm = 100 + 60 * (f - 1);
        if (type == MON_WARDEN) { hpm = 100; dm = 100; xm = 100; }
        if (flags & MF_CHAMP) { hpm = hpm * 5 / 2; dm = dm * 13 / 10; xm *= 3; }
        if (flags & MF_ELITE) { hpm *= 4; dm = dm * 3 / 2; xm *= 6; }
        if (flags & MF_MINION) { hpm = hpm * 3 / 2; xm = xm * 3 / 2; }
        m->type = type; m->flags = flags | MF_ALIVE; m->trait = trait; m->pack = pack;
        m->hpmax = m->hp = d->hp * hpm / 100;
        m->dlo = d->dlo * dm / 100; m->dhi = d->dhi * dm / 100; if (m->dhi < m->dlo) m->dhi = m->dlo;
        m->xp = d->xp * xm / 100;
        m->x = TO_FX(cx * 16 + 8); m->y = TO_FX(cy * 16 + 12);
        m->cd = rndr(0, 60);
        if (type == MON_WARDEN) m->flags |= MF_AWAKE;
        return;
    }
}

int count_alive(void) { int n = 0; for (int i = 0; i < MAX_MON; i++) if (mons[i].flags & MF_ALIVE) n++; return n; }

void place_ground(int kind, s16 x, s16 y, u16 amount, const Item *it) {
    for (int i = 0; i < MAX_GROUND; i++) {
        Ground *g = &grounds[i];
        if (g->alive) continue;
        memset(g, 0, sizeof(*g));
        g->kind = kind; g->alive = 1; g->amount = amount;
        int cx = x >> 4, cy = y >> 4;
        if (cell_solid(cx, cy) && find_floor_near(&cx, &cy)) { x = cx * 16 + 8; y = cy * 16 + 10; }
        g->x = x; g->y = y;
        if (it) g->it = *it; else g->it.base = 0xFF;
        return;
    }
    // full: drop the oldest common item or gold to make room
    for (int i = 0; i < MAX_GROUND; i++)
        if (grounds[i].kind != G_CHEST && grounds[i].kind != G_PORTAL && (grounds[i].kind != G_ITEM || grounds[i].it.rarity == RAR_COMMON)) {
            grounds[i].alive = 0; place_ground(kind, x, y, amount, it); return;
        }
}

void drop_loot(s16 x, s16 y, int mlvl, int quality) {
    int rolls = quality == 4 ? 3 : quality == 3 ? 2 : 1;
    for (int r = 0; r < rolls; r++) {
        int rar = item_roll_rarity(quality, pl.mf_pct);
        if (rar >= 0) {
            Item it; item_roll(&it, mlvl, rar);
            place_ground(G_ITEM, x + rndr(-8, 8), y + rndr(-6, 6), 0, &it);
            hooks.drops[rar]++;
            if (rar >= RAR_RARE) msg(rar == RAR_RELIC ? "A RELIC FALLS!" : "A RARE ITEM DROPS", rar == RAR_RELIC ? 12 : 13);
        }
    }
    int p = rndr(0, 99);
    if (p < (quality ? 45 : 30)) { place_ground(G_GOLD, x + rndr(-6, 6), y + rndr(-4, 4), rndr(3, 8) * mlvl * (100 + pl.gold_pct) / 100, 0); hooks.gold_drops++; }
    p = rndr(0, 999);
    int pot = quality ? 250 : 90;
    if (p < pot) place_ground((rnd() % 100) < (pl.cls == CLS_ASHCALLER ? 45 : 30) ? G_MANAPOT : G_LIFEPOT, x + rndr(-6, 6), y + rndr(-4, 4), 1, 0);
    else if (p < pot + (quality ? 40 : 12)) place_ground(G_SHARD, x + rndr(-6, 6), y + rndr(-4, 4), 1, 0);
}

void player_reset_at(int cx, int cy) {
    pl.x = TO_FX(cx * 16 + 8); pl.y = TO_FX(cy * 16 + 12);
    trigger_armed = 0;
    pl.atk_anim = 0; pl.invuln = 60;
}

static void hurt_player(int dmg, int fire) {
    if (pl.invuln > 0 || mode != MODE_DUNGEON) return;
    if (rndr(0, 99) < pl.dodge) return;
    if (fire) dmg = dmg * (100 - pl.fireres) / 100;
    dmg = dmg * 100 / (100 + pl.armor * 2);
    dmg -= pl.warding;
    if (pl.bulwark) dmg /= 2;
    if (dmg < 1) dmg = 1;
    if (pl.ward > 0) { int a = pl.ward < dmg ? pl.ward : dmg; pl.ward -= a; dmg -= a; }
    pl.hp -= dmg; pl.invuln = 12;
    hooks.damage_taken_hits++;
    sfx(SFX_HIT);
    if (pl.hp <= 0) { pl.hp = 0; player_died(); }
}

static void spawn_proj(int type, int owner, s32 x, s32 y, int dx, int dy, int speed, int lo, int hi, int life, int radius, int pierce) {
    for (int i = 0; i < MAX_PROJ; i++) {
        Proj *p = &projs[i];
        if (p->alive) continue;
        int len = isqrt(dx * dx + dy * dy); if (len == 0) { dx = 0; dy = 1; len = 1; }
        p->x = x; p->y = y; p->vx = dx * speed / len; p->vy = dy * speed / len;
        p->type = type; p->owner = owner; p->dlo = lo; p->dhi = hi; p->life = life; p->radius = radius; p->alive = 1; p->pierce = pierce; p->cd = 0; p->hitmask = 0;
        return;
    }
}

static void monster_die(Monster *m) {
    m->flags &= ~MF_ALIVE;
    hooks.kills++;
    if (pl.lifekill) { pl.hp += pl.lifekill; if (pl.hp > pl.hpmax) pl.hp = pl.hpmax; }
    if (pl.manakill) { pl.mp += pl.manakill; if (pl.mp > pl.mpmax) pl.mp = pl.mpmax; }
    give_xp(m->xp);
    int x = FX_PX(m->x), y = FX_PX(m->y);
    int q = (m->flags & MF_BOSS) ? 4 : (m->flags & MF_ELITE) ? 2 : (m->flags & MF_CHAMP) ? 1 : 0;
    drop_loot(x, y, floor_no + (q >= 2), q);
    if (m->type == MON_CRAWLER) {
        for (int k = 0; k < 2; k++) spawn_monster(MON_RAT, (x >> 4), (y >> 4), MF_AWAKE, 0, m->pack);
    }
    if (m->flags & MF_BOSS) {
        hooks.boss_kills++; act_clear = 1; hooks.act_clears++;
        msg("THE KILN WARDEN FALLS!", 12);
        for (int i = 0; i < MAX_MON; i++) mons[i].flags &= ~MF_ALIVE;
        place_ground(G_PORTAL, x, y + 20, 0, 0);
    }
}

static void hit_monster(Monster *m, int dmg, int melee) {
    if (!(m->flags & MF_ALIVE)) return;
    if (m->trait == TRAIT_HARDENED) dmg = (dmg + 1) / 2;
    if (dmg < 1) dmg = 1;
    m->hp -= dmg; m->hitflash = 8; m->flags |= MF_AWAKE;
    hooks.dmg_dealt += dmg;
    if (melee && pl.leech) { pl.hp += pl.leech; if (pl.hp > pl.hpmax) pl.hp = pl.hpmax; }
    if (melee && pl.stunpct && !(m->flags & MF_BOSS) && rndr(0, 99) < pl.stunpct) m->stun = 30;
    if (melee && m->trait == TRAIT_THORNED) hurt_player(dmg * 3 / 10 + 1, 0);
    if (m->hp <= 0) monster_die(m);
}

static int roll_player_dmg(int pct) {
    int d = rndr(pl.dlo, pl.dhi) * pl.dmg_pct / 100;
    d = d * pct / 100;
    if (pl.ambush) d = d * 3 / 2;
    if (pl.crit && rndr(0, 99) < pl.crit) { d *= 2; hooks.crits++; }
    if (pl.firedmg_hi) d += rndr(pl.firedmg_lo, pl.firedmg_hi);
    return d;
}

static s32 body_y(const Monster *m) { return m->y - TO_FX(MDEF[m->type].big ? 14 : 6); }
static int msize(const Monster *m) { return MDEF[m->type].big ? 13 : 6; }

// melee hits in a cone; returns number hit
static int melee_cone(int range, int cos_min_256, int pct, int stun, int knock, int maxhits) {
    int hits = 0;
    s32 pyb = pl.y - TO_FX(6);
    for (int i = 0; i < MAX_MON && hits < maxhits; i++) {
        Monster *m = &mons[i];
        if (!(m->flags & MF_ALIVE)) continue;
        int dx = FX_PX(m->x - pl.x), dy = FX_PX(body_y(m) - pyb);
        int d = isqrt(dx * dx + dy * dy);
        if (d > range + msize(m)) continue;
        if (d > 6 && cos_min_256 > -256) {
            int fl = isqrt(face_x * face_x + face_y * face_y);
            int dot = (dx * face_x + dy * face_y) * 256 / (d * fl);
            if (dot < cos_min_256) continue;
        }
        hit_monster(m, roll_player_dmg(pct), 1);
        if (stun) m->stun = stun;
        if (knock && (m->flags & MF_ALIVE) && !(m->flags & MF_BOSS) && d) {
            s32 nx = m->x + TO_FX(dx * knock / d), ny = m->y + TO_FX(dy * knock / d);
            if (box_free(nx, ny, 5)) { m->x = nx; m->y = ny; }
        }
        hits++;
    }
    return hits;
}

static Monster *nearest_target(int range, int cone) {
    Monster *best = 0; int bd = range + 1;
    for (int i = 0; i < MAX_MON; i++) {
        Monster *m = &mons[i];
        if (!(m->flags & MF_ALIVE)) continue;
        int dx = FX_PX(m->x - pl.x), dy = FX_PX(body_y(m) - (pl.y - TO_FX(6)));
        int d = isqrt(dx * dx + dy * dy);
        if (d >= bd) continue;
        if (cone && d > 8) {
            int fl = isqrt(face_x * face_x + face_y * face_y);
            if ((dx * face_x + dy * face_y) * 256 / (d * fl) < 128) continue;
        }
        bd = d; best = m;
    }
    return best;
}

static void face_toward(Monster *m) {
    int dx = FX_PX(m->x - pl.x), dy = FX_PX(body_y(m) - (pl.y - TO_FX(6)));
    int ax = abs(dx), ay = abs(dy);
    face_x = (ax * 2 > ay) ? (dx > 0 ? 1 : -1) : 0;
    face_y = (ay * 2 > ax) ? (dy > 0 ? 1 : -1) : 0;
    if (ax > ay) pl.dir = dx > 0 ? DIR_RIGHT : DIR_LEFT; else pl.dir = dy > 0 ? DIR_DOWN : DIR_UP;
}

static int atk_cooldown(int base) { int c = base * 100 / (100 + pl.atkspd); return c < 8 ? 8 : c; }

static void shoot_at(int type, int speed, int lo, int hi, int life, int radius, int pierce) {
    Monster *t = nearest_target(140, 1);
    if (!t) t = nearest_target(80, 0);
    int dx = face_x * 64, dy = face_y * 64;
    if (t) { face_toward(t); dx = FX_PX(t->x - pl.x); dy = FX_PX(body_y(t) - (pl.y - TO_FX(6))); }
    spawn_proj(type, 0, pl.x, pl.y - TO_FX(6), dx, dy, speed, lo, hi, life, radius, pierce);
}

static void blink(int dist) {
    int moved = 0;
    for (int k = 0; k < dist; k += 4) {
        s32 nx = pl.x + TO_FX(face_x * 4), ny = pl.y + TO_FX(face_y * 4);
        if (!box_free(nx, ny, 5)) break;
        pl.x = nx; pl.y = ny; moved = 1;
    }
    if (moved) { pl.invuln = 20; pl.step_cd = 45; }
}

static s32 target_x, target_y;
static void pick_point(int range, int ahead) {
    Monster *t = nearest_target(range, 0);
    target_x = pl.x + TO_FX(face_x * ahead); target_y = pl.y + TO_FX(face_y * ahead);
    if (t) { target_x = t->x; target_y = body_y(t); face_toward(t); }
}

static int traps_alive(void) { int n = 0; for (int i = 0; i < MAX_PROJ; i++) if (projs[i].alive && projs[i].type >= 7 && projs[i].type <= 9) n++; return n; }

static void use_skill(int s) {
    if (s < 0 || s >= NSKILL || pl.skill[s] == 0 || skill_is_passive(s)) return;
    int pts = skill_level(s);
    int cost = COST[pl.cls][s] + pl.skill[s] / 2;
    if (pl.mp < cost) { msg("NOT ENOUGH MANA", 14); return; }
    int sp = pl.spell_pct;
    s32 py6 = pl.y - TO_FX(6);
    if (pl.cls == CLS_VANGUARD) {
        if (s == 0) { Monster *t = nearest_target(30, 0); if (t) face_toward(t); melee_cone(26, -40, 120 + 20 * pts, 0, 4, 8); pl.atk_cd = atk_cooldown(26); }
        else if (s == 1) { Monster *t = nearest_target(30, 0); if (!t) return; face_toward(t); melee_cone(22, 140, 100 + 15 * pts, 50 + 10 * pts, 18, 1); pl.atk_cd = atk_cooldown(28); }
        else if (s == 2) { melee_cone(30, -256, 90 + 15 * pts, 0, 6, 12); pl.atk_cd = atk_cooldown(34); }
        else if (s == 4) { if (pl.rally) return; pl.rally = 600; player_recalc(); }
        else if (s == 5) { if (pl.bulwark) return; pl.bulwark = 180 + 60 * pts; }
        else if (s == 6) {  // Charge: dash to a target and strike
            Monster *t = nearest_target(96, 0); if (!t) return; face_toward(t);
            for (int k = 0; k < 24; k++) {
                int dx = FX_PX(t->x - pl.x), dy = FX_PX(t->y - pl.y), d = isqrt(dx * dx + dy * dy);
                if (d < 14 || !d) break;
                s32 nx = pl.x + TO_FX(dx * 4 / d), ny = pl.y + TO_FX(dy * 4 / d);
                if (!box_free(nx, ny, 5)) break;
                pl.x = nx; pl.y = ny;
            }
            melee_cone(24, 0, 140 + 20 * pts, 20, 10, 2); pl.invuln = 10; pl.atk_cd = atk_cooldown(30);
        } else if (s == 7) { melee_cone(38, -256, 60 + 15 * pts, 40 + 10 * pts, 8, 12); pl.atk_cd = atk_cooldown(40); }
        else if (s == 8) {  // Earthsplitter: a rolling shockwave
            pick_point(120, 64);
            int lo = roll_player_dmg(150 + 25 * pts);
            spawn_proj(11, 0, pl.x, py6, FX_PX(target_x - pl.x), FX_PX(target_y - py6), 3 << 8, lo * 3 / 4, lo, 40, 8, 0);
            pl.atk_cd = atk_cooldown(36);
        }
    } else if (pl.cls == CLS_ASHCALLER) {
        if (s == 0) { shoot_at(1, 3 << 8, (5 + 3 * (pts - 1)) * sp / 100, (9 + 3 * (pts - 1)) * sp / 100, 60, 4, 0); pl.atk_cd = atk_cooldown(24); }
        else if (s == 1) {
            Monster *t = nearest_target(90, 1); if (t) face_toward(t);
            static const s16 C[5] = {196, 241, 256, 241, 196}, S[5] = {-165, -88, 0, 88, 165};
            for (int k = 0; k < 5; k++) {
                int dx = (face_x * C[k] - face_y * S[k]), dy = (face_x * S[k] + face_y * C[k]);
                spawn_proj(2, 0, pl.x, py6, dx, dy, 3 << 8, (4 + 2 * (pts - 1)) * sp / 100, (7 + 2 * (pts - 1)) * sp / 100, 24, 6, 1);
            }
            pl.atk_cd = atk_cooldown(34);
        } else if (s == 2) {
            pick_point(120, 56);
            spawn_proj(4, 0, target_x, target_y, 0, 1, 0, (20 + 8 * (pts - 1)) * sp / 100, (30 + 8 * (pts - 1)) * sp / 100, 40, 28, 1);
            pl.atk_cd = atk_cooldown(30);
        } else if (s == 4) { pl.ward = 15 + 10 * pts; }
        else if (s == 5) { if (pl.step_cd) return; blink(48 + 8 * pts); }
        else if (s == 6) {  // Fire Ring
            static const s8 RX[8] = {2, 1, 0, -1, -2, -1, 0, 1}, RY[8] = {0, 1, 2, 1, 0, -1, -2, -1};
            for (int k = 0; k < 8; k++) spawn_proj(2, 0, pl.x, py6, RX[k] * 8, RY[k] * 8, 3 << 8, (5 + 2 * (pts - 1)) * sp / 100, (8 + 2 * (pts - 1)) * sp / 100, 22, 6, 1);
            pl.atk_cd = atk_cooldown(36);
        } else if (s == 7) {  // Living Flame: seeking bolts
            for (int k = 0; k < 3; k++) spawn_proj(10, 0, pl.x, py6, face_x * 8 + (k - 1) * 6, face_y * 8 + (k - 1) * 6, 2 << 8, (6 + 3 * (pts - 1)) * sp / 100, (10 + 3 * (pts - 1)) * sp / 100, 90, 5, 0);
            pl.atk_cd = atk_cooldown(34);
        } else if (s == 8) {  // Firestorm: meteors around the target
            pick_point(130, 64);
            for (int k = 0; k < 5; k++)
                spawn_proj(4, 0, target_x + TO_FX(rndr(-26, 26)), target_y + TO_FX(rndr(-20, 20)), 0, 1, 0, (12 + 5 * (pts - 1)) * sp / 100, (18 + 5 * (pts - 1)) * sp / 100, 30 + 10 * k, 22, 1);
            pl.atk_cd = atk_cooldown(44);
        }
    } else {
        if (s == 0) { int d = roll_player_dmg(130 + 15 * pts); shoot_at(12, 5 << 8, d * 4 / 5, d, 40, 4, 0); pl.atk_cd = atk_cooldown(14); }
        else if (s == 1) {  // Split Arrow
            Monster *t = nearest_target(120, 1); if (t) face_toward(t);
            static const s16 C[3] = {247, 256, 247}, S[3] = {-66, 0, 66};
            int fx = face_x, fy = face_y;
            if (t) { fx = FX_PX(t->x - pl.x); fy = FX_PX(body_y(t) - py6); int l = isqrt(fx * fx + fy * fy); if (l) { fx = fx * 8 / l; fy = fy * 8 / l; } }
            for (int k = 0; k < 3; k++) { int d = roll_player_dmg(90 + 15 * pts); spawn_proj(12, 0, pl.x, py6, (fx * C[k] - fy * S[k]) / 32, (fx * S[k] + fy * C[k]) / 32, 5 << 8, d * 4 / 5, d, 40, 4, 0); }
            pl.atk_cd = atk_cooldown(26);
        } else if (s == 2) {  // Rain of Arrows
            pick_point(140, 64);
            for (int k = 0; k < 6; k++) { int d = roll_player_dmg(70 + 12 * pts); spawn_proj(13, 0, target_x + TO_FX(rndr(-24, 24)), target_y + TO_FX(rndr(-18, 18)), 0, 1, 0, d * 4 / 5, d, 20 + 8 * k, 18, 1); }
            pl.atk_cd = atk_cooldown(40);
        } else if (s >= 3 && s <= 5) {  // traps
            if (traps_alive() >= 3) { msg("ONLY 3 TRAPS AT ONCE", 11); return; }
            int d = roll_player_dmg(s == 3 ? 60 + 15 * pts : s == 5 ? 150 + 30 * pts : 20);
            if (s == 3) spawn_proj(7, 0, pl.x, pl.y, 0, 1, 0, d * 4 / 5, d, 255, 22, 3 + pts / 2);
            else if (s == 4) spawn_proj(8, 0, pl.x, pl.y, 0, 1, 0, 90 + 20 * pts, 90 + 20 * pts, 255, 26, 1);
            else spawn_proj(9, 0, pl.x, pl.y, 0, 1, 0, d * 4 / 5, d, 255, 30, 1);
            pl.atk_cd = atk_cooldown(20);
        } else if (s == 8) { if (pl.step_cd) return; blink(48 + 8 * pts); pl.ambush = 180; }
    }
    pl.mp -= cost; pl.atk_anim = 12;
    if (hooks.skill_casts[s] < 255) hooks.skill_casts[s]++;
    sfx(SFX_CAST);
}

static int dungeon_portal(void) {
    if (!dungeon_live) return 0;
    for (int i = 0; i < MAX_GROUND; i++) if (grounds[i].alive && grounds[i].kind == G_PORTAL) return 1;
    return 0;
}
#define TOWN_PORTAL_X (16 * 16 + 8)
#define TOWN_PORTAL_Y (9 * 16 + 12)

static void pickup_check(void) {
    int px = FX_PX(pl.x), py = FX_PX(pl.y);
    if (mode == MODE_TOWN) {
        if (dungeon_portal() && abs(px - TOWN_PORTAL_X) < 10 && abs(py - TOWN_PORTAL_Y) < 10 && trigger_armed) {
            hooks.portal_uses++; trigger_armed = 0; enter_floor(portal_floor, 1);
        }
        return;
    }
    for (int i = 0; i < MAX_GROUND; i++) {
        Ground *g = &grounds[i];
        if (!g->alive) continue;
        if (abs(g->x - px) > 10 || abs(g->y - py) > 10) continue;
        switch (g->kind) {
        case G_GOLD: pl.gold += g->amount; g->alive = 0; sfx(SFX_PICK); break;
        case G_LIFEPOT: if (pl.lifepots < 6) { pl.lifepots++; g->alive = 0; sfx(SFX_PICK); } break;
        case G_MANAPOT: if (pl.manapots < 6) { pl.manapots++; g->alive = 0; sfx(SFX_PICK); } break;
        case G_SHARD: if (pl.shards < 9) { pl.shards++; g->alive = 0; sfx(SFX_PICK); } break;
        case G_CHEST: {
            g->alive = 0; hooks.chests_opened++;
            drop_loot(g->x, g->y + 8, floor_no, 3);
            place_ground(G_GOLD, g->x + 6, g->y + 8, rndr(10, 25) * floor_no, 0);
            sfx(SFX_PICK); break; }
        case G_PORTAL:
            if (trigger_armed) {
                hooks.portal_uses++;
                if (act_clear && mode == MODE_DUNGEON && floor_no == 5) { mode = MODE_VICTORY; save_game(); }
                else if (mode == MODE_DUNGEON) enter_town(1);
                else enter_floor(portal_floor, 1);
                return;
            }
            break;
        case G_ITEM:
            if (g->it.rarity == RAR_COMMON && !(keys_hit & KEY_A)) break;
            for (int b = 0; b < BAG_SIZE; b++)
                if (pl.bag[b].base == 0xFF) {
                    pl.bag[b] = g->it; g->alive = 0; sfx(SFX_PICK);
                    char n[32]; item_name(&g->it, n); msg(n, g->it.rarity == RAR_COMMON ? 15 : 15 - g->it.rarity);
                    break;
                }
            if (g->alive && (keys_hit & KEY_A)) msg("BAG IS FULL", 11);
            break;
        }
    }
}

static void check_triggers(void) {
    int cx = FX_PX(pl.x) >> 4, cy = FX_PX(pl.y) >> 4;
    int m = mt_at(cx, cy);
    int on = (m == MT_STAIRS || m == MT_MINE || m == MT_WAYSTONE || (m == MT_ENTRY && floor_no == 1 && mode == MODE_DUNGEON));
    // portal is a ground object: count being near it as "on" for arming
    if (mode == MODE_TOWN && dungeon_portal() && abs(FX_PX(pl.x) - TOWN_PORTAL_X) < 14 && abs(FX_PX(pl.y) - TOWN_PORTAL_Y) < 14) on = 1;
    if (mode == MODE_DUNGEON) for (int i = 0; i < MAX_GROUND; i++)
        if (grounds[i].alive && grounds[i].kind == G_PORTAL && abs(grounds[i].x - FX_PX(pl.x)) < 12 && abs(grounds[i].y - FX_PX(pl.y)) < 12) on = 1;
    if (!on) { trigger_armed = 1; return; }
    if (!trigger_armed) return;
    if (m == MT_STAIRS && mode == MODE_DUNGEON) { trigger_armed = 0; sfx(SFX_STAIRS); enter_floor(floor_no + 1, 0); }
    else if (m == MT_MINE && mode == MODE_TOWN) { trigger_armed = 0; sfx(SFX_STAIRS); enter_floor(1, 1); }
    else if (m == MT_ENTRY && mode == MODE_DUNGEON) { trigger_armed = 0; enter_town(0); }
    else if (m == MT_WAYSTONE) {
        trigger_armed = 0;
        if (mode == MODE_DUNGEON && !(waystones & (1 << floor_no))) { waystones |= 1 << floor_no; msg("WAYSTONE AWAKENED", 14); save_game(); }
        else menu_open(MENU_WAYSTONE);
    }
}

static void talk_npc(void) {
    if (mode != MODE_TOWN) return;
    static const s8 NPC[3][3] = {{6, 5, MENU_HEALER}, {23, 5, MENU_SHOP}, {7, 13, MENU_STASH}};
    int px = FX_PX(pl.x), py = FX_PX(pl.y);
    for (int i = 0; i < 3; i++) {
        int nx = NPC[i][0] * 16 + 8, ny = NPC[i][1] * 16 + 12;
        if (abs(nx - px) < 22 && abs(ny - py) < 22) { menu_open(NPC[i][2]); return; }
    }
}

void player_update(void) {
    if (pl.invuln) pl.invuln--;
    if (pl.atk_cd) pl.atk_cd--;
    if (pl.atk_anim) pl.atk_anim--;
    if (pl.step_cd) pl.step_cd--;
    if (pl.bulwark) pl.bulwark--;
    if (pl.ambush) pl.ambush--;
    if (mode == MODE_DUNGEON && mt_at(FX_PX(pl.x) >> 4, FX_PX(pl.y) >> 4) == MT_LAVA && (frame % 20) == 0) { int inv = pl.invuln; pl.invuln = 0; hurt_player(2 + floor_no, 1); if (pl.invuln < inv) pl.invuln = inv; }
    if (pl.rally) { pl.rally--; if (!pl.rally) player_recalc(); }
    // regeneration
    int hreg = pl.mending * 2 + (pl.rally ? 2 * skill_level(4) : 0);
    if (mode == MODE_TOWN) hreg += 20;
    pl.hregen_acc += hreg;
    while (pl.hregen_acc >= 120) { pl.hregen_acc -= 120; if (pl.hp < pl.hpmax) pl.hp++; }
    pl.mregen_acc += 3 + pl.will / 4 + pl.focus * 3;
    while (pl.mregen_acc >= 60) { pl.mregen_acc -= 60; if (pl.mp < pl.mpmax) pl.mp++; }
    if (pl.potion_heal > 0) { int h = pl.hpmax / 30 + 1; pl.hp += h; pl.potion_heal -= h; if (pl.hp > pl.hpmax) { pl.hp = pl.hpmax; pl.potion_heal = 0; } }
    if (pl.potion_mana > 0) { int h = pl.mpmax / 20 + 1; pl.mp += h; pl.potion_mana -= h; if (pl.mp > pl.mpmax) { pl.mp = pl.mpmax; pl.potion_mana = 0; } }
    // input
    if (keys_hit & KEY_START) { menu_open(MENU_BAG); return; }
    if (keys_hit & KEY_SELECT) { if (mode == MODE_DUNGEON) menu_open(MENU_MAP); return; }
    int mx = 0, my = 0;
    if (keys_now & KEY_LEFT) mx = -1; else if (keys_now & KEY_RIGHT) mx = 1;
    if (keys_now & KEY_UP) my = -1; else if (keys_now & KEY_DOWN) my = 1;
    pl.moving = (mx || my) && pl.atk_anim < 6;
    if (mx || my) {
        face_x = mx; face_y = my;
        if (mx) pl.dir = mx > 0 ? DIR_RIGHT : DIR_LEFT; else pl.dir = my > 0 ? DIR_DOWN : DIR_UP;
    }
    if (pl.moving) {
        int sp = 380 * (100 + pl.movespd) / 100;  // about 1.5 px per frame
        if (mx && my) sp = sp * 181 / 256;
        s32 nx = pl.x + mx * sp, ny = pl.y + my * sp;
        if (box_free(nx, pl.y, 5)) pl.x = nx;
        if (box_free(pl.x, ny, 5)) pl.y = ny;
    }
    if (keys_hit & KEY_L) {
        if (pl.hp < pl.hpmax && pl.lifepots) { pl.lifepots--; pl.potion_heal += pl.hpmax * 45 / 100; hooks.potions_used++; sfx(SFX_POTION); }
        else if (pl.mp < pl.mpmax && pl.manapots) { pl.manapots--; pl.potion_mana += pl.mpmax * 60 / 100; hooks.potions_used++; sfx(SFX_POTION); }
    }
    if (mode == MODE_TOWN) {
        if (keys_hit & KEY_A) talk_npc();
    } else if (pl.atk_cd == 0) {
        if (keys_now & KEY_A) {
            if (pl.cls == CLS_VANGUARD) {
                Monster *t = nearest_target(28, 0); if (t) face_toward(t);
                melee_cone(20, 90, 100, 0, 3, 3);
                pl.atk_cd = atk_cooldown(22); pl.atk_anim = 10;
            } else if (pl.cls == CLS_STALKER) {
                int d = roll_player_dmg(100);
                shoot_at(12, 5 << 8, d * 4 / 5, d, 40, 4, 0);
                pl.atk_cd = atk_cooldown(24); pl.atk_anim = 10;
            } else {
                shoot_at(0, 4 << 8, pl.dlo * pl.dmg_pct / 100, pl.dhi * pl.dmg_pct / 100 + pl.firedmg_hi, 40, 4, 0);
                pl.atk_cd = atk_cooldown(26); pl.atk_anim = 10;
            }
        } else if (keys_hit & KEY_B) use_skill(pl.skillB);
        else if (keys_hit & KEY_R) use_skill(pl.skillR);
    }
    pickup_check();
    if (mode == MODE_DUNGEON || mode == MODE_TOWN) check_triggers();
}

static void boss_ai(Monster *m, int dx, int dy, int d) {
    int phase = m->hp * 3 > m->hpmax * 2 ? 1 : m->hp * 5 > m->hpmax * 2 ? 2 : 3;
    hooks.boss_phase = phase;
    if (m->state == 2) {  // slam windup
        if (--m->timer <= 0) {
            if (d < 34) hurt_player(rndr(m->dlo, m->dhi), 0);
            for (int k = 0; k < 8; k++) ;
            m->state = 1; m->cd = phase == 3 ? 40 : 60;
        }
        return;
    }
    if (m->cd > 0) m->cd--;
    if (d < 30 && m->cd == 0) { m->state = 2; m->timer = 36; return; }
    m->timer++;
    if (phase >= 2 && (m->timer % (phase == 3 ? 180 : 240)) == 0) {
        static const s8 RX[8] = {1, 1, 0, -1, -1, -1, 0, 1}, RY[8] = {0, 1, 1, 1, 0, -1, -1, -1};
        for (int k = 0; k < 8; k++) spawn_proj(5, 1, m->x, body_y(m), RX[k] * 10, RY[k] * 10, 2 << 8, m->dlo / 2, m->dhi / 2, 90, 5, 0);
    }
    if (phase == 3 && (m->timer % 360) == 0) {
        int imps = 0; for (int i = 0; i < MAX_MON; i++) if ((mons[i].flags & MF_ALIVE) && mons[i].type == MON_IMP) imps++;
        if (imps < 4) { int cx = FX_PX(m->x) >> 4, cy = FX_PX(m->y) >> 4; spawn_monster(MON_IMP, cx - 2, cy, MF_AWAKE, 0, 0); spawn_monster(MON_IMP, cx + 2, cy, MF_AWAKE, 0, 0); }
    }
    int sp = MDEF[m->type].speed * (phase == 3 ? 13 : 10) / 10;
    if (d > 20) {
        s32 nx = m->x + dx * sp / (d ? d : 1), ny = m->y + dy * sp / (d ? d : 1);
        if (box_free(nx, m->y, 10)) m->x = nx;
        if (box_free(m->x, ny, 10)) m->y = ny;
    }
}

void monsters_update(void) {
    s32 pyb = pl.y - TO_FX(6);
    for (int i = 0; i < MAX_MON; i++) {
        Monster *m = &mons[i];
        if (!(m->flags & MF_ALIVE)) continue;
        if (m->hitflash) m->hitflash--;
        m->anim++;
        int dx = FX_PX(pl.x - m->x), dy = FX_PX(pyb - body_y(m));
        if (abs(dx) > 200 || abs(dy) > 150) continue;  // sleeping far away
        int d = isqrt(dx * dx + dy * dy);
        if (!(m->flags & MF_AWAKE)) {
            if (d < 96) {
                m->flags |= MF_AWAKE;
                for (int j = 0; j < MAX_MON; j++) if (mons[j].pack == m->pack && m->pack) mons[j].flags |= MF_AWAKE;
            } else continue;
        }
        if (mode != MODE_DUNGEON) continue;
        if (m->stun > 0) { m->stun--; continue; }
        if (m->flags & MF_BOSS) { boss_ai(m, dx, dy, d); continue; }
        const MonDef *def = &MDEF[m->type];
        int sp = def->speed;
        if (m->trait == TRAIT_SWIFT) sp = sp * 3 / 2;
        if (m->flags & MF_CHAMP) sp = sp * 11 / 10;
        if (m->cd > 0) m->cd--;
        if (m->state == 2) {  // melee windup
            if (--m->timer <= 0) {
                if (d < 18) { int dm = rndr(m->dlo, m->dhi); if (m->trait == TRAIT_BURNING) dm = dm * 3 / 2; hurt_player(dm, m->trait == TRAIT_BURNING); if (pl.thorns) hit_monster(m, pl.thorns, 0); }
                m->state = 0; m->cd = 40;
            }
            continue;
        }
        int want = 0;  // -1 back off, 1 approach
        if (def->ranged) {
            if (d < 48) want = -1; else if (d > 90) want = 1;
            if (m->cd == 0 && d < 130) {
                spawn_proj(3, 1, m->x, body_y(m), dx, dy, 2 << 8, m->dlo, m->dhi, 80, 4, 0);
                m->cd = 90 + rndr(0, 40);
            }
        } else {
            if (d < 14 && m->cd == 0) { m->state = 2; m->timer = m->type == MON_RAT ? 14 : 22; continue; }
            if (d >= 12) want = 1;
        }
        if (m->timer > 0 && m->state == 3) { m->timer--; dx = m->vx; dy = m->vy; want = 1; d = isqrt(dx * dx + dy * dy); if (!m->timer) m->state = 0; }
        if (want && d) {
            s32 nx = m->x + want * dx * sp / d, ny = m->y + want * dy * sp / d;
            int movedx = 0, movedy = 0;
            if (box_free(nx, m->y, 5)) { m->x = nx; movedx = 1; }
            if (box_free(m->x, ny, 5)) { m->y = ny; movedy = 1; }
            if (!movedx && !movedy && m->state != 3) { m->state = 3; m->timer = 24; m->vx = rndr(-10, 10); m->vy = rndr(-10, 10); }
        }
        // separation
        for (int j = i + 1; j < MAX_MON; j++) {
            Monster *o = &mons[j];
            if (!(o->flags & MF_ALIVE) || (o->flags & MF_BOSS)) continue;
            int ox = FX_PX(m->x - o->x), oy = FX_PX(m->y - o->y);
            if (abs(ox) < 9 && abs(oy) < 7) {
                s32 push = ox >= 0 ? 96 : -96;
                if (box_free(m->x + push, m->y, 5)) m->x += push;
                if (box_free(o->x - push, o->y, 5)) o->x -= push;
            }
        }
    }
}

static int area_hit(Proj *p, int radius, int stun) {
    int n = 0;
    for (int k = 0; k < MAX_MON; k++) {
        Monster *m = &mons[k];
        if (!(m->flags & MF_ALIVE)) continue;
        if (dist_px(m->x, body_y(m), p->x, p->y) < radius + msize(m)) {
            if (stun && !(m->flags & MF_BOSS)) m->stun = stun;
            else if (stun) m->stun = stun / 3;
            hit_monster(m, rndr(p->dlo, p->dhi), p->type >= 7);
            n++;
        }
    }
    return n;
}
static int monster_near(Proj *p, int radius) {
    for (int k = 0; k < MAX_MON; k++)
        if ((mons[k].flags & MF_ALIVE) && dist_px(mons[k].x, body_y(&mons[k]), p->x, p->y) < radius + msize(&mons[k])) return 1;
    return 0;
}

void projs_update(void) {
    for (int i = 0; i < MAX_PROJ; i++) {
        Proj *p = &projs[i];
        if (!p->alive) continue;
        p->x += p->vx; p->y += p->vy;
        int trap = p->type >= 7 && p->type <= 9;
        if (p->life && (!trap || (frame & 3) == 0)) p->life--;
        if (p->type == 6) { if (!p->life) p->alive = 0; continue; }
        if (p->type == 4 || p->type == 13) {  // meteor or arrow rain: strike when the timer ends
            if (!p->life) { area_hit(p, p->radius, 0); p->type = 6; p->life = 14; p->vx = p->vy = 0; }
            continue;
        }
        if (trap) {
            if (!p->life) { p->alive = 0; continue; }
            if (p->cd) { p->cd--; continue; }
            if (!monster_near(p, p->radius)) continue;
            hooks.trap_triggers++;
            if (p->type == 7) { area_hit(p, p->radius, 0); p->cd = 30; if (--p->pierce == 0) p->alive = 0; }
            else if (p->type == 8) { area_hit(p, p->radius, p->dlo); p->alive = 0; }
            else { area_hit(p, p->radius, 0); p->type = 6; p->life = 14; }
            continue;
        }
        if (p->type == 10) {  // living flame: turn toward the nearest monster
            Monster *best = 0; int bd = 140;
            for (int k = 0; k < MAX_MON; k++) {
                Monster *m = &mons[k];
                if (!(m->flags & MF_ALIVE)) continue;
                int d = dist_px(m->x, body_y(m), p->x, p->y);
                if (d < bd) { bd = d; best = m; }
            }
            if (best && bd) {
                int dx = FX_PX(best->x - p->x), dy = FX_PX(body_y(best) - p->y);
                s32 wx = dx * (2 << 8) / bd, wy = dy * (2 << 8) / bd;
                p->vx = (3 * p->vx + wx) / 4; p->vy = (3 * p->vy + wy) / 4;
            }
        }
        if (!p->life || cell_solid(FX_PX(p->x) >> 4, FX_PX(p->y + TO_FX(4)) >> 4)) { p->alive = 0; continue; }
        if (p->owner == 0) {
            int multi = p->type == 2 || p->type == 11;  // flames and shockwaves pass through, hitting each monster once
            for (int k = 0; k < MAX_MON; k++) {
                Monster *m = &mons[k];
                if (!(m->flags & MF_ALIVE)) continue;
                if (multi && (p->hitmask & (1u << k))) continue;
                if (dist_px(m->x, body_y(m), p->x, p->y) < p->radius + msize(m)) {
                    hit_monster(m, rndr(p->dlo, p->dhi), p->type == 0 || p->type == 11 || p->type == 12);
                    if (multi) { p->hitmask |= 1u << k; continue; }
                    p->alive = 0; break;
                }
            }
        } else if (mode == MODE_DUNGEON) {
            if (dist_px(pl.x, pl.y - TO_FX(6), p->x, p->y) < p->radius + 5) {
                if (pl.bulwark) { p->alive = 0; continue; }
                hurt_player(rndr(p->dlo, p->dhi), 1);
                p->alive = 0;
            }
        }
    }
}

void grounds_update(void) { for (int i = 0; i < MAX_GROUND; i++) if (grounds[i].alive) grounds[i].anim++; }

// ---------------- drawing ----------------
typedef struct { s16 y; u16 a0, a1, a2; } Draw;
static Draw dl[128] EWRAM;
static int ndl;
void oam_clear(void) { for (int i = 0; i < 128; i++) { oam_shadow[i * 4] = 0x200; oam_shadow[i * 4 + 1] = 0; oam_shadow[i * 4 + 2] = 0; } oam_count = 0; }

static void add_spr(int sx, int sy, int size, int tile, int pal, int hflip, int depth) {
    // size: 0 8x8, 1 16x16, 2 32x32, 3 16x8
    int w = size == 0 ? 8 : size == 2 ? 32 : 16, h = size == 0 ? 8 : size == 2 ? 32 : size == 3 ? 8 : 16;
    if (sx <= -w || sx >= 240 || sy <= -h || sy >= 160 || ndl >= 127) return;
    int shape = size == 3 ? 1 : 0, sz = size == 3 ? 0 : size;
    Draw *d = &dl[ndl++];
    d->y = depth;
    d->a0 = (sy & 0xFF) | (shape << 14);
    d->a1 = (sx & 0x1FF) | (hflip ? 0x1000 : 0) | (sz << 14);
    d->a2 = tile | (1 << 10) | (pal << 12);
}

void actors_draw(void) {
    ndl = 0;
    // hero
    if (mode == MODE_TOWN || mode == MODE_DUNGEON) {
        int sx = FX_PX(pl.x) - cam_x - 8, sy = FX_PX(pl.y) - cam_y - 15;
        int base = pl.cls == CLS_VANGUARD ? SPR_HEROV_down_0 : pl.cls == CLS_ASHCALLER ? SPR_HEROA_down_0 : SPR_HEROS_down_0;
        int fdir = pl.dir == DIR_DOWN ? 0 : pl.dir == DIR_UP ? 1 : 2;
        int fr = pl.atk_anim ? 2 : (pl.moving && (frame >> 3) & 1) ? 1 : 0;
        int tile = base + (fdir * 3 + fr) * 4;
        if (!(pl.invuln && (frame & 2) && mode == MODE_DUNGEON)) add_spr(sx, sy, 1, tile, pl.cls == CLS_VANGUARD ? 0 : pl.cls == CLS_ASHCALLER ? 1 : 14, pl.dir == DIR_LEFT, FX_PX(pl.y));
        add_spr(sx, sy + 11, 3, SPR_SHADOW, 10, 0, -1000);
        if (pl.ward > 0 || pl.bulwark) add_spr(sx + 4, sy + 4, 0, SPR_FX_WARD, 10, 0, FX_PX(pl.y) + 1);
    }
    if (mode == MODE_TOWN) {
        static const s8 NPC[3][3] = {{6, 5, 0}, {23, 5, 1}, {7, 13, 2}};
        for (int i = 0; i < 3; i++) {
            int wx = NPC[i][0] * 16, wy = NPC[i][1] * 16 + 12;
            add_spr(wx - cam_x, wy - cam_y - 15, 1, SPR_NPC_HEALER + i * 4, 11 + i, 0, wy);
        }
        if (dungeon_portal()) add_spr(TOWN_PORTAL_X - cam_x - 8, TOWN_PORTAL_Y - cam_y - 14, 1, SPR_PORTAL0 + ((frame >> 4) & 1) * 4, 10, 0, TOWN_PORTAL_Y);
    }
    if (mode == MODE_DUNGEON) {
        for (int i = 0; i < MAX_MON; i++) {
            Monster *m = &mons[i];
            if (!(m->flags & MF_ALIVE)) continue;
            if (m->hitflash && (m->hitflash & 2)) continue;
            const MonDef *d = &MDEF[m->type];
            int big = d->big;
            int sx = FX_PX(m->x) - cam_x - (big ? 16 : 8), sy = FX_PX(m->y) - cam_y - (big ? 31 : 15);
            int fr = ((m->anim >> 4) & 1) * (big ? 16 : 4);
            int pal = (m->flags & MF_BOSS) ? 5 : (m->flags & MF_ELITE) ? 4 : (m->flags & MF_CHAMP) ? 3 : 2;
            if ((m->flags & MF_BOSS) && m->state == 2 && (frame & 4)) pal = 4;  // slam wind-up flashes
            int flip = FX_PX(pl.x) < FX_PX(m->x);
            if (m->type == MON_MINER || m->type == MON_IMP || big) flip = 0;
            add_spr(sx, sy - (m->state == 2 && (frame & 4) ? 1 : 0), big ? 2 : 1, d->spr + fr, pal, flip, FX_PX(m->y));
        }
    }
    if (mode == MODE_DUNGEON) {
        for (int i = 0; i < MAX_PROJ; i++) {
            Proj *p = &projs[i];
            if (!p->alive) continue;
            int sx = FX_PX(p->x) - cam_x, sy = FX_PX(p->y) - cam_y;
            static const u16 PT[14] = {SPR_FX_SPARK, SPR_FX_EMBER, SPR_FX_FLAME, SPR_FX_IMPBOLT, SPR_FX_MARK, SPR_FX_IMPBOLT, 0,
                                       SPR_FX_TRAP, SPR_FX_SNARE, SPR_FX_TRAP, SPR_FX_EMBER, SPR_FX_HIT, SPR_FX_ARROW, SPR_FX_MARK};
            if (p->type == 6) add_spr(sx - 8, sy - 8, 1, p->life > 7 ? SPR_BLAST1 : SPR_BLAST0, 10, 0, 9999);
            else if (p->type == 4 || p->type == 13 || (p->type >= 7 && p->type <= 9)) add_spr(sx - 4, sy - 4, 0, PT[p->type], 10, 0, -999);
            else if (p->type == 12) add_spr(sx - 4, sy - 4, 0, SPR_FX_ARROW, 10, p->vx < 0, 9998);
            else add_spr(sx - 4, sy - 4, 0, PT[p->type], 10, 0, 9998);
        }
        for (int i = 0; i < MAX_GROUND; i++) {
            Ground *g = &grounds[i];
            if (!g->alive) continue;
            int sx = g->x - cam_x, sy = g->y - cam_y;
            if (g->kind == G_CHEST) { add_spr(sx - 8, sy - 12, 1, SPR_CHEST0, 6, 0, g->y); continue; }
            if (g->kind == G_PORTAL) { add_spr(sx - 8, sy - 14, 1, SPR_PORTAL0 + ((frame >> 4) & 1) * 4, 10, 0, g->y); continue; }
            int tile = g->kind == G_GOLD ? SPR_I_GOLD : g->kind == G_LIFEPOT ? SPR_I_LIFEP : g->kind == G_MANAPOT ? SPR_I_MANAP : g->kind == G_SHARD ? SPR_I_SHARD : item_icon(&g->it);
            int pal = g->kind == G_ITEM ? 6 + g->it.rarity : 6;
            add_spr(sx - 4, sy - 6, 0, tile, pal, 0, -500 + g->y);
        }
    }
    // sort by depth, larger y in front (lower OAM index)
    for (int i = 1; i < ndl; i++) { Draw t = dl[i]; int j = i - 1; while (j >= 0 && dl[j].y < t.y) { dl[j + 1] = dl[j]; j--; } dl[j + 1] = t; }
    for (int i = 0; i < 128; i++) {
        if (i < ndl) { oam_shadow[i * 4] = dl[i].a0; oam_shadow[i * 4 + 1] = dl[i].a1; oam_shadow[i * 4 + 2] = dl[i].a2; }
        else oam_shadow[i * 4] = 0x200;
    }
    oam_count = ndl;
}

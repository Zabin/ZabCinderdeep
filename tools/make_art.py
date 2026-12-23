#!/usr/bin/env python3
"""Generates all Cinderdeep graphics (original procedural pixel art) as C arrays.
Writes src/art.c, src/art.h and build/art_preview.png."""
import random, sys, os
import numpy as np
sys.path.insert(0, os.path.dirname(__file__))
from font5x7 import G as FONT

OUT = os.path.join(os.path.dirname(__file__), '..')

def rgb15(r, g, b):
    return (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10)

def hexpal(lst):
    out = []
    for h in lst:
        h = h.lstrip('#'); out.append((int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16)))
    while len(out) < 16: out.append((0, 0, 0))
    return out

# ---------------- palettes ----------------
WORLD = hexpal(['000000', '1a1210', '2e1f18', '4a3226', '6b4a36', '2b2b33', '4a4a55', '7a7a85',
                'e0701a', 'a02818', 'f0c040', '40c0b0', '22402a', '3a6a38', '2a4a80', 'c8c0a8'])
UI_BASE = ['000000', '0c0a0c', '241c20', 'f0ece0', '8a8490', 'd03028', '601410', '3070e0', '142860',
           'f0c040', 'f08020', '80b0ff', '50c050', '6a5a50', 'ffffff', '403840']
def ui_variant(text):
    p = list(UI_BASE); p[3] = text; return hexpal(p)
BG_PALS = [WORLD] + [hexpal(['000000'])] * 10 + [ui_variant('8a8490'), ui_variant('f08020'),
          ui_variant('f0c040'), ui_variant('80b0ff'), ui_variant('f0ece0')]
# BG bank 11 grey text, 12 orange (relic), 13 gold (rare), 14 blue (magic), 15 white

HERO_V = hexpal(['000000', '140c0c', 'e0a880', 'a87058', 'd0d4dc', '7a8090', '3858b0', '203070',
                 '7a5030', '4a3020', '503018', 'ffffff', 'e0b040'])
HERO_A = hexpal(['000000', '140c0c', 'e0a880', 'a87058', 'c09060', '805838', 'b03020', '601818',
                 '6a4830', '3a2818', 'd0d0c8', 'ffffff', 'f08020'])
HERO_S = hexpal(['000000', '140c0c', 'e0a880', 'a87058', 'b8b8c0', '6a6a78', '3a7038', '1e4020',
                 '8a6038', '503820', '402818', 'ffffff', 'e8e0c0'])
MON_N = hexpal(['000000', '120c0c', '8a8078', '5a5250', '7a5838', '4a3020', 'f07818', 'f8d040',
                'c02818', '601010', 'd8d0b8', '7a8a70', '4a5a48', '6a6a78', '34343e', 'ffffff'])
def tint(pal, rgb, amt):
    out = [pal[0]]
    for c in pal[1:]:
        out.append(tuple(int(c[i] * (1 - amt) + rgb[i] * amt) for i in range(3)))
    return out
MON_C = tint(MON_N, (60, 110, 255), 0.45)
MON_E = tint(MON_N, (255, 200, 60), 0.45)
MON_B = MON_N
def item_pal(main, dark):
    return hexpal(['000000', '100c0c', main, dark, '7a5030', 'ffffff', 'd02820', '2860e0', 'f0c040',
                   'a07018', '40d0c0', '4a3020', '8a8a90'])
ITEM_PALS = [item_pal('d8d8d0', '8a8a88'), item_pal('70a0ff', '3050b0'),
             item_pal('f0d040', 'a08018'), item_pal('f08030', 'a04010')]
FX = hexpal(['000000', '601010', 'd02818', 'f07818', 'f8d040', 'ffffff', '40d0c0', '186860',
             'b060f0', '707078', '303038'])
NPC_H = hexpal(['000000', '140c0c', 'e0a880', 'a87058', 'c0c0c0', '707070', '3a8a40', '1c4a20',
                '7a5030', '4a3020', 'e0e0e0', 'ffffff', 'e0b040'])
NPC_S = hexpal(['000000', '140c0c', 'c89070', '905840', '9a9aa8', '5a5a68', '8a5a30', '4a3018',
                '6a4028', '3a2010', '201410', 'ffffff', 'f08020'])
NPC_K = hexpal(['000000', '140c0c', 'e0b090', 'a87858', 'c0c0c0', '707070', '6a3a90', '3a1a50',
                '7a5030', '4a3020', 'd8d8d8', 'ffffff', 'e0b040'])
OBJ_PALS = [HERO_V, HERO_A, MON_N, MON_C, MON_E, MON_B] + ITEM_PALS + [FX, NPC_H, NPC_S, NPC_K, HERO_S, hexpal(['000000'])]
assert len(OBJ_PALS) == 16

# ---------------- drawing helpers ----------------
class Cv:
    def __init__(s, w, h): s.a = np.zeros((h, w), np.uint8); s.w = w; s.h = h
    def px(s, x, y, c):
        if 0 <= x < s.w and 0 <= y < s.h: s.a[y, x] = c
    def rect(s, x0, y0, x1, y1, c):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1): s.px(x, y, c)
    def ell(s, cx, cy, rx, ry, c):
        for y in range(s.h):
            for x in range(s.w):
                if ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 <= 1.0: s.a[y, x] = c
    def line(s, x0, y0, x1, y1, c):
        n = max(abs(x1 - x0), abs(y1 - y0), 1)
        for i in range(n + 1):
            s.px(round(x0 + (x1 - x0) * i / n), round(y0 + (y1 - y0) * i / n), c)
    def outline(s, c=1):
        a = s.a.copy()
        for y in range(s.h):
            for x in range(s.w):
                if a[y, x] == 0:
                    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                        xx, yy = x + dx, y + dy
                        if 0 <= xx < s.w and 0 <= yy < s.h and a[yy, xx] not in (0, c):
                            s.a[y, x] = c; break
        return s
    def flip(s):
        n = Cv(s.w, s.h); n.a = s.a[:, ::-1].copy(); return n
    def copy(s):
        n = Cv(s.w, s.h); n.a = s.a.copy(); return n

def tiles_of(cv):
    """Split a canvas into 8x8 tiles in 1D sprite order (row-major), returning list of 8x8 arrays."""
    out = []
    for ty in range(cv.h // 8):
        for tx in range(cv.w // 8):
            out.append(cv.a[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8])
    return out

def enc(t):
    words = []
    for y in range(8):
        w = 0
        for x in range(8): w |= (int(t[y, x]) & 15) << (4 * x)
        words.append(w)
    return words

R = random.Random(1234)

# ---------------- world metatiles ----------------
def noise_fill(cv, base, spots, density, rng):
    cv.rect(0, 0, 15, 15, base)
    for y in range(16):
        for x in range(16):
            if rng.random() < density: cv.a[y, x] = rng.choice(spots)

def mt_floor(var):
    rng = random.Random(10 + var); cv = Cv(16, 16)
    noise_fill(cv, 2, [1, 3], 0.18, rng)
    if var == 1:
        cv.line(2, 3, 7, 9, 1); cv.line(7, 9, 12, 11, 1)
    if var == 2:
        for _ in range(4):
            x, y = rng.randrange(2, 13), rng.randrange(2, 13); cv.rect(x, y, x + 1, y + 1, 4); cv.px(x + 1, y + 1, 3)
    return cv

def mt_wall_top():
    rng = random.Random(20); cv = Cv(16, 16)
    noise_fill(cv, 5, [1, 6], 0.15, rng); return cv

def mt_wall_face(torch=False):
    rng = random.Random(21); cv = Cv(16, 16)
    cv.rect(0, 0, 15, 15, 6)
    for y in range(16):
        for x in range(16):
            if rng.random() < 0.12: cv.a[y, x] = 5
    for y in (4, 9):
        cv.line(0, y, 15, y, 5)
    for x in (3, 11): cv.line(x, 0, x, 3, 5)
    for x in (7, 15): cv.line(x, 5, x, 8, 5)
    for x in (1, 9): cv.line(x, 10, x, 13, 5)
    cv.line(0, 0, 15, 0, 7); cv.line(0, 1, 15, 1, 7)
    cv.rect(0, 14, 15, 15, 1)
    if torch:
        cv.rect(7, 7, 8, 11, 4); cv.rect(6, 4, 9, 6, 8); cv.px(7, 3, 10); cv.px(8, 4, 10); cv.px(7, 5, 10)
    return cv

def mt_stairs():
    cv = mt_floor(0)
    for i, c in enumerate([3, 2, 1, 0]):
        cv.rect(2 + i, 2 + i * 3, 13 - i, 4 + i * 3, c)
    cv.rect(2, 14, 13, 14, 0)
    return cv

def mt_entry():
    cv = mt_floor(0)
    cv.rect(4, 0, 5, 15, 4); cv.rect(10, 0, 11, 15, 4)
    for y in range(1, 16, 4): cv.rect(4, y, 11, y + 1, 3)
    return cv

def mt_waystone():
    cv = mt_floor(2)
    cv.rect(5, 2, 10, 14, 6); cv.rect(5, 2, 10, 2, 7); cv.rect(10, 3, 10, 14, 5)
    for y in (4, 7, 10): cv.rect(7, y, 8, y + 1, 11)
    cv.rect(3, 14, 12, 15, 5)
    return cv

def mt_kiln():
    rng = random.Random(30); cv = Cv(16, 16)
    noise_fill(cv, 1, [2, 9], 0.2, rng)
    cv.line(0, 6, 5, 8, 8); cv.line(5, 8, 9, 5, 9); cv.line(9, 5, 15, 9, 8); cv.px(5, 8, 10)
    return cv

def mt_grass(var=0):
    rng = random.Random(40 + var); cv = Cv(16, 16)
    noise_fill(cv, 12, [13], 0.35, rng)
    if var == 1:
        for _ in range(3):
            x, y = rng.randrange(1, 15), rng.randrange(1, 15); cv.px(x, y, 10); cv.px(x, y + 1, 13)
    return cv

def mt_path():
    rng = random.Random(50); cv = Cv(16, 16)
    noise_fill(cv, 4, [3, 15], 0.15, rng); return cv

def mt_house():
    cv = Cv(16, 16); cv.rect(0, 0, 15, 15, 4)
    for y in (0, 4, 8, 12): cv.line(0, y, 15, y, 3)
    for y in range(0, 16, 4):
        x = 5 if (y // 4) % 2 else 11; cv.line(x, y, x, y + 3, 3)
    cv.rect(0, 15, 15, 15, 1)
    return cv

def mt_window():
    cv = mt_house(); cv.rect(4, 4, 11, 10, 1); cv.rect(5, 5, 10, 9, 10); cv.line(7, 5, 7, 9, 3); cv.line(5, 7, 10, 7, 3); return cv

def mt_roof():
    cv = Cv(16, 16); cv.rect(0, 0, 15, 15, 9)
    for y in range(0, 16, 4):
        cv.line(0, y + 3, 15, y + 3, 1)
        off = 0 if (y // 4) % 2 else 4
        for x in range(off, 16, 8): cv.line(x, y, x, y + 3, 1)
    return cv

def mt_water():
    rng = random.Random(60); cv = Cv(16, 16); cv.rect(0, 0, 15, 15, 14)
    for _ in range(5):
        x, y = rng.randrange(0, 12), rng.randrange(0, 15); cv.line(x, y, x + 3, y, 11)
    return cv

def mt_fence():
    cv = mt_grass(0); cv.rect(0, 6, 15, 7, 4); cv.rect(0, 10, 15, 11, 4)
    for x in (2, 13): cv.rect(x, 3, x + 1, 14, 3)
    return cv

def mt_door():
    cv = mt_house(); cv.rect(4, 3, 11, 15, 1); cv.rect(5, 4, 10, 15, 3); cv.px(9, 10, 10); return cv

def mt_mine_entrance():
    cv = mt_grass(0); cv.ell(7.5, 10, 7.5, 9, 6); cv.ell(7.5, 11, 5, 7, 0)
    cv.rect(2, 13, 13, 15, 0); cv.px(7, 9, 8); cv.px(8, 10, 8)
    return cv

def mt_tree():
    cv = mt_grass(0); cv.rect(7, 10, 8, 15, 3); cv.ell(7.5, 6, 6, 5.5, 13); cv.ell(6, 5, 3, 2.5, 12)
    cv.px(5, 3, 13); cv.px(10, 7, 12); return cv

def mt_brazier():
    cv = mt_path(); cv.rect(6, 9, 9, 14, 6); cv.rect(4, 8, 11, 9, 7); cv.ell(7.5, 5, 3, 3.5, 8); cv.ell(7.5, 6, 1.5, 2, 10)
    return cv

def mt_town_floor():  # cobbles
    rng = random.Random(70); cv = Cv(16, 16); cv.rect(0, 0, 15, 15, 6)
    for y in range(0, 16, 4):
        off = 0 if (y // 4) % 2 else 2
        for x in range(off, 16, 4): cv.rect(x, y, x + 2, y + 2, 7 if rng.random() < 0.5 else 6)
    return cv

def mt_cave_floor(var):
    rng = random.Random(80 + var); cv = Cv(16, 16)
    noise_fill(cv, 1, [2, 5], 0.22, rng)
    if var == 1:
        for _ in range(3):
            x, y = rng.randrange(1, 14), rng.randrange(1, 14); cv.px(x, y, 9); cv.px(x + 1, y, 8)
    return cv

def mt_cave_top():
    rng = random.Random(81); cv = Cv(16, 16)
    noise_fill(cv, 5, [0, 6, 1], 0.25, rng); return cv

def mt_cave_face():
    rng = random.Random(82); cv = Cv(16, 16)
    noise_fill(cv, 6, [5, 7], 0.3, rng)
    for x in range(0, 16, 5): cv.line(x, 2, x + 2, 13, 5)
    cv.rect(0, 0, 15, 1, 7); cv.rect(0, 14, 15, 15, 1)
    cv.px(4, 7, 8); cv.px(11, 9, 9)
    return cv

def mt_lava():
    rng = random.Random(83); cv = Cv(16, 16); cv.rect(0, 0, 15, 15, 9)
    for _ in range(18):
        x, y = rng.randrange(0, 15), rng.randrange(0, 16); cv.line(x, y, x + rng.randrange(1, 4), y, 8)
    for _ in range(6): cv.px(rng.randrange(16), rng.randrange(16), 10)
    return cv

def mt_pool():
    cv = mt_floor(0); cv.ell(7.5, 7.5, 7, 6.5, 14)
    cv.line(3, 6, 6, 6, 11); cv.line(8, 10, 11, 10, 11); return cv

def mt_bones():
    cv = mt_floor(0); cv.line(3, 9, 10, 6, 15); cv.px(2, 8, 15); cv.px(2, 10, 15); cv.px(11, 5, 15); cv.px(11, 7, 15)
    cv.ell(11.5, 11, 2.2, 2, 15); cv.px(11, 11, 1); cv.px(12, 11, 1); return cv

METATILES = [
    ('VOID', Cv(16, 16)), ('FLOOR0', mt_floor(0)), ('FLOOR1', mt_floor(1)), ('FLOOR2', mt_floor(2)),
    ('WALLTOP', mt_wall_top()), ('WALLFACE', mt_wall_face()), ('WALLTORCH', mt_wall_face(True)),
    ('STAIRS', mt_stairs()), ('ENTRY', mt_entry()), ('WAYSTONE', mt_waystone()), ('KILN', mt_kiln()),
    ('GRASS0', mt_grass(0)), ('GRASS1', mt_grass(1)), ('PATH', mt_path()), ('HOUSE', mt_house()),
    ('WINDOW', mt_window()), ('ROOF', mt_roof()), ('WATER', mt_water()), ('FENCE', mt_fence()),
    ('DOOR', mt_door()), ('MINE', mt_mine_entrance()), ('TREE', mt_tree()), ('BRAZIER', mt_brazier()),
    ('COBBLE', mt_town_floor()), ('CAVE0', mt_cave_floor(0)), ('CAVE1', mt_cave_floor(1)), ('CAVETOP', mt_cave_top()),
    ('CAVEFACE', mt_cave_face()), ('LAVA', mt_lava()), ('POOL', mt_pool()), ('BONES', mt_bones()),
]

# ---------------- UI tiles (font + bars) ----------------
UI_TILES = []
UI_NAMES = {}
def ui_add(name, arr):
    UI_NAMES[name] = len(UI_TILES); UI_TILES.append(arr)
ui_add('BLANK', np.zeros((8, 8), np.uint8))
panel = np.full((8, 8), 2, np.uint8); ui_add('PANEL', panel)
FONT_ORDER = [chr(c) for c in range(32, 96)]
FONT_BASE = len(UI_TILES)
for ch in FONT_ORDER:
    t = np.full((8, 8), 2, np.uint8)  # text drawn on panel colour
    g = FONT.get(ch)
    if g:
        for y in range(7):
            for x in range(5):
                if g[y][x] == '1': t[y, x + 1] = 3
                elif x + 1 < 7 and y < 7 and t[y, x + 1] == 2 and False: pass
        # drop shadow
        for y in range(6, -1, -1):
            for x in range(5, -1, -1):
                if t[y, x] == 3 and y + 1 < 8 and x + 1 < 8 and t[y + 1, x + 1] == 2: t[y + 1, x + 1] = 1
    UI_TILES.append(t)
# clear-background font copy (transparent) for overlays on the world
FONTT_BASE = len(UI_TILES)
for ch in FONT_ORDER:
    t = UI_TILES[FONT_BASE + ord(ch) - 32].copy(); t[t == 2] = 0; UI_TILES.append(t)
# bars: fill level 0..8 for red (life) and blue (mana) and gold (xp)
for name, c, d in (('LIFE', 5, 6), ('MANA', 7, 8), ('XP', 9, 13)):
    for lvl in range(9):
        t = np.full((8, 8), 1, np.uint8); t[1:7, :] = d
        if lvl: t[1:7, :lvl] = c; t[1, :lvl] = 14 if name != 'XP' else 9
        ui_add(f'{name}{lvl}', t)
for name, rows in (('CURSOR', ["00000000", "03000000", "03300000", "03330000", "03333000", "03330000", "03300000", "03000000"]),
                   ('BORDER', ["44444444", "42222222", "42222222", "42222222", "42222222", "42222222", "42222222", "42222222"])):
    ui_add(name, np.array([[int(ch) for ch in r] for r in rows], np.uint8))
for name, c in (('DOT_RED', 5), ('DOT_BLUE', 7), ('DOT_GOLD', 9), ('DOT_TEAL', 12)):
    t = np.full((8, 8), 2, np.uint8); t[2:6, 2:6] = c; t[2, 2] = t[2, 5] = t[5, 2] = t[5, 5] = 2; ui_add(name, t)
# minimap pixels tiles drawn at runtime; reserve
UI_NAMES['MAPBASE'] = len(UI_TILES)

# ---------------- sprites ----------------
SPR = []       # list of 8x8 tiles
SPR_NAMES = {}
def spr_add(name, cv):
    SPR_NAMES[name] = len(SPR); SPR.extend(tiles_of(cv))

def hero(kind, facing, step=0, attack=False):
    cv = Cv(16, 16)
    vang = kind == 'V'
    ly = 12
    # legs
    if facing in ('down', 'up'):
        l1 = (5, 6); l2 = (9, 10)
        cv.rect(l1[0], ly - (1 if step == 1 else 0), l1[1], 14 - (1 if step == 1 else 0), 9)
        cv.rect(l2[0], ly - (1 if step == 2 else 0), l2[1], 14 - (1 if step == 2 else 0), 9)
    else:
        a = 1 if step else 0
        cv.rect(6 - a, ly, 7 - a, 14, 9); cv.rect(8 + a, ly, 9 + a, 14, 9)
    # torso
    if facing in ('down', 'up'):
        if vang: cv.rect(4, 7, 11, 11, 6); cv.rect(4, 7, 11, 7, 4); cv.rect(4, 11, 11, 11, 8)
        elif kind == 'S': cv.rect(4, 7, 11, 11, 6); cv.rect(4, 10, 11, 10, 8); cv.rect(5, 7, 6, 11, 7)
        else: cv.rect(4, 7, 11, 12, 6); cv.rect(4, 12, 11, 12, 7); cv.rect(7, 7, 8, 11, 7)
        # arms
        armc = 4 if vang else 6
        cv.rect(2, 7, 3, 10, armc); cv.rect(12, 7, 13, 10, armc)
        cv.px(2, 11, 2); cv.px(13, 11, 2)
    else:
        if vang: cv.rect(5, 7, 10, 11, 6); cv.rect(5, 7, 10, 7, 4); cv.rect(5, 11, 10, 11, 8)
        else: cv.rect(5, 7, 10, 12, 6); cv.rect(5, 12, 10, 12, 7)
        cv.rect(8, 8, 9, 10, 4 if vang else 6); cv.px(9, 11, 2)
    # head
    hx = 7.5 if facing in ('down', 'up') else 8.0
    cv.ell(hx, 4, 3.2, 3.2, 2)
    if vang:
        cv.ell(hx, 3, 3.4, 2.4, 4); cv.rect(int(hx) - 3, 1, int(hx) + 3, 2, 4); cv.px(int(hx), 0, 12)
        if facing == 'down': cv.rect(5, 4, 10, 4, 5); cv.px(6, 5, 1); cv.px(9, 5, 1)
        elif facing == 'up': cv.ell(hx, 4, 3.2, 3.2, 4); cv.rect(5, 6, 10, 6, 5)
        else: cv.rect(7, 4, 11, 4, 5); cv.px(10, 5, 1)
    else:
        cv.ell(hx, 3.5, 3.6, 3.2, 6); cv.px(int(hx), 0, 7)
        if facing == 'down': cv.ell(7.5, 5, 2.2, 1.8, 3); cv.px(6, 5, 12); cv.px(9, 5, 12)
        elif facing == 'up': cv.ell(hx, 4, 3.4, 3.2, 7)
        else: cv.ell(9.5, 5, 1.6, 1.8, 3); cv.px(10, 5, 12)
    # off-hand: shield / staff
    if vang and facing == 'down':
        cv.rect(1, 8, 4, 12, 5); cv.rect(2, 9, 3, 11, 4); cv.px(2, 10, 12)
    if vang and facing == 'side':
        cv.rect(4, 8, 6, 12, 5); cv.px(5, 10, 12)
    if kind == 'S':
        if not attack:
            if facing == 'down': cv.line(12, 5, 14, 8, 8); cv.line(14, 8, 14, 11, 8); cv.line(14, 11, 12, 14, 8); cv.line(12, 5, 12, 14, 12)
            elif facing == 'side': cv.line(6, 5, 4, 8, 8); cv.line(4, 8, 4, 11, 8); cv.line(4, 11, 6, 14, 8)
            else: cv.line(3, 4, 13, 12, 8); cv.rect(10, 5, 12, 9, 9)
        else:
            if facing == 'down': cv.line(9, 12, 12, 15, 8); cv.line(12, 15, 15, 12, 8); cv.line(9, 12, 15, 12, 12); cv.line(12, 9, 12, 14, 11)
            elif facing == 'up': cv.line(9, 3, 12, 0, 8); cv.line(12, 0, 15, 3, 8); cv.line(9, 3, 15, 3, 12)
            else: cv.line(12, 5, 15, 8, 8); cv.line(15, 8, 15, 10, 8); cv.line(15, 10, 12, 13, 8); cv.line(12, 5, 12, 13, 12); cv.line(9, 9, 15, 9, 11)
        return cv.outline()
    if not vang and not attack:
        if facing == 'down': cv.line(13, 4, 13, 14, 8); cv.px(13, 3, 12); cv.px(13, 2, 12)
        elif facing == 'side': cv.line(11, 5, 11, 14, 8); cv.px(11, 4, 12)
        else: cv.line(2, 4, 2, 14, 8); cv.px(2, 3, 12)
    # weapon
    if attack:
        if vang:
            if facing == 'down': cv.line(12, 11, 12, 15, 4); cv.px(12, 10, 12); cv.line(11, 10, 13, 10, 12)
            elif facing == 'up': cv.line(12, 0, 12, 6, 4); cv.px(12, 7, 12)
            else: cv.line(10, 9, 15, 9, 4); cv.px(10, 8, 12); cv.px(10, 10, 12)
        else:
            if facing == 'down': cv.line(12, 9, 12, 15, 8); cv.ell(12, 14, 1.5, 1.5, 12)
            elif facing == 'up': cv.line(12, 0, 12, 7, 8); cv.ell(12, 1, 1.5, 1.5, 12)
            else: cv.line(9, 9, 15, 9, 8); cv.ell(14, 9, 1.5, 1.5, 12)
    elif vang:
        if facing == 'down': cv.line(13, 6, 13, 11, 4); cv.line(12, 10, 14, 10, 12)
        elif facing == 'up': cv.line(2, 6, 2, 11, 4)
        else: cv.line(10, 3, 10, 9, 4); cv.line(9, 9, 11, 9, 12)
    return cv.outline()

for k in 'VAS':
    for f in ('down', 'up', 'side'):
        spr_add(f'HERO{k}_{f}_0', hero(k, f, 0))
        spr_add(f'HERO{k}_{f}_1', hero(k, f, 1))
        spr_add(f'HERO{k}_{f}_A', hero(k, f, 0, True))

def rat(step):
    cv = Cv(16, 16)
    cv.ell(7, 10, 5, 3, 2); cv.ell(7, 11, 4, 1.6, 3); cv.ell(12, 9, 2.5, 2.2, 2); cv.px(13, 8, 6); cv.px(14, 10, 10)
    cv.px(11, 6, 3); cv.px(12, 6, 3); cv.line(2, 10, 0, 7 + step, 4)
    for x in (4, 9): cv.rect(x + (step if x == 4 else -step), 13, x + (step if x == 4 else -step), 14, 3)
    return cv.outline()

def miner(step):
    cv = Cv(16, 16)
    cv.rect(5, 12, 6, 14 - step, 5); cv.rect(9, 12, 10, 14 - (1 - step), 5)
    cv.rect(4, 7, 11, 12, 4); cv.rect(4, 10, 11, 10, 5)
    cv.ell(8, 5, 3, 3, 11); cv.rect(5, 2, 11, 3, 13); cv.px(8, 1, 7); cv.px(9, 1, 6)
    cv.px(7, 5, 8); cv.px(10, 5, 8); cv.rect(7, 7, 9, 7, 12)
    cv.rect(2, 7, 3, 11, 11); cv.line(12, 3, 12, 12, 4); cv.line(10, 3, 14, 3, 13); cv.px(14, 4, 13)
    return cv.outline()

def imp(step):
    cv = Cv(16, 16); dy = -step
    cv.ell(8, 8 + dy, 3.5, 4, 8); cv.ell(8, 9 + dy, 2.5, 2.5, 6)
    cv.px(6, 3 + dy, 9); cv.px(5, 2 + dy, 9); cv.px(10, 3 + dy, 9); cv.px(11, 2 + dy, 9)
    cv.px(7, 6 + dy, 7); cv.px(9, 6 + dy, 7)
    cv.line(4, 7 + dy, 1, 4 + dy + step, 9); cv.line(1, 4 + dy + step, 3, 9 + dy, 9)
    cv.line(12, 7 + dy, 15, 4 + dy + step, 9); cv.line(15, 4 + dy + step, 13, 9 + dy, 9)
    cv.line(8, 12 + dy, 9, 14, 9)
    return cv.outline()

def crawler(step):
    cv = Cv(16, 16)
    for i, x in enumerate((3, 6, 9, 12)):
        o = step if i % 2 else -step
        cv.line(x, 11, x - 1 + o, 14, 14)
    cv.ell(8, 9, 6.5, 4, 14); cv.ell(8, 8, 5.5, 3, 13)
    cv.line(4, 8, 7, 10, 6); cv.line(7, 10, 11, 7, 6); cv.px(9, 9, 7); cv.px(5, 7, 8)
    cv.px(13, 8, 7); cv.px(14, 9, 7)
    return cv.outline()

def warden(step):
    cv = Cv(32, 32)
    cv.rect(9, 24, 13, 30 - step, 14); cv.rect(18, 24, 22, 30 - (1 - step), 14)
    cv.rect(7, 10, 24, 25, 13); cv.rect(7, 22, 24, 25, 14)
    cv.ell(15.5, 17, 5, 4.5, 9); cv.ell(15.5, 17, 3.5, 3, 6); cv.ell(15.5, 17, 2, 1.6, 7)
    cv.rect(10, 3, 21, 10, 14); cv.rect(11, 4, 20, 9, 13); cv.rect(12, 6, 14, 7, 6); cv.rect(17, 6, 19, 7, 6)
    cv.rect(13, 1, 18, 2, 14); cv.px(15, 0, 6); cv.px(16, 0, 7)
    ay = 2 * step
    cv.rect(2, 11 + ay, 6, 22 + ay, 14); cv.rect(25, 11 - ay, 29, 22 - ay, 14)
    cv.rect(1, 21 + ay, 7, 26 + ay, 13); cv.rect(24, 21 - ay, 30, 26 - ay, 13)
    for x in (9, 13, 17, 21): cv.px(x, 12, 6)
    return cv.outline()

for i in range(2):
    spr_add(f'RAT{i}', rat(i)); spr_add(f'MINER{i}', miner(i)); spr_add(f'IMP{i}', imp(i)); spr_add(f'CRAWLER{i}', crawler(i))
spr_add('WARDEN0', warden(0)); spr_add('WARDEN1', warden(1))

def bat(step):
    cv = Cv(16, 16); wy = -3 if step else 2
    cv.line(7, 8, 1, 6 + wy, 3); cv.line(1, 6 + wy, 3, 10, 3); cv.line(3, 10, 6, 9, 3)
    cv.line(9, 8, 15, 6 + wy, 3); cv.line(15, 6 + wy, 13, 10, 3); cv.line(13, 10, 10, 9, 3)
    for x in (3, 4, 5): cv.px(x, 8 + (wy > 0), 9)
    for x in (11, 12, 13): cv.px(x, 8 + (wy > 0), 9)
    cv.ell(8, 9, 2.5, 3, 9); cv.ell(8, 10, 1.5, 1.6, 8); cv.px(7, 8, 7); cv.px(9, 8, 7)
    cv.px(6, 5, 9); cv.px(10, 5, 9); cv.px(8, 13, 6)
    return cv.outline()

def shaman(step):
    cv = Cv(16, 16); dy = -step
    cv.ell(7, 11, 4, 4, 5); cv.rect(3, 11, 11, 14, 5); cv.rect(5, 9, 9, 14, 4)
    cv.ell(7, 5 + dy, 3, 3, 3); cv.ell(7, 6 + dy, 1.8, 1.6, 1); cv.px(6, 6 + dy, 7); cv.px(8, 6 + dy, 7)
    cv.line(12, 3, 12, 14, 4); cv.ell(12, 2 + dy, 1.6, 1.6, 6); cv.px(12, 2 + dy, 7)
    cv.px(11, 9, 10); cv.px(13, 1 + dy, 7) if step else cv.px(11, 1, 7)
    for x in (4, 6, 8, 10): cv.px(x, 13, 9)
    return cv.outline()

def brute(step):
    cv = Cv(16, 16)
    cv.rect(4, 12, 6, 15 - step, 14); cv.rect(10, 12, 12, 15 - (1 - step), 14)
    cv.ell(8, 9, 6, 4.5, 13); cv.ell(8, 4, 3, 2.5, 14); cv.px(7, 4, 7); cv.px(9, 4, 7)
    cv.line(5, 7, 8, 10, 6); cv.line(8, 10, 11, 8, 6); cv.px(8, 11, 7); cv.px(6, 9, 7)
    cv.ell(2, 11 + step, 2, 2, 14); cv.ell(14, 11 - step, 2, 2, 14); cv.px(2, 11 + step, 6); cv.px(14, 11 - step, 6)
    return cv.outline()

def lurker(step):
    cv = Cv(16, 16)
    cv.ell(8, 14, 7, 2, 5); cv.ell(8, 14, 5, 1.2, 4)
    cv.ell(8, 9 - step, 4, 5, 4); cv.ell(8, 10 - step, 2.5, 3, 3)
    for y in (7, 10, 13): cv.line(5, y - step, 11, y - step, 5)
    cv.px(6, 6 - step, 8); cv.px(10, 6 - step, 8)
    cv.line(3, 8 - step, 1, 5 - step, 10); cv.line(13, 8 - step, 15, 5 - step, 10)
    cv.px(1, 4 - step, 10); cv.px(15, 4 - step, 10)
    return cv.outline()

def spitter(step):
    cv = Cv(16, 16)
    cv.ell(8, 11, 6.5, 3.5, 3); cv.ell(8, 10, 5, 2.5, 2)
    cv.ell(5, 10, 1.6, 1.4, 6); cv.ell(11, 10, 1.6, 1.4, 6); cv.px(5, 10, 7); cv.px(11, 10, 7)
    cv.rect(7, 4 - step, 9, 8, 2); cv.ell(8, 3 - step, 2, 1.5, 3); cv.px(8, 2 - step, 8); cv.px(8, 3 - step, 6)
    cv.px(6, 7, 1); cv.px(10, 7, 1)
    for x in (3, 6, 10, 13): cv.px(x + (step if x < 8 else -step), 14, 4)
    return cv.outline()

for i in range(2):
    spr_add(f'BAT{i}', bat(i)); spr_add(f'SHAMAN{i}', shaman(i)); spr_add(f'BRUTE{i}', brute(i))
    spr_add(f'LURKER{i}', lurker(i)); spr_add(f'SPITTER{i}', spitter(i))

# items 8x8 (palette: 2 main, 3 dark, 4 handle, 5 white, 6 red, 7 blue, 8 gold, 9 gold dark, 10 teal)
def icon(rows):
    cv = Cv(8, 8)
    m = {'.': 0, 'o': 1, 'm': 2, 'M': 3, 'h': 4, 'w': 5, 'r': 6, 'b': 7, 'g': 8, 'G': 9, 't': 10, 'k': 11, 's': 12}
    for y, r in enumerate(rows):
        for x, ch in enumerate(r): cv.a[y, x] = m[ch]
    return cv
ICONS = {
 'I_SWORD': ["......wo", ".....wmo", "....wmo.", ".o.wmo..", "..omo...", "..hoo...", ".h..o...", "o......."],
 'I_AXE':   ["...ommo.", "..ommmmo", "..hmmMo.", "..h.oo..", ".h......", ".h......", "h.......", "o......."],
 'I_MACE':  ["....omo.", "...ommmo", "...omMmo", "....hmo.", "...h....", "..h.....", ".h......", "o......."],
 'I_STAFF': [".....gGo", "....hgo.", "....ho..", "...ho...", "...h....", "..h.....", ".h......", "o......."],
 'I_WAND':  ["......w.", ".....mwm", "......m.", ".....h..", "....h...", "...h....", "..o.....", "........"],
 'I_HELM':  ["..oooo..", ".ommmmo.", "ommwmmmo", "ommmmmmo", "omoMMomo", "om.oo.mo", "oo....oo", "........"],
 'I_BODY':  [".oo..oo.", "ommoommo", "ommmmmmo", ".omwmmo.", ".ommmmo.", ".omMMmo.", ".ommmmo.", "..oooo.."],
 'I_GLOVES':["........", ".o.o.o..", "omomomo.", "ommmmmo.", "ommmmmoo", "ommmmMmo", ".oMMMoo.", "..ooo..."],
 'I_BOOTS': ["........", ".ooo....", ".omo....", ".omo....", ".omMo...", ".ommmoo.", ".ommmmmo", ".oooooo."],
 'I_RING':  ["...ow...", "..otto..", "..oggo..", ".og..go.", ".og..go.", ".oGggGo.", "..oooo..", "........"],
 'I_LIFEP': ["...oo...", "...hh...", "..owwo..", ".orrrro.", ".orwrro.", ".orrrro.", "..orro..", "...oo..."],
 'I_MANAP': ["...oo...", "...hh...", "..owwo..", ".obbbbo.", ".obwbbo.", ".obbbbo.", "..obbo..", "...oo..."],
 'I_BOW':   ["...ohh..", "..oh..o.", ".oh...ws", ".h...w.s", ".h..w..s", ".oh.w..s", "..ohw.o.", "...ohh.."],
 'I_AMULET':["o......o", ".o....o.", "..o..o..", "...oo...", "..otto..", ".ottwto.", ".otttto.", "..oooo.."],
 'I_SHARD': ["....o...", "...oto..", "..ottwo.", "..ottto.", ".otttto.", ".ottto..", "..oto...", "...o...."],
 'I_GOLD':  ["........", "....oo..", "...ogwo.", "..ogggGo", ".oggGGgo", "ogGggGgo", "oGGGGGGo", ".oooooo."],
}
for k, rows in ICONS.items(): spr_add(k, icon(rows))
# fx 8x8 (palette: 1 dark red 2 red 3 orange 4 yellow 5 white 6 teal 7 dark teal 8 purple 9 grey 10 dark grey)
def fx(rows):
    cv = Cv(8, 8)
    for y, r in enumerate(rows):
        for x, ch in enumerate(r): cv.a[y, x] = 0 if ch == '.' else int(ch, 16)
    return cv
FXS = {
 'FX_EMBER': ["........", "..2332..", ".234432.", ".345543.", ".345543.", ".234432.", "..2332..", "........"],
 'FX_IMPBOLT': ["........", "...11...", "..1221..", ".122321.", ".123321.", "..1221..", "...11...", "........"],
 'FX_SPARK': ["...8....", "...8....", ".88588..", "8855588.", ".88588..", "...8....", "...8....", "........"],
 'FX_FLAME': ["...3....", "..343...", ".23432..", ".34543..", "2345432.", "2344432.", ".23332..", "..222..."],
 'FX_MARK':  ["22....22", "2......2", "...33...", "..3443..", "..3443..", "...33...", "2......2", "22....22"],
 'FX_HIT':   ["5..5..5.", ".5.5.5..", "..555...", "5555555.", "..555...", ".5.5.5..", "5..5..5.", "........"],
 'FX_WARD':  ["..6666..", ".67..76.", "67....76", "6......6", "6......6", "67....76", ".67..76.", "..6666.."],
 'FX_ARROW': ["........", "........", ".....5..", "999995.5", ".....5..", "........", "........", "........"],
 'FX_TRAP':  ["9......9", ".9.55.9.", "..5995..", ".595595.", ".595595.", "..5995..", ".9.55.9.", "9......9"],
 'FX_SNARE': ["..6666..", ".6.66.6.", "6..66..6", "66666666", "6..66..6", ".6.66.6.", "..6666..", "........"],
 'FX_MOUND': ["........", "........", "........", "...aa...", "..a99a..", ".a9aa9a.", "a99a99aa", ".aaaaaa."],
 'FX_HAWK':  ["........", "9......9", ".99..99.", "..9559..", "...55...", "...45...", "....9...", "........"],
 'FX_POOL':  ["........", "..2..2..", ".23223..", "2343332.", "2344432.", ".23432..", "..222...", "........"],
 'FX_HEAL':  ["...66...", "...66...", ".666666.", ".666666.", "...66...", "...66...", "........", "........"],
 'FX_VENOM': ["........", "........", ".....6..", "777776.6", ".....6..", "........", "........", "........"],
 'FX_ORB':   ["........", "..3443..", ".345543.", ".455554.", ".455554.", ".345543.", "..3443..", "........"],
 'FX_SMOKE': ["........", "..99....", ".9aa9...", ".9aa99..", "..99aa9.", "...9aa9.", "....99..", "........"],
}
for k, rows in FXS.items(): spr_add(k, fx(rows))
def portal(step):
    cv = Cv(16, 16)
    cv.ell(7.5, 8, 6, 7.5, 7); cv.ell(7.5, 8, 4.5, 6, 6); cv.ell(7.5, 8, 2.5, 4, 5)
    for i in range(4):
        a = i * 1.57 + step * 0.8
        cv.px(int(7.5 + 4 * np.cos(a)), int(8 + 5.5 * np.sin(a)), 5)
    return cv
spr_add('PORTAL0', portal(0)); spr_add('PORTAL1', portal(1))
def blast(r):
    cv = Cv(16, 16); cv.ell(7.5, 7.5, r, r, 2); cv.ell(7.5, 7.5, r * 0.7, r * 0.7, 3); cv.ell(7.5, 7.5, r * 0.4, r * 0.4, 4)
    return cv
spr_add('BLAST0', blast(4)); spr_add('BLAST1', blast(7.5))
def chest(open_):
    cv = Cv(16, 16)
    cv.rect(2, 7, 13, 14, 4); cv.rect(2, 10, 13, 10, 11); cv.rect(7, 9, 8, 11, 8)
    if open_: cv.rect(2, 4, 13, 6, 11); cv.rect(3, 7, 12, 8, 1)
    else: cv.rect(2, 5, 13, 7, 4); cv.rect(2, 5, 13, 5, 11)
    for x in (2, 13): cv.line(x, 5, x, 14, 12)
    return cv.outline()
spr_add('CHEST0', chest(False)); spr_add('CHEST1', chest(True))
def npc(kind):
    cv = Cv(16, 16)
    cv.rect(5, 12, 6, 14, 9); cv.rect(9, 12, 10, 14, 9)
    cv.rect(4, 7, 11, 13, 6); cv.rect(4, 13, 11, 13, 7)
    cv.rect(2, 7, 3, 10, 6); cv.rect(12, 7, 13, 10, 6); cv.px(2, 11, 2); cv.px(13, 11, 2)
    cv.ell(7.5, 4, 3.2, 3.2, 2); cv.px(6, 4, 1); cv.px(9, 4, 1)
    if kind == 'H':
        cv.ell(7.5, 2.5, 3.4, 2, 10); cv.rect(7, 8, 8, 11, 11); cv.rect(6, 9, 9, 10, 11)
    elif kind == 'S':
        cv.rect(5, 1, 10, 2, 10); cv.rect(6, 6, 9, 7, 10); cv.rect(5, 8, 10, 12, 8)
        cv.line(13, 6, 13, 11, 8); cv.rect(12, 4, 14, 6, 5)
    else:
        cv.ell(7.5, 2.5, 3.4, 2, 10); cv.rect(6, 6, 9, 8, 10); cv.rect(5, 9, 10, 11, 12)
    return cv.outline()
spr_add('NPC_HEALER', npc('H')); spr_add('NPC_SMITH', npc('S')); spr_add('NPC_STASH', npc('K'))
# small shadow under actors
sh = Cv(16, 8); sh.ell(7.5, 4, 5, 2, 10); spr_add('SHADOW', sh)

# ---------------- emit ----------------
def emit():
    world_tiles = []
    mt_index = []
    for name, cv in METATILES:
        idx = []
        for t in tiles_of(cv):
            world_tiles.append(t); idx.append(len(world_tiles) - 1)
        mt_index.append(idx)
    lines = ['// Generated by tools/make_art.py: original procedural art for Cinderdeep. Do not edit.', '#include "art.h"', '']
    def pal_arr(name, pals):
        vals = [rgb15(*c) for p in pals for c in p]
        lines.append(f'const u16 {name}[256] = {{' + ','.join(f'0x{v:04X}' for v in vals) + '};')
    pal_arr('pal_bg', BG_PALS); pal_arr('pal_obj', OBJ_PALS)
    def tile_arr(name, tl):
        ws = [w for t in tl for w in enc(t)]
        lines.append(f'const u32 {name}[{len(ws)}] = {{')
        for i in range(0, len(ws), 8): lines.append('  ' + ','.join(f'0x{w:08X}' for w in ws[i:i + 8]) + ',')
        lines.append('};')
    tile_arr('tiles_world', world_tiles); tile_arr('tiles_ui', UI_TILES); tile_arr('tiles_obj', SPR)
    lines.append(f'const u16 metatiles[{len(METATILES)}][4] = {{' + ','.join('{' + ','.join(map(str, m)) + '}' for m in mt_index) + '};')
    open(os.path.join(OUT, 'src/art.c'), 'w').write('\n'.join(lines) + '\n')
    h = ['// Generated by tools/make_art.py. Do not edit.', '#ifndef ART_H', '#define ART_H', '#include "gba.h"',
         'extern const u16 pal_bg[256]; extern const u16 pal_obj[256];',
         f'extern const u32 tiles_world[{len(world_tiles) * 8}]; extern const u32 tiles_ui[{len(UI_TILES) * 8}]; extern const u32 tiles_obj[{len(SPR) * 8}];',
         f'extern const u16 metatiles[{len(METATILES)}][4];',
         f'#define WORLD_TILE_COUNT {len(world_tiles)}', f'#define UI_TILE_COUNT {len(UI_TILES)}', f'#define OBJ_TILE_COUNT {len(SPR)}',
         f'#define UI_FONT {FONT_BASE}', f'#define UI_FONTT {FONTT_BASE}']
    for i, (name, _) in enumerate(METATILES): h.append(f'#define MT_{name} {i}')
    h.append(f'#define MT_COUNT {len(METATILES)}')
    for k, v in UI_NAMES.items(): h.append(f'#define UI_{k} {v}')
    for k, v in SPR_NAMES.items(): h.append(f'#define SPR_{k} {v}')
    h.append('#endif')
    open(os.path.join(OUT, 'src/art.h'), 'w').write('\n'.join(h) + '\n')
    # preview
    from PIL import Image
    def render(tiles, pal, cols=16):
        rows = (len(tiles) + cols - 1) // cols
        img = Image.new('RGB', (cols * 8, rows * 8), (40, 0, 40))
        for i, t in enumerate(tiles):
            for y in range(8):
                for x in range(8):
                    c = int(t[y, x])
                    if c: img.putpixel(((i % cols) * 8 + x, (i // cols) * 8 + y), pal[c])
        return img
    mts = Image.new('RGB', (len(METATILES) * 18, 18), (40, 0, 40))
    for i, (n, cv) in enumerate(METATILES):
        for y in range(16):
            for x in range(16): mts.putpixel((i * 18 + x, y), WORLD[int(cv.a[y, x])])
    os.makedirs(os.path.join(OUT, 'build'), exist_ok=True)
    mts.resize((mts.width * 3, mts.height * 3), Image.NEAREST).save(os.path.join(OUT, 'build/preview_world.png'))
    # sprites preview with appropriate palettes
    sheet = Image.new('RGB', (16 * 20, 16 * 8), (60, 40, 60)); xo = 0; yo = 0
    def put(name, w, h, pal):
        nonlocal xo, yo
        base = SPR_NAMES[name]
        for ty in range(h // 8):
            for tx in range(w // 8):
                t = SPR[base + ty * (w // 8) + tx]
                for y in range(8):
                    for x in range(8):
                        c = int(t[y, x])
                        if c: sheet.putpixel((xo + tx * 8 + x, yo + ty * 8 + y), pal[c])
        xo += w + 2
        if xo > sheet.width - 34: xo = 0; yo += 34
    for k, pal in (('V', HERO_V), ('A', HERO_A), ('S', HERO_S)):
        for f in ('down', 'up', 'side'):
            for s in '01A': put(f'HERO{k}_{f}_{s}', 16, 16, pal)
    for m in ('RAT', 'MINER', 'IMP', 'CRAWLER'):
        put(m + '0', 16, 16, MON_N); put(m + '1', 16, 16, MON_C)
    put('WARDEN0', 32, 32, MON_B)
    for k in ICONS: put(k, 8, 8, ITEM_PALS[1])
    for k in FXS: put(k, 8, 8, FX)
    put('PORTAL0', 16, 16, FX); put('CHEST0', 16, 16, ITEM_PALS[0]); put('NPC_HEALER', 16, 16, NPC_H); put('NPC_SMITH', 16, 16, NPC_S); put('NPC_STASH', 16, 16, NPC_K)
    sheet.resize((sheet.width * 3, sheet.height * 3), Image.NEAREST).save(os.path.join(OUT, 'build/preview_sprites.png'))
    print('world tiles', len(world_tiles), 'ui tiles', len(UI_TILES), 'obj tiles', len(SPR))

emit()

#!/usr/bin/env python3
"""Fast Python model of Cinderdeep's combat and loot numbers (mirrors src/actors.c, src/items.c).
Prints hits to kill per floor and class, boss fight length estimates, and Monte Carlo loot counts."""
import random, math, json, sys

MON = {'rat': (7, 1, 3), 'miner': (20, 3, 6), 'imp': (12, 2, 4), 'crawler': (40, 4, 8),
       'bat': (6, 2, 3), 'shaman': (16, 2, 4), 'brute': (48, 4, 8), 'lurker': (22, 4, 7), 'spitter': (18, 2, 5)}
FLOOR_MONS = {1: ['rat', 'miner', 'bat'], 2: ['rat', 'miner', 'imp', 'bat', 'lurker'], 3: ['miner', 'imp', 'crawler', 'shaman', 'lurker', 'spitter'],
              4: ['imp', 'crawler', 'brute', 'shaman', 'spitter']}
WARDEN_HP = 2000
DIFFS = ['normal', 'veteran', 'inferno']
DHP = [100, 125, 150]; WHP = [100, 300, 600]

def mon_hp(base, f, kind='normal'):
    hp = base * (100 + 45 * (f - 1)) // 100
    return hp * {'normal': 1, 'champion': 2.5, 'elite': 4}[kind]

def vanguard(level, f, gear_bonus=0):
    might = 10 + 2 * (level - 1)
    wlo, whi = (6, 11) if f >= 3 else (3, 6)
    pct = 100 + might * 3 + gear_bonus
    basic = (wlo + whi) / 2 * pct / 100
    cleave_pts = min(5, 1 + level // 4)
    return dict(basic=basic, skill=basic * (120 + 20 * cleave_pts) / 100, swing_s=22 / 60)

def ashcaller(level, f, gear_bonus=0):
    will = 10 + 2 * (level - 1)
    spell = 100 + (25 if f >= 3 else 15) + will * 3 + gear_bonus
    pts = min(5, 1 + level // 3)
    wlo, whi = (2, 6) if f >= 3 else (1, 4)
    basic = (wlo + whi) / 2 * (100 + will * 2) / 100
    bolt = ((5 + 3 * (pts - 1)) + (9 + 3 * (pts - 1))) / 2 * spell / 100
    return dict(basic=basic, skill=bolt, swing_s=24 / 60)

def stalker(level, f, gear_bonus=0):
    agi = 10 + 2 * (level - 1)
    wlo, whi = (4, 10) if f >= 3 else (2, 6)
    pct = 100 + agi * 3 + gear_bonus
    basic = (wlo + whi) / 2 * pct / 100 * (1 + min(60, agi // 4 + 5 * min(5, level // 3)) / 100)
    pts = min(5, 1 + level // 3)
    return dict(basic=basic, skill=basic * (130 + 15 * pts) / 100, swing_s=14 / 60)

def ttk_table(levels):
    out = []
    for f in range(1, 5):
        L = levels[f]
        for name, fn in (('vanguard', vanguard), ('ashcaller', ashcaller), ('stalker', stalker)):
            p = fn(L, f)
            for m in FLOOR_MONS[f]:
                hp = mon_hp(MON[m][0], f)
                out.append(dict(floor=f, level=L, cls=name, monster=m, hp=round(hp), basic_hits=math.ceil(hp / p['basic']), skill_hits=math.ceil(hp / p['skill']),
                                champ_skill_hits=math.ceil(mon_hp(MON[m][0], f, 'champion') / p['skill'])))
    return out

def boss(levels):
    res = {}
    for name, fn in (('vanguard', vanguard), ('ashcaller', ashcaller), ('stalker', stalker)):
        p = fn(levels[5], 4, gear_bonus=30)
        dps = p['skill'] / p['swing_s'] * 0.6  # 60% uptime: dodging slams, fire rings and imps
        res[name] = round(WARDEN_HP / dps)
    return res

def loot_mc(kills_per_floor=(30, 32, 36, 36), runs=20000, mf=0, seed=1):
    rng = random.Random(seed)
    tot = [0, 0, 0, 0]; magicplus = []
    for _ in range(runs):
        got = [0, 0, 0, 0]
        for f, k in enumerate(kills_per_floor):
            for i in range(k):
                q = 2 if i == 0 else (1 if rng.random() < 0.15 else 0)  # one elite leader per floor, some champions
                r = rng.randrange(10000); b = 100 + mf
                relic, rare, magic, common = 14 * b // 100, 110 * b // 100, 625 * b // 100, 1667
                if q == 1: relic *= 2; rare *= 2; magic *= 2
                if q == 2: relic, rare, magic = 250, 2500, 10000
                if r < relic: got[3] += 1
                elif r < relic + rare: got[2] += 1
                elif r < relic + rare + magic: got[1] += 1
                elif r < relic + rare + magic + common: got[0] += 1
            for c in range(rng.randint(2, 3)):  # chests: two rolls at triple rates, always an item
                for _ in range(2):
                    r = rng.randrange(10000)
                    if r < 28: got[3] += 1
                    elif r < 28 + 220: got[2] += 1
                    elif r < 28 + 220 + 1250: got[1] += 1
                    else: got[0] += 1
        for i in range(4): tot[i] += got[i]
        magicplus.append(got[1] + got[2] + got[3])
    magicplus.sort()
    return dict(mean=[round(t / runs, 2) for t in tot], magic_plus_p10=magicplus[runs // 10], magic_plus_median=magicplus[runs // 2], magic_plus_p90=magicplus[9 * runs // 10],
                relics_per_run=round(tot[3] / runs, 3))

# ---- difficulties: monster level is floor + 5 per difficulty; gear past floor 5 scales with item level ----
def weapon(cls, ef):
    tiers = {0: [(3, 6), (6, 11), (10, 17), (15, 25)], 1: [(1, 4), (2, 6), (4, 9), (6, 12)], 2: [(2, 6), (4, 10), (7, 15), (10, 21)]}
    t = 0 if ef <= 2 else 1 if ef <= 4 else 2 if ef <= 8 else 3
    sc = (100 + 8 * (ef - 5)) / 100 if ef > 5 else 1
    lo, hi = tiers[cls][t]
    spell = [15, 25, 40, 55][t]
    return lo * sc, hi * sc, spell

def hero_dps(cls, level, ef, gear=30):
    lo, hi, spell = weapon(cls, ef)
    pts = min(5, 1 + level // 3)
    if cls == 0:
        pct = 100 + (10 + 2 * (level - 1)) * 3 + gear
        return (lo + hi) / 2 * pct / 100 * (120 + 20 * pts) / 100 / (22 / 60)
    if cls == 1:
        will = 10 + 2 * (level - 1); sp = 100 + spell + will * 3 + gear + (10 * max(0, level - 11) // 2 if level >= 12 else 0)
        return ((5 + 3 * (pts - 1)) + (9 + 3 * (pts - 1))) / 2 * sp / 100 / (24 / 60)
    agi = 10 + 2 * (level - 1); pct = 100 + agi * 3 + gear
    return (lo + hi) / 2 * pct / 100 * (130 + 15 * pts) / 100 * (1 + min(60, agi // 4 + 25) / 100) / (14 / 60)

def difficulty_table(levels_by_diff):
    out = []
    for d, name in enumerate(DIFFS):
        for f in (1, 4):
            ef = f + 5 * d; L = levels_by_diff[name][f]
            for cls, cn in enumerate(('vanguard', 'ashcaller', 'stalker')):
                dps = hero_dps(cls, L, ef)
                for m in FLOOR_MONS[f]:
                    hp = MON[m][0] * (100 + 45 * (ef - 1)) / 100 * DHP[d] / 100
                    out.append(dict(difficulty=name, floor=f, level=L, cls=cn, monster=m, hp=round(hp), seconds_to_kill=round(hp / dps, 2)))
        L = levels_by_diff[name][5]; ef = 5 + 5 * d
        for cls, cn in enumerate(('vanguard', 'ashcaller', 'stalker')):
            out.append(dict(difficulty=name, floor=5, level=L, cls=cn, monster='warden', hp=WARDEN_HP * WHP[d] // 100,
                            seconds_to_kill=round(WARDEN_HP * WHP[d] / 100 / (hero_dps(cls, L, ef) * 0.6))))
    return out

if __name__ == '__main__':
    levels = {1: 1, 2: 3, 3: 5, 4: 7, 5: 11}
    if len(sys.argv) > 1: levels.update({int(k): v for k, v in json.loads(sys.argv[1]).items()})
    lbd = dict(normal={1: 1, 4: 7, 5: 10}, veteran={1: 11, 4: 15, 5: 18}, inferno={1: 19, 4: 23, 5: 26})
    print(json.dumps(dict(levels=levels, ttk=ttk_table(levels), boss_seconds=boss(levels), loot=loot_mc(),
                          difficulty_levels=lbd, difficulty=difficulty_table(lbd)), indent=1))

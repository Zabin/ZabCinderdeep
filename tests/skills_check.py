"""Casts every active skill of the fourth tree in real play: a careful bot plays Veteran while the skill under test
is forced onto the B button (written into the hero's memory), and the check counts casts and damage.
Usage: python3 tests/skills_check.py"""
import sys, os, random, json
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'harness'))
from run_bots import boot, K
from bots import PROFILES
from multiprocessing import Pool
ROM = 'build/cinderdeep.gba'
SKILL_OFF, SKILLB_OFF = 32, 44   # offsets in the Player struct (see src/common.h)
TESTS = [(0, 9, 'War Cry'), (0, 11, 'Avalanche'), (1, 10, 'Ember Orbit'), (1, 11, 'Cataclysm'), (2, 9, 'Venom Arrow'), (2, 10, 'Hawk Call'), (2, 11, 'Volley')]

def job(t):
    cls, s, name = t
    e = boot(ROM, 2000 + cls * 10 + s, 1, 20)
    bot = PROFILES['careful'](e, random.Random(s), cls); bot.spend_skill = lambda hk: False
    hk = e.hooks(); dmg0 = None
    for i in range(int(6 * 3600 / K)):
        if hk['mode_name'] == 'dungeon' and hk['player_addr']:
            e.write8(hk['player_addr'] + SKILL_OFF + s, 3); e.write8(hk['player_addr'] + SKILLB_OFF, s)
            if dmg0 is None: dmg0 = hk['dmg_dealt']
        if bot.macro:
            keys, n = bot.macro[0]
            if n <= K: bot.macro.pop(0)
            else: bot.macro[0] = (keys, n - K)
        else: keys = bot.step(hk) or 0
        e.set_keys(keys); e.run(K); hk = e.hooks()
    return dict(cls=cls, skill=name, casts=hk['c%d' % s], damage=hk['dmg_dealt'] - (dmg0 or 0), kills=hk['kills'], errors=hk['err_flags'])

if __name__ == '__main__':
    with Pool(4) as p: res = p.map(job, TESTS)
    for r in res: print(r)
    ok = all(r['casts'] > 0 and r['errors'] == 0 for r in res)
    json.dump(res, open('playtest/skills_check.json', 'w'), indent=1)
    print('all new skills cast without errors:', ok)

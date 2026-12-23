"""Plays a careful bot and saves screenshots of gameplay and menus (2x size) for the README.
Usage: python3 tools/screens.py CLASS SEED OUTDIR [menus] [DIFF LEVEL]
DIFF and LEVEL use the ROM's test start to begin on Veteran (1) or Inferno (2) at that level."""
import sys, os, random
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'harness'))
from run_bots import boot, K
from bots import PROFILES
from emu import KEY
from PIL import Image
cls = int(sys.argv[1]); seed = int(sys.argv[2]); out = sys.argv[3]; menus = len(sys.argv) > 4 and sys.argv[4] == 'menus'
diff = int(sys.argv[5]) if len(sys.argv) > 6 else 0; level = int(sys.argv[6]) if len(sys.argv) > 6 else 0
CN = ['vanguard', 'ashcaller', 'stalker'][cls] + ['', '-veteran', '-inferno'][diff]
MON_NAMES = {5: 'bat', 6: 'shaman', 7: 'brute', 8: 'lurker', 9: 'spitter'}
os.makedirs(out, exist_ok=True)
e = boot('build/cinderdeep.gba', seed, diff, level)
waystone_done = not (menus and diff)
bot = PROFILES['careful'](e, random.Random(seed * 7 + cls), cls)
hk = e.hooks(); shots = set()
def save(name):
    if name in shots: return
    shots.add(name)
    e.screenshot().resize((480, 320), Image.NEAREST).save(os.path.join(out, name + '.png'))
def tap(k, n=1):
    for _ in range(n): e.press(k); e.run(2); e.press(); e.run(3)
smith_done = not menus
for i in range(40000):
    if bot.macro:
        keys, c = bot.macro[0]
        if c <= K: bot.macro.pop(0)
        else: bot.macro[0] = (keys, c - K)
    else: keys = bot.step(hk) or 0
    e.set_keys(keys); e.run(K); hk = e.hooks()
    m = hk['mode_name']
    if m == 'title' and menus: save('title')
    if m == 'class' and menus and not bot.macro:
        for _ in range(cls): pass
        save('class-select')
    if m == 'town' and hk['menu_name'] == 'none' and not smith_done and i > 20:
        bot.load_map(hk)
        k = bot.go(hk, [(23, 6)])
        e.set_keys(k or 0); e.run(K)
        if bot.pcell(e.hooks()) == (23, 6):
            tap('A'); save('menu-smith'); tap('R'); save('menu-smith-sell'); tap('B'); smith_done = True
        hk = e.hooks(); continue
    if m == 'town' and hk['menu_name'] == 'none' and not waystone_done and i > 20:
        bot.load_map(hk)
        k = bot.go(hk, [(14, 8)])
        e.set_keys(k or 0); e.run(K)
        if e.hooks()['menu_name'] == 'waystone':
            e.press(); e.run(6); save('menu-waystone'); tap('B'); waystone_done = True
            if level >= 20: tap('START'); tap('R'); tap('R'); save('menu-skills-fourth-tree'); tap('B')
        hk = e.hooks(); continue
    if m == 'town' and hk['menu_name'] == 'none' and i > 20 and not diff: save('town')
    if hk['menu_name'] == 'healer' and menus: save('menu-healer')
    if m == 'dungeon' and hk['menu_name'] == 'none' and not bot.macro:
        ms = e.monsters(hk)
        close = [mm for mm in ms if abs(mm['x'] - hk['px']) < 80 and abs(mm['y'] - hk['py']) < 56]
        f = hk['floor']
        if len(close) >= 3 and f < 5: save('%s-floor%d' % (CN, f))
        if any(mm['flags'] & 4 for mm in close): save('%s-elite' % CN)
        for mm in close:
            if mm['type'] in MON_NAMES and not mm['flags'] & 64 and abs(mm['x'] - hk['px']) < 60 and abs(mm['y'] - hk['py']) < 40:
                save('monster-' + MON_NAMES[mm['type']])
        if f == 5 and any(mm['type'] == 4 and mm['hp'] < 0.7 * mm['hpmax'] and abs(mm['x'] - hk['px']) < 100 and abs(mm['y'] - hk['py']) < 70 for mm in ms): save('%s-boss' % CN)
        if menus and hk['bag_count'] >= 5 and 'menu-bag' not in shots and not any(abs(mm['x'] - hk['px']) < 140 and abs(mm['y'] - hk['py']) < 140 for mm in ms):
            tap('START'); tap('DOWN', 8); save('menu-bag'); tap('R'); save('menu-hero'); tap('R'); save('menu-skills'); tap('B')
            tap('SELECT'); save('menu-map'); tap('B')
    if m == 'victory': e.run(4); save('victory' + ['', '-veteran', '-inferno'][diff]); break
print(sorted(shots))

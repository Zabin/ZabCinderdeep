"""Plays a careful bot and captures screenshots of key moments for the report."""
import sys, os, random
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'harness'))
from run_bots import boot, K
from bots import PROFILES
from PIL import Image
cls = int(sys.argv[1]) if len(sys.argv) > 1 else 0
seed = int(sys.argv[2]) if len(sys.argv) > 2 else 1260
e = boot('build/cinderdeep.gba', seed)
bot = PROFILES['careful'](e, random.Random(seed * 7 + cls), cls)
hk = e.hooks(); shots = {}
def grab(name):
    if name not in shots: shots[name] = e.screenshot()
for i in range(30000):
    if bot.macro:
        keys, c = bot.macro[0]
        if c <= K: bot.macro.pop(0)
        else: bot.macro[0] = (keys, c - K)
    else: keys = bot.step(hk) or 0
    e.set_keys(keys); e.run(K); hk = e.hooks()
    if hk['mode_name'] == 'title': grab('title')
    if hk['mode_name'] == 'town' and hk['menu_name'] == 'none' and i > 30: grab('town')
    if hk['menu_name'] == 'healer': grab('healer')
    if hk['mode_name'] == 'dungeon' and hk['menu_name'] == 'none' and hk['nmon'] and not bot.macro:
        ms = e.monsters(hk)
        close = [m for m in ms if abs(m['x'] - hk['px']) < 70 and abs(m['y'] - hk['py']) < 50]
        if len(close) >= 3 and hk['floor'] >= 2: grab('fight%d' % hk['floor'])
        if any(m['flags'] & 4 for m in close): grab('elite')
        if hk['floor'] == 5 and 0 < hk['boss_hp'] < 2000: grab('boss')
    if hk['mode_name'] == 'dungeon' and hk['menu_name'] == 'none' and not bot.macro and hk['bag_count'] >= 4 and 'bag' not in shots and hk['nmon']:
        ms = e.monsters(hk)
        if not any(abs(m['x'] - hk['px']) < 120 and abs(m['y'] - hk['py']) < 120 for m in ms):
            e.press('START'); e.run(3); e.press(); e.run(3)
            for _ in range(7): e.press('DOWN'); e.run(2); e.press(); e.run(2)
            grab('bag'); e.press('R'); e.run(2); e.press(); e.run(3); grab('hero'); e.press('R'); e.run(2); e.press(); e.run(3); grab('skills')
            e.press('B'); e.run(2); e.press(); e.run(3)
            e.press('SELECT'); e.run(2); e.press(); e.run(3); grab('map'); e.press('B'); e.run(2); e.press(); e.run(3)
    if hk['mode_name'] == 'victory': e.run(4); grab('victory'); break
order = ['title', 'town', 'healer', 'fight2', 'fight3', 'elite', 'fight4', 'bag', 'skills', 'map', 'boss', 'victory']
got = [shots[n] for n in order if n in shots]
print('captured', [n for n in order if n in shots])
cols = 4; rows = (len(got) + cols - 1) // cols
W = Image.new('RGB', (cols * 244, rows * 164), (20, 20, 24))
for j, s in enumerate(got): W.paste(s, ((j % cols) * 244 + 2, (j // cols) * 164 + 2))
W = W.resize((W.width * 2, W.height * 2), Image.NEAREST)
out = sys.argv[3] if len(sys.argv) > 3 else 'build/screens.png'
W.save(out); print(out)

import sys, os
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'harness'))
from emu import Emu
e = Emu('build/cinderdeep.gba'); e.run(30); e.set_seed(777)
e.tap('START'); e.run(5); e.tap('RIGHT') if len(sys.argv) > 1 else None; e.tap('A'); e.run(10)
e.press('DOWN'); 
for i in range(200):
    e.run(1); h = e.hooks()
    if h['mode_name'] == 'dungeon': break
print(i, h['mode_name'], h['floor'], h['nmon'], h['px'], h['py'], 'entry', h['entry_x'], h['entry_y'], 'stairs', h['stairs_x'], h['stairs_y'])
e.press(); e.run(30); e.screenshot('build/shot_dungeon.png')
cells, w, hh = e.map_cells(h)
import collections; print(collections.Counter(cells))
for y in range(hh):
    print(''.join('#' if c in (0,4,5,6) else 'S' if c==7 else 'E' if c==8 else 'W' if c==9 else '.' for c in cells[y*w:(y+1)*w]))

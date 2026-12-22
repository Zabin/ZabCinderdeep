import sys, os
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'harness'))
from emu import Emu
e = Emu(sys.argv[1] if len(sys.argv) > 1 else 'build/cinderdeep.gba')
e.run(30); h = e.hooks(); print(hex(h['magic']), h['mode_name'], h['frame'])
e.screenshot('build/shot_title.png')
e.set_seed(12345)
e.tap('START'); e.run(5); print(e.hooks()['mode_name'])
e.screenshot('build/shot_class.png')
e.tap('A'); e.run(10); h = e.hooks(); print(h['mode_name'], h['hp'], h['hpmax'], h['px'], h['py'])
e.screenshot('build/shot_town.png')

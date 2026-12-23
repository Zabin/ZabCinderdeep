"""Save-state explorer: keeps a library of game states sorted by how unusual they are and keeps playing
from the rarest ones, so deep and odd situations get tested without a full playthrough each time.
Every burst is recorded (start state + inputs) so any failure replays exactly.
Usage: python3 harness/explore.py --minutes 20 --out playtest/explore"""
import sys, os, json, time, random, zlib, argparse, hashlib, base64, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu import Emu
from bots import PROFILES
from run_bots import ERR_BITS, K

def cell_of(hk):
    hpb = 0 if hk['hpmax'] <= 0 else min(3, hk['hp'] * 4 // hk['hpmax'])
    return (hk['mode_name'], hk['menu_name'], hk['floor'] if hk['mode_name'] == 'dungeon' else 0, hpb, hk['level'] // 2,
            min(5, hk['gold'] // 250), hk['bag_count'] // 4, hk['boss_phase'] if hk['floor'] == 5 else 0, hk['cls'],
            min(3, hk['nmon'] // 8), bool(hk['skillpts']), min(3, hk['lifepots'] // 2), hk['difficulty'])

def run_burst(e, policy, cls, rng, n):
    bot = PROFILES[policy](e, rng, cls)
    hk = e.hooks(); inputs = []; found = []; bad = None; last = hk['frame']; frozen = 0
    for i in range(n):
        if bot.macro:
            keys, cnt = bot.macro[0]
            if cnt <= K: bot.macro.pop(0)
            else: bot.macro[0] = (keys, cnt - K)
        else:
            keys = bot.step(hk) or 0
        e.set_keys(keys); e.run(K); inputs.append(keys)
        hk = e.hooks()
        if hk['magic'] != 0x4B484443: bad = 'hook block corrupted'; break
        if hk['frame'] == last:
            frozen += 1
            if frozen * K > 120: bad = 'game loop stopped'; break
        else: frozen = 0
        last = hk['frame']
        if hk['err_flags']:
            bad = ', '.join(v for b, v in ERR_BITS.items() if hk['err_flags'] & b); break
        found.append((cell_of(hk), i))
        if hk['mode_name'] == 'victory' and policy != 'masher': pass
    return hk, inputs, found, bad

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--rom', default=os.path.join(os.path.dirname(__file__), '..', 'build', 'cinderdeep.gba'))
    ap.add_argument('--minutes', type=float, default=10)
    ap.add_argument('--seed', type=int, default=1)
    ap.add_argument('--out', default='playtest/explore')
    a = ap.parse_args()
    rng = random.Random(a.seed)
    e = Emu(a.rom); e.run(20)
    archive = {}   # cell -> dict(state, visits, depth)
    broken = []
    t0 = time.time(); bursts = 0; frames = 0; timeline = []
    # seed the archive with a fresh game for each class
    # and a test start on Veteran and Inferno for each class, so the harder difficulties get explored too
    for cls in (0, 1, 2):
        for diff, level in ((0, 0), (1, 9), (2, 15)):
            e2 = Emu(a.rom); e2.run(20); e2.set_seed(1000 + cls + 10 * diff)
            if diff: e2.set_debug_start(diff, level)
            hk, inputs, found, bad = run_burst(e2, 'careful', cls, random.Random(cls + 10 * diff), 150)
            archive[cell_of(hk)] = dict(state=zlib.compress(e2.save_state(), 1), visits=0, born=0, cls=cls)
            e2.close()
    while time.time() - t0 < a.minutes * 60:
        cells = list(archive.items())
        weights = [(1.0 + 1.5 * c[2]) * (1 + 2 * (c[7] > 0)) / math.sqrt(1 + v['visits']) for c, v in cells]
        cell, ent = rng.choices(cells, weights)[0]
        ent['visits'] += 1
        start = zlib.decompress(ent['state'])
        e.load_state(start)
        policy = rng.choice(['careful', 'careful', 'rusher', 'looter', 'slow', 'masher'])
        hk, inputs, found, bad = run_burst(e, policy, ent['cls'], random.Random(rng.random()), rng.randint(60, 200))
        bursts += 1; frames += len(inputs) * K
        if bad:
            broken.append(dict(what=bad, cell=list(cell), policy=policy, after_frames=len(inputs) * K,
                               start_state_sha1=hashlib.sha1(start).hexdigest(),
                               repro=base64.b64encode(zlib.compress(start + b'INPUTS' + bytes(sum(([k & 255, k >> 8] for k in inputs), [])))).decode()[:0]))
            os.makedirs(os.path.join(a.out, 'broken'), exist_ok=True)
            open(os.path.join(a.out, 'broken', 'case%d.bin' % len(broken)), 'wb').write(zlib.compress(start) + b'|INPUTS|' + bytes(sum(([k & 255, k >> 8] for k in inputs), [])))
            continue
        # add new cells reached in this burst: save the state at the end of the burst for the last new cell
        new = {c for c, i in found if c not in archive}
        if new:
            st = zlib.compress(e.save_state(), 1)
            endc = cell_of(hk)
            for c in new:
                archive[c] = dict(state=st, visits=0, born=bursts, cls=ent['cls'])
        if bursts % 25 == 0:
            timeline.append([round((time.time() - t0) / 60, 1), len(archive), frames])
    deepest = sorted(archive.keys(), key=lambda c: (c[2], c[4], c[7]), reverse=True)[:5]
    cov = dict(modes=sorted({c[0] for c in archive}), menus=sorted({c[1] for c in archive}), floors=sorted({c[2] for c in archive}),
               boss_phases=sorted({c[7] for c in archive}), level_bands=sorted({c[4] * 2 for c in archive}), classes=sorted({c[8] for c in archive}),
               low_life_cells=sum(1 for c in archive if c[3] == 0), bag_bands=sorted({c[6] * 4 for c in archive}),
               difficulties=sorted({c[12] for c in archive}))
    rep = dict(game='cinderdeep', rom_sha1=hashlib.sha1(open(a.rom, 'rb').read()).hexdigest(), minutes_wall=round((time.time() - t0) / 60, 1),
               minutes_played=round(frames / 3600, 1), bursts=bursts, cells=len(archive), coverage=cov, deepest=[list(c) for c in deepest],
               broken=broken, timeline=timeline)
    os.makedirs(a.out, exist_ok=True)
    json.dump(rep, open(os.path.join(a.out, 'report.json'), 'w'), indent=1)
    print(json.dumps({k: v for k, v in rep.items() if k != 'timeline'}, indent=1))

if __name__ == '__main__':
    main()

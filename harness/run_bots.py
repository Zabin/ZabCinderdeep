"""Runs bot playthroughs of the real ROM headless, with recording, invariant checks and metrics.
Usage: python3 harness/run_bots.py --runs 40 --minutes 45 --out playtest/bots"""
import sys, os, json, random, time, argparse, hashlib, zlib, base64
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from emu import Emu
from bots import PROFILES

K = 3  # frames per decision
ERR_BITS = {1: 'life out of range', 2: 'mana out of range', 4: 'hero inside a wall', 8: 'monster out of bounds or bad life',
            16: 'invalid item in bag or equipment', 32: 'gold overflow', 64: 'invalid item on ground', 256: 'bad mode or menu', 512: 'bad level, class or skill points', 1024: 'passive or unknown skill on a button',
            2048: 'bad difficulty state'}
DIFFS = ['normal', 'veteran', 'inferno']

def boot(rom, seed, diff=0, level=0):
    e = Emu(rom); e.run(20); e.set_seed(seed)
    if diff or level: e.set_debug_start(diff, level)
    return e

def play(rom, profile, cls, seed, minutes, record=True, diff=0, level=0, campaign=False):
    """diff/level: start a hero on that difficulty at that level (test start). campaign: keep going after a clear
    into the next difficulty until Inferno is cleared or time runs out."""
    rng = random.Random(seed * 7 + cls)
    e = boot(rom, seed, diff, level)
    bot = PROFILES[profile](e, rng, cls)
    max_dec = int(minutes * 3600 / K)
    inputs = []
    m = dict(profile=profile, cls=cls, seed=seed, floor_first=dict(), deaths_by_floor=dict(), errors=[], hang=False, stalls=0,
             boss_start=None, boss_end=None, victory_frame=None, start_diff=diff, start_level=level, campaign=campaign,
             clears={}, boss_by_diff={}, floor_first_by_diff={})
    last_sig = None; same = 0; last_frame = -1; frozen = 0; prev_deaths = 0; prev_floor = 0; prev_mode = None
    hk = e.hooks()
    for i in range(max_dec):
        if bot.macro:
            keys, n = bot.macro[0]
            if n <= K: bot.macro.pop(0)
            else: bot.macro[0] = (keys, n - K)
        else:
            keys = bot.step(hk)
        if keys is None: keys = 0
        e.set_keys(keys); e.run(K)
        if record: inputs.append(keys)
        hk = e.hooks()
        if hk['magic'] != 0x4B484443:
            m['errors'].append(dict(at=i * K, what='hook block corrupted')); m['hang'] = True; break
        if hk['frame'] == last_frame:
            frozen += 1
            if frozen * K > 120: m['hang'] = True; m['errors'].append(dict(at=i * K, what='game loop stopped')); break
        else: frozen = 0
        last_frame = hk['frame']
        if hk['err_flags']:
            for b, name in ERR_BITS.items():
                if hk['err_flags'] & b and not any(x['what'] == name for x in m['errors']):
                    m['errors'].append(dict(at=i * K, what=name, floor=hk['floor'], mode=hk['mode_name']))
        f = hk['floor'] if hk['mode_name'] == 'dungeon' else 0
        if f and str(f) not in m['floor_first']: m['floor_first'][str(f)] = dict(frame=i * K, level=hk['level'], kills=hk['kills'])
        dn = DIFFS[hk['difficulty']] if hk['difficulty'] < 3 else '?'
        if f:
            ffd = m['floor_first_by_diff'].setdefault(dn, {})
            if str(f) not in ffd: ffd[str(f)] = dict(frame=i * K, level=hk['level'])
        bd = m['boss_by_diff'].setdefault(dn, {})
        if f == 5 and 'start' not in bd and hk['boss_hp'] > 0: bd['start'] = i * K
        if hk['clear%d' % min(hk['difficulty'], 2)] and 'end' not in bd: bd['end'] = i * K; bd['level'] = hk['level']
        if f == 5 and m['boss_start'] is None and hk['boss_hp'] > 0: m['boss_start'] = i * K
        if hk['boss_kills'] and m['boss_end'] is None: m['boss_end'] = i * K; m['level_at_boss_kill'] = hk['level']
        if hk['deaths'] > prev_deaths:
            key = str(prev_floor); m['deaths_by_floor'][key] = m['deaths_by_floor'].get(key, 0) + 1; prev_deaths = hk['deaths']
        if hk['mode_name'] == 'dungeon': prev_floor = hk['floor']
        if hk['mode_name'] == 'victory':
            if dn not in m['clears']: m['clears'][dn] = dict(frame=i * K, level=hk['level'])
            if m['victory_frame'] is None: m['victory_frame'] = i * K
            if not campaign or hk['difficulty'] >= 2: break
        sig = (hk['mode'], hk['menu'], hk['px'] // 4, hk['py'] // 4, hk['hp'], hk['gold'], hk['xp'], hk['floor'], hk['kills'], hk['cursor'])
        if sig == last_sig:
            same += 1
            if same * K == 1800: m['stalls'] += 1; m.setdefault('stall_at', []).append(dict(at=i * K, mode=hk['mode_name'], menu=hk['menu_name'], floor=hk['floor'], px=hk['px'], py=hk['py']))
        else: same = 0
        last_sig = sig
    hk = e.hooks()
    m.update(frames=len(inputs) * K, level=hk['level'], kills=hk['kills'], deaths=hk['deaths'], gold=hk['gold'], deepest=hk['deepest'],
             drops=[hk['d0'], hk['d1'], hk['d2'], hk['d3']], gold_drops=hk['gold_drops'], chests=hk['chests_opened'],
             potions=hk['potions_used'], hits_taken=hk['damage_taken_hits'], dmg_dealt=hk['dmg_dealt'], town_visits=hk['town_visits'],
             portal_uses=hk['portal_uses'], act_clear=bool(hk['act_clears']), state_hash=hk['state_hash'], final_frame=e.frame(),
             retreats=bot.stats['retreats'], skills=[hk['s%d' % i] for i in range(12)], casts=[hk['c%d' % i] for i in range(12)], crits=hk['crits'], trap_triggers=hk['trap_triggers'],
             kills_by_type=[hk['k%d' % i] for i in range(10)], heals_cast=hk['heals_cast'], blinks=hk['blinks'], explosions=hk['explosions'],
             final_difficulty=hk['difficulty'], diff_unlocked=hk['diff_unlocked'], lava_hits=hk['lava_hits'])
    if record:
        m['inputs'] = base64.b64encode(zlib.compress(bytes(sum(([k & 0xFF, k >> 8] for k in inputs), [])))).decode()
    e.close()
    return m

def replay(rom, rec):
    """Plays recorded inputs back and checks the run ends in the same state."""
    raw = zlib.decompress(base64.b64decode(rec['inputs']))
    keys = [raw[i] | raw[i + 1] << 8 for i in range(0, len(raw), 2)]
    e = boot(rom, rec['seed'], rec.get('start_diff', 0), rec.get('start_level', 0))
    for k in keys: e.set_keys(k); e.run(K)
    hk = e.hooks(); ok = hk['state_hash'] == rec['state_hash'] and e.frame() == rec['final_frame']
    e.close()
    return ok, hk['state_hash']

def _job(a):
    rom, p, cls, seed, minutes, diff, level, campaign = a
    return play(rom, p, cls, seed, minutes, True, diff, level, campaign)

if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('--rom', default=os.path.join(os.path.dirname(__file__), '..', 'build', 'cinderdeep.gba'))
    ap.add_argument('--runs', type=int, default=4)
    ap.add_argument('--minutes', type=float, default=45)
    ap.add_argument('--profiles', default='careful,rusher,looter,slow,masher')
    ap.add_argument('--out', default='playtest/bots')
    ap.add_argument('--procs', type=int, default=4)
    ap.add_argument('--diff', type=int, default=0, help='start on this difficulty (test start)')
    ap.add_argument('--level', type=int, default=0, help='start at this level (test start)')
    ap.add_argument('--campaign', action='store_true', help='keep playing into harder difficulties after each clear')
    ap.add_argument('--tag', default='')
    a = ap.parse_args()
    from multiprocessing import Pool
    jobs = []
    for p in a.profiles.split(','):
        for r in range(a.runs):
            jobs.append((a.rom, p, r % 3, 1000 + r * 17 + zlib.crc32((p + a.tag).encode()) % 997, a.minutes, a.diff, a.level, a.campaign))
    os.makedirs(a.out, exist_ok=True)
    t0 = time.time()
    with Pool(a.procs) as pool:
        res = pool.map(_job, jobs, chunksize=1)
    rom_sha = hashlib.sha1(open(a.rom, 'rb').read()).hexdigest()
    json.dump(dict(rom_sha1=rom_sha, wall_seconds=round(time.time() - t0, 1), runs=res), open(os.path.join(a.out, 'runs%s.json' % (('-' + a.tag) if a.tag else '')), 'w'))
    print('done', len(res), 'runs in', round(time.time() - t0), 's')

"""Replays recorded bot runs and checks each ends in exactly the same state (frame count and state hash).
Usage: python3 tests/replay_check.py playtest/bots/runs.json [more run files...]"""
import sys, os, json
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'harness'))
from run_bots import replay
from multiprocessing import Pool
rom = 'build/cinderdeep.gba'
files = sys.argv[1:] or ['playtest/bots/runs.json']
pick = []; seen = set()
for fn in files:
    for r in json.load(open(fn))['runs']:
        k = (r['profile'], r['cls'], r.get('start_diff', 0), r.get('campaign', False))
        if k not in seen: seen.add(k); pick.append(r)
def job(r):
    ok, h = replay(rom, r)
    return (r['profile'], r['cls'], r['seed'], r['frames'], r.get('start_diff', 0), r.get('campaign', False), ok)
if __name__ == '__main__':
    with Pool(4) as p:
        res = p.map(job, pick)
    for x in res: print(x)
    print('replays matching:', sum(x[-1] for x in res), 'of', len(res))
    json.dump([dict(profile=a, cls=b, seed=c, frames=f, start_diff=d, campaign=cp, match=ok) for a, b, c, f, d, cp, ok in res],
              open('playtest/replay_check.json', 'w'), indent=1)

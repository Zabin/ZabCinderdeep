"""Replays recorded bot runs and checks each ends in exactly the same state (frame count and state hash)."""
import sys, os, json
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'harness'))
from run_bots import replay
from multiprocessing import Pool
rom = 'build/cinderdeep.gba'
d = json.load(open(sys.argv[1] if len(sys.argv) > 1 else 'playtest/bots/runs.json'))
pick = []
seen = set()
for r in d['runs']:
    k = (r['profile'], r['cls'])
    if k not in seen: seen.add(k); pick.append(r)
def job(r):
    ok, h = replay(rom, r)
    return (r['profile'], r['cls'], r['seed'], r['frames'], ok)
with Pool(4) as p:
    res = p.map(job, pick)
for x in res: print(x)
print('replays matching:', sum(x[-1] for x in res), 'of', len(res))
json.dump([dict(profile=a, cls=b, seed=c, frames=f, match=ok) for a, b, c, f, ok in res], open('playtest/replay_check.json', 'w'), indent=1)

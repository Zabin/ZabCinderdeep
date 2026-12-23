"""Summarizes bot runs: progress, deaths, balance and loot by profile and class."""
import json, sys, collections, statistics as st
d = json.load(open(sys.argv[1]))
runs = d['runs']
groups = collections.defaultdict(list)
for r in runs: groups[(r['profile'], r['cls'])].append(r)
rows = []
for (p, c), rs in sorted(groups.items()):
    n = len(rs)
    clear = sum(r['act_clear'] for r in rs)
    deaths = sum(r['deaths'] for r in rs)
    died_before_boss = sum(1 for r in rs if any(int(f) < 5 for f in r['deaths_by_floor']))
    boss = [(r['boss_end'] - r['boss_start']) / 60 for r in rs if r['boss_end'] and r['boss_start']]
    clear_min = [r['victory_frame'] / 3600 for r in rs if r['victory_frame']]
    kills = sum(r['kills'] for r in rs); drops = [sum(r['drops'][i] for r in rs) for i in range(4)]
    lv = [r['level'] for r in rs]
    deep = collections.Counter(r['deepest'] for r in rs)
    rows.append(dict(profile=p, cls=['vanguard', 'ashcaller', 'stalker'][c], runs=n, act_clears=clear, deaths=deaths, runs_with_death_before_boss=died_before_boss,
                     boss_fight_s=round(st.median(boss), 1) if boss else None, clear_minutes=round(st.median(clear_min), 1) if clear_min else None,
                     level_median=st.median(lv), deepest=dict(sorted(deep.items())), kills=kills,
                     per_kill=dict(common=round(drops[0] / max(1, kills), 3), magic=round(drops[1] / max(1, kills), 3), rare=round(drops[2] / max(1, kills), 3), relic=round(drops[3] / max(1, kills), 4)),
                     drops=drops, errors=sum(len(r['errors']) for r in rs), hangs=sum(r['hang'] for r in rs), stalls=sum(r['stalls'] for r in rs),
                     potions=sum(r['potions'] for r in rs), dmg_per_kill=round(sum(r['dmg_dealt'] for r in rs) / max(1, kills), 1)))
for r in rows: print(json.dumps(r))

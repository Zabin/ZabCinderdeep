#!/usr/bin/env python3
"""Builds PLAYTEST.md and its charts (docs/playtest/*.png) from the playtest results in playtest/.
Run after the bots, explorer and replay check:  python3 tools/playtest_report.py"""
import json, os, statistics as st, collections, datetime, hashlib
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
P = lambda *a: os.path.join(ROOT, *a)
SLOTS = ['#257de0', '#f47230', '#00b894']          # categorical slots 1-3 (validated palette)
TEXT, TEXT2, GRID = '#191919', '#666666', '#e6e6e6'
CLASSES = ['vanguard', 'ashcaller', 'stalker']
PROFILES = ['careful', 'looter', 'slow', 'rusher', 'masher']
PNAME = dict(careful='Careful', looter='Looter', slow='Slow learner', rusher='Rusher', masher='Masher')

runs = json.load(open(P('playtest', 'bots', 'runs.json')))
extra = {t: json.load(open(P('playtest', 'bots', f'runs-{t}.json'))) for t in ('veteran', 'inferno', 'campaign') if os.path.exists(P('playtest', 'bots', f'runs-{t}.json'))}
all_runs = runs['runs'] + [r for d in extra.values() for r in d['runs']]
DIFFS = ['normal', 'veteran', 'inferno']
MON_NAMES = ['Ash Rat', 'Hollow Miner', 'Cinder Imp', 'Slag Crawler', 'Kiln Warden', 'Ember Bat', 'Ash Shaman', 'Magma Brute', 'Tunnel Lurker', 'Slag Spitter']
NEW_SKILLS = {0: ['War Cry', 'Iron Will', 'Avalanche'], 1: ['Kiln Heart', 'Ember Orbit', 'Cataclysm'], 2: ['Venom Arrow', 'Hawk Call', 'Volley']}
explore = json.load(open(P('playtest', 'explore', 'report.json')))
replay = json.load(open(P('playtest', 'replay_check.json')))
model = json.load(open(P('playtest', 'model.json')))
findings = json.load(open(P('playtest', 'findings.json')))
rom_sha = hashlib.sha1(open(P('build', 'cinderdeep.gba'), 'rb').read()).hexdigest()

groups = collections.defaultdict(list)
for r in runs['runs']: groups[(r['profile'], r['cls'])].append(r)

def style(ax, title, ylabel):
    ax.set_title(title, loc='left', fontsize=12, color=TEXT, pad=12)
    ax.set_ylabel(ylabel, color=TEXT2, fontsize=10)
    for s in ('top', 'right', 'left'): ax.spines[s].set_visible(False)
    ax.spines['bottom'].set_color(TEXT2)
    ax.tick_params(colors=TEXT2, labelsize=9, length=0)
    ax.yaxis.grid(True, color=GRID, linewidth=1); ax.set_axisbelow(True)

def grouped(values, title, ylabel, fname, band=None, pct=False, profiles=PROFILES, missing='0%'):
    fig, ax = plt.subplots(figsize=(7.2, 3.9), dpi=150)
    w = 0.26
    top = 105 if pct else max([v for v in values.values()] + [band[1] if band else 0]) * 1.1
    for ci, c in enumerate(CLASSES):
        for i, p in enumerate(profiles):
            x = i + (ci - 1) * (w + 0.02); y = values.get((p, ci))
            if y: ax.bar(x, y, width=w, color=SLOTS[ci], zorder=3, label=c.capitalize() if i == 0 else None)
            else: ax.text(x, top * 0.01, missing, ha='center', va='bottom', fontsize=7, color=TEXT2, rotation=90)
        if not any(values.get((p, ci)) for p in profiles[:1]): ax.bar(0, 0, color=SLOTS[ci], label=c.capitalize())
    if band:
        ax.axhspan(band[0], band[1], color='#00b894', alpha=0.12, zorder=1)
        ax.text(-0.45, band[1], f'target {band[0]} to {band[1]} s', color=TEXT2, fontsize=8, va='bottom')
    ax.set_xticks(range(len(profiles))); ax.set_xticklabels([PNAME[p] for p in profiles])
    ax.set_ylim(0, top)
    if pct: ax.yaxis.set_major_formatter(matplotlib.ticker.PercentFormatter())
    style(ax, title, ylabel)
    fig.legend(frameon=False, fontsize=9, ncol=3, loc='lower center', labelcolor=TEXT)
    fig.tight_layout(rect=(0, 0.07, 1, 1)); fig.savefig(P('docs', 'playtest', fname)); plt.close(fig)

os.makedirs(P('docs', 'playtest'), exist_ok=True)
clear = {k: 100 * sum(r['act_clear'] for r in v) / len(v) for k, v in groups.items()}
grouped(clear, 'Act 1 clears within 45 minutes of play', 'runs that cleared', 'clears.png', pct=True)
boss = {}
for k, v in groups.items():
    b = [(r['boss_end'] - r['boss_start']) / 60 for r in v if r['boss_end'] and r['boss_start']]
    if b: boss[k] = min(st.median(b), 600)
grouped(boss, 'Kiln Warden fight length, median', 'seconds (capped at 600)', 'boss.png', band=(45, 90), profiles=PROFILES[:4], missing='never beaten')

def diff_chart():
    fig, axes = plt.subplots(1, 2, figsize=(7.2, 3.6), dpi=150)
    for ax, (metric, title, ylabel) in zip(axes, (('clear', 'Clears by difficulty', 'runs that cleared'), ('boss', 'Warden fight, median', 'seconds'))):
        w = 0.26
        for ci, c in enumerate(CLASSES):
            for di, d in enumerate(DIFFS):
                rs = runs['runs'] if d == 'normal' else extra.get(d, {}).get('runs', [])
                rs = [r for r in rs if r['cls'] == ci and r['profile'] in ('careful', 'looter', 'slow', 'rusher')]
                if not rs: continue
                if metric == 'clear': y = 100 * sum(r['act_clear'] for r in rs) / len(rs)
                else:
                    b = [(r['boss_end'] - r['boss_start']) / 60 for r in rs if r['boss_end'] and r['boss_start']]
                    y = st.median(b) if b else 0
                ax.bar(di + (ci - 1) * (w + 0.02), y, width=w, color=SLOTS[ci], zorder=3, label=c.capitalize() if di == 0 and metric == 'clear' else None)
        ax.set_xticks(range(3)); ax.set_xticklabels([d.capitalize() for d in DIFFS])
        if metric == 'clear': ax.set_ylim(0, 105); ax.yaxis.set_major_formatter(matplotlib.ticker.PercentFormatter())
        style(ax, title, ylabel)
    fig.legend(frameon=False, fontsize=9, ncol=3, loc='lower center', labelcolor=TEXT)
    fig.tight_layout(rect=(0, 0.08, 1, 1)); fig.savefig(P('docs', 'playtest', 'difficulty.png')); plt.close(fig)
if extra: diff_chart()

def fmt(x, nd=1): return '-' if x is None else (f'{x:.{nd}f}' if isinstance(x, float) else str(x))
L = []
total = len(all_runs)
errs = sum(len(r['errors']) for r in all_runs); hangs = sum(r['hang'] for r in all_runs); stalls = sum(r['stalls'] for r in all_runs)
game_hours = sum(r['frames'] for r in all_runs) / 216000
rep_ok = sum(x['match'] for x in replay)
L += ['# Cinderdeep playtest report', '',
      f'Generated {datetime.date.today().isoformat()} by `tools/playtest_report.py` for ROM `{rom_sha[:12]}` '
      f'({"matches" if rom_sha == runs["rom_sha1"] else "differs from"} the ROM the bots played).', '',
      f'**{total} bot playthroughs, {explore["minutes_played"]:.0f} minutes of explorer play: '
      f'{errs} invariant errors, {hangs} hangs, {stalls} stalls, {len(explore["broken"])} broken explorer states, and {rep_ok} of {len(replay)} recorded runs replay exactly.**', '',
      '| Check | Result |', '| --- | --- |',
      f'| Bot runs on Normal (5 bot styles x 3 heroes, up to 45 min each) | {len(runs["runs"])} |',
      f'| Bot runs started on Veteran / Inferno, and full campaigns | {len(extra.get("veteran", {}).get("runs", []))} / {len(extra.get("inferno", {}).get("runs", []))}, {len(extra.get("campaign", {}).get("runs", []))} |',
      f'| Game time played by bots | {game_hours:.1f} hours |',
      f'| Invariant errors caught by the ROM | {errs} |', f'| Game loop stopped (crash or hang) | {hangs} |', f'| Stalls (no change for 30 s while pressing buttons) | {stalls} |',
      f'| Explorer bursts / distinct states | {explore["bursts"]} / {explore["cells"]} |', f'| Explorer broken states | {len(explore["broken"])} |',
      f'| Replays matching the recorded end state | {rep_ok} of {len(replay)} |', '',
      '## Normal: progress by bot and hero', '', '![Act clears](docs/playtest/clears.png)', '',
      '| Bot | Hero | Clears | Deaths | Runs with a death before the boss | Level at end, median | Clear time, median (game minutes) |',
      '| --- | --- | --- | --- | --- | --- | --- |']
for p in PROFILES:
    for ci, c in enumerate(CLASSES):
        v = groups.get((p, ci), [])
        if not v: continue
        cm = [r['victory_frame'] / 3600 for r in v if r['victory_frame']]
        dbb = sum(1 for r in v if any(int(f) < 5 for f in r['deaths_by_floor']))
        L.append(f'| {PNAME[p]} | {c.capitalize()} | {sum(r["act_clear"] for r in v)} of {len(v)} | {sum(r["deaths"] for r in v)} | {dbb} | {st.median([r["level"] for r in v])} | {fmt(st.median(cm) if cm else None)} |')
L += ['', 'The Masher presses random buttons as a fuzz test; it is not expected to progress past floor 1.', '',
      '## Boss fight', '', '![Boss fight length](docs/playtest/boss.png)', '',
      'Times run from the first frame the boss is on screen to its death, so they include retreats to town and deaths. '
      f'The numbers model expects about {model["boss_seconds"]["vanguard"]} s for a Vanguard, {model["boss_seconds"]["ashcaller"]} s for an Ashcaller and {model["boss_seconds"]["stalker"]} s for a Stalker in a clean fight.', '']
if extra:
    L += ['## Difficulties', '',
          'Beating the Kiln Warden unlocks the next difficulty: Normal, then Veteran, then Inferno. Monsters on Veteran floor 1 are as strong as floor 6 would be, and Inferno floor 1 as floor 11. '
          'Veteran and Inferno runs below use the ROM\'s test start: a hero at level 9 (Veteran) or 15 (Inferno), the median levels at which campaign bots cleared the difficulty below, with magic gear of that depth.', '',
          '![Difficulty results](docs/playtest/difficulty.png)', '',
          '| Difficulty | Bot | Hero | Clears | Deaths | Level at end, median | Clear time, median (game minutes) | Warden fight, median |', '| --- | --- | --- | --- | --- | --- | --- | --- |']
    for d in ('veteran', 'inferno'):
        dg = collections.defaultdict(list)
        for r in extra.get(d, {}).get('runs', []): dg[(r['profile'], r['cls'])].append(r)
        for p in PROFILES:
            for ci, c in enumerate(CLASSES):
                v = dg.get((p, ci))
                if not v: continue
                cm = [r['victory_frame'] / 3600 for r in v if r['victory_frame']]
                b = [(r['boss_end'] - r['boss_start']) / 60 for r in v if r['boss_end'] and r['boss_start']]
                L.append(f'| {d.capitalize()} | {PNAME[p]} | {c.capitalize()} | {sum(r["act_clear"] for r in v)} of {len(v)} | {sum(r["deaths"] for r in v)} | {st.median([r["level"] for r in v])} | {fmt(st.median(cm) if cm else None)} | {fmt(round(st.median(b)) if b else None)} s |')
    md = collections.defaultdict(dict)
    for r in model.get('difficulty', []):
        if r['monster'] == 'warden': md[r['difficulty']][r['cls']] = r
    if md:
        L += ['', 'The numbers model, for a clean fight with no retreats: ' + '; '.join(
            f'{d.capitalize()} Warden at level {md[d]["vanguard"]["level"]}: about {md[d]["vanguard"]["seconds_to_kill"]} s for a Vanguard, {md[d]["ashcaller"]["seconds_to_kill"]} s for an Ashcaller, {md[d]["stalker"]["seconds_to_kill"]} s for a Stalker'
            for d in DIFFS if d in md) + '.', '']
    camp = extra.get('campaign', {}).get('runs', [])
    if camp:
        L += ['## Full campaign: Normal to Inferno with one hero', '', 'These bots start a new hero and keep going after each clear, so they play all three difficulties in one save (capped at 150 game minutes).', '',
              '| Bot | Hero | Normal clear | Veteran clear | Inferno clear | Deaths |', '| --- | --- | --- | --- | --- | --- |']
        for r in sorted(camp, key=lambda r: (r['profile'], r['cls'])):
            cells = []
            for d in DIFFS:
                c = r.get('clears', {}).get(d)
                cells.append(f'{c["frame"] / 3600:.0f} min, level {c["level"]}' if c else '-')
            L.append(f'| {PNAME[r["profile"]]} | {CLASSES[r["cls"]].capitalize()} | {" | ".join(cells)} | {r["deaths"]} |')
        L += ['']
    kt = [sum(r.get('kills_by_type', [0] * 10)[i] for r in all_runs) for i in range(10)]
    L += ['## Monsters', '', 'Kills across every bot run. The last five are new in this round.', '', '| Monster | What it does | Kills |', '| --- | --- | --- |']
    DOES = ['Fast swarmer', 'Slow, hits hard', 'Keeps distance, throws fire', 'Tanky, splits into two rats', 'Boss: slam, fire ring, summons',
            'Flutters in, swoops, backs off', 'Stays back and heals its pack', 'Winds up and charges in a line', 'Hides underground, bursts out, burrows again when hurt', 'Lobs slag that leaves a burning pool']
    for i in range(10): L.append(f'| {MON_NAMES[i]} | {DOES[i]} | {kt[i]} |')
    L += ['', f'Shaman heals cast: {sum(r.get("heals_cast", 0) for r in all_runs)}. Elite traits fired: {sum(r.get("blinks", 0) for r in all_runs)} Blinking teleports and {sum(r.get("explosions", 0) for r in all_runs)} Volatile bursts.', '']
    L += ['## Fourth skill tree', '', 'Casts of the new skills (levels 12, 16 and 20) in Veteran, Inferno and campaign runs. Passive skills show as passive.', '',
          '| Hero | Skill 1 | Skill 2 | Skill 3 |', '| --- | --- | --- | --- |']
    PASS = {0: {1}, 1: {0}, 2: set()}
    hard = [r for t in ('veteran', 'inferno', 'campaign') for r in extra.get(t, {}).get('runs', [])]
    for ci, c in enumerate(CLASSES):
        rs = [r for r in hard if r['cls'] == ci]
        cells = []
        for j in range(3):
            if j in PASS[ci]: cells.append(f'{NEW_SKILLS[ci][j]}: passive, learned in {sum(1 for r in rs if r["skills"][9 + j])} of {len(rs)} runs')
            else: cells.append(f'{NEW_SKILLS[ci][j]}: {sum(r["casts"][9 + j] for r in rs)} casts')
        L.append(f'| {c.capitalize()} | {" | ".join(cells)} |')
    if os.path.exists(P('playtest', 'skills_check.json')):
        sc = json.load(open(P('playtest', 'skills_check.json')))
        L += ['', 'Skills check (`tests/skills_check.py`): each active fourth-tree skill is forced onto the B button of a careful bot on Veteran for 6 game minutes. '
              + '; '.join(f'{x["skill"]} {x["casts"]} casts, {x["damage"]} damage' for x in sc)
              + ('. No invariant errors.' if all(x['errors'] == 0 for x in sc) else '. INVARIANT ERRORS FOUND.')]
    L += ['']
kills = sum(r['kills'] for r in runs['runs'] if r['profile'] in ('careful', 'looter'))
drops = [sum(r['drops'][i] for r in runs['runs'] if r['profile'] in ('careful', 'looter')) for i in range(4)]
n_cl = sum(1 for r in runs['runs'] if r['profile'] in ('careful', 'looter'))
L += ['## Loot', '', f'Careful and Looter runs ({n_cl} runs, {kills} kills, chests and boss included):', '',
      '| Rarity | Drops | Per kill | Per run | Base rate per normal kill |', '| --- | --- | --- | --- | --- |']
base = ['1 in 6', '1 in 16', '1 in 90', '1 in 700']
for i, n in enumerate(['Common', 'Magic', 'Rare', 'Relic']):
    pk = drops[i] / max(1, kills)
    L.append(f'| {n} | {drops[i]} | {"1 in %d" % round(1 / pk) if pk else "-"} | {drops[i] / max(1, n_cl):.1f} | {base[i]} |')
L += ['', f'The Monte Carlo model expects a median of {model["loot"]["magic_plus_median"]} magic-or-better items per act (10th to 90th percentile: {model["loot"]["magic_plus_p10"]} to {model["loot"]["magic_plus_p90"]}) and {model["loot"]["relics_per_run"]} relics.', '',
      '## Hits to kill on Normal (numbers model)', '', '| Floor | Hero level | Monster | Vanguard (skill) | Ashcaller (skill) | Stalker (skill) |', '| --- | --- | --- | --- | --- | --- |']
ttk = collections.defaultdict(dict)
for r in model['ttk']: ttk[(r['floor'], r['monster'])][r['cls']] = r
for (f, m), d in sorted(ttk.items()):
    L.append(f'| {f} | {d["vanguard"]["level"]} | {m.capitalize()} | {d["vanguard"]["skill_hits"]} | {d["ashcaller"]["skill_hits"]} | {d["stalker"]["skill_hits"]} |')
cov = explore['coverage']
L += ['', '## Explorer coverage', '', 'The explorer keeps a library of save states sorted by how unusual they are and keeps playing from the rarest ones.', '',
      '| Covered | Values |', '| --- | --- |', f'| Modes | {", ".join(cov["modes"])} |', f'| Menus | {", ".join(cov["menus"])} |',
      f'| Floors (0 is town) | {", ".join(map(str, cov["floors"]))} |', f'| Boss phases | {", ".join(map(str, cov["boss_phases"]))} |',
      f'| Heroes | {", ".join(CLASSES[c].capitalize() for c in cov["classes"])} |', f'| Level bands | {", ".join(map(str, cov["level_bands"]))} |',
      f'| Bag fill bands | {", ".join(map(str, cov["bag_bands"]))} |',
      f'| Difficulties | {", ".join(DIFFS[d].capitalize() for d in cov.get("difficulties", [0]))} |', '',
      '## Replays', '', '| Bot | Hero | Start | Seed | Frames | Same end state |', '| --- | --- | --- | --- | --- | --- |']
for x in replay:
    start = 'campaign' if x.get('campaign') else DIFFS[x.get('start_diff', 0)].capitalize()
    L.append(f'| {PNAME[x["profile"]]} | {CLASSES[x["cls"]].capitalize()} | {start} | {x["seed"]} | {x["frames"]} | {"yes" if x["match"] else "NO"} |')
L += ['', '## Bugs found by playtesting', '', '| Date | Build | Found | Fix |', '| --- | --- | --- | --- |']
for b in reversed(findings['fixed']): L.append(f'| {b["date"]} | {b["build"]} | {b["what"]} | {b["fix"]} |')
L += ['', '## Open balance points', ''] + [f'- {o}' for o in findings['open']] + ['',
      '## Raw data', '', '- `playtest/bots/runs.json`: every Normal bot run, with its recorded inputs',
      '- `playtest/bots/runs-veteran.json`, `runs-inferno.json`, `runs-campaign.json`: test-start and campaign runs', '- `playtest/bots/summary.jsonl`: per bot and hero summary',
      '- `playtest/explore/report.json`: explorer coverage and broken states', '- `playtest/replay_check.json`: replay results', '- `playtest/model.json`: numbers model output', '']
open(P('PLAYTEST.md'), 'w').write('\n'.join(L))
print('wrote PLAYTEST.md')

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

def fmt(x, nd=1): return '-' if x is None else (f'{x:.{nd}f}' if isinstance(x, float) else str(x))
L = []
total = len(runs['runs'])
errs = sum(len(r['errors']) for r in runs['runs']); hangs = sum(r['hang'] for r in runs['runs']); stalls = sum(r['stalls'] for r in runs['runs'])
rep_ok = sum(x['match'] for x in replay)
L += ['# Cinderdeep playtest report', '',
      f'Generated {datetime.date.today().isoformat()} by `tools/playtest_report.py` for ROM `{rom_sha[:12]}` '
      f'({"matches" if rom_sha == runs["rom_sha1"] else "differs from"} the ROM the bots played).', '',
      f'**{total} bot playthroughs, {explore["minutes_played"]:.0f} minutes of explorer play: '
      f'{errs} invariant errors, {hangs} hangs, {stalls} stalls, {len(explore["broken"])} broken explorer states, and {rep_ok} of {len(replay)} recorded runs replay exactly.**', '',
      '| Check | Result |', '| --- | --- |',
      f'| Bot runs (5 bot styles x 3 heroes, up to 45 min each) | {total} |',
      f'| Invariant errors caught by the ROM | {errs} |', f'| Game loop stopped (crash or hang) | {hangs} |', f'| Stalls (no change for 30 s while pressing buttons) | {stalls} |',
      f'| Explorer bursts / distinct states | {explore["bursts"]} / {explore["cells"]} |', f'| Explorer broken states | {len(explore["broken"])} |',
      f'| Replays matching the recorded end state | {rep_ok} of {len(replay)} |', '',
      '## Progress by bot and hero', '', '![Act clears](docs/playtest/clears.png)', '',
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
      '## Hits to kill (numbers model)', '', '| Floor | Hero level | Monster | Vanguard (skill) | Ashcaller (skill) | Stalker (skill) |', '| --- | --- | --- | --- | --- | --- |']
ttk = collections.defaultdict(dict)
for r in model['ttk']: ttk[(r['floor'], r['monster'])][r['cls']] = r
for (f, m), d in sorted(ttk.items()):
    L.append(f'| {f} | {d["vanguard"]["level"]} | {m.capitalize()} | {d["vanguard"]["skill_hits"]} | {d["ashcaller"]["skill_hits"]} | {d["stalker"]["skill_hits"]} |')
cov = explore['coverage']
L += ['', '## Explorer coverage', '', 'The explorer keeps a library of save states sorted by how unusual they are and keeps playing from the rarest ones.', '',
      '| Covered | Values |', '| --- | --- |', f'| Modes | {", ".join(cov["modes"])} |', f'| Menus | {", ".join(cov["menus"])} |',
      f'| Floors (0 is town) | {", ".join(map(str, cov["floors"]))} |', f'| Boss phases | {", ".join(map(str, cov["boss_phases"]))} |',
      f'| Heroes | {", ".join(CLASSES[c].capitalize() for c in cov["classes"])} |', f'| Level bands | {", ".join(map(str, cov["level_bands"]))} |',
      f'| Bag fill bands | {", ".join(map(str, cov["bag_bands"]))} |', '',
      '## Replays', '', '| Bot | Hero | Seed | Frames | Same end state |', '| --- | --- | --- | --- | --- |']
for x in replay: L.append(f'| {PNAME[x["profile"]]} | {CLASSES[x["cls"]].capitalize()} | {x["seed"]} | {x["frames"]} | {"yes" if x["match"] else "NO"} |')
L += ['', '## Bugs found by playtesting', '', '| Date | Build | Found | Fix |', '| --- | --- | --- | --- |']
for b in reversed(findings['fixed']): L.append(f'| {b["date"]} | {b["build"]} | {b["what"]} | {b["fix"]} |')
L += ['', '## Open balance points', ''] + [f'- {o}' for o in findings['open']] + ['',
      '## Raw data', '', '- `playtest/bots/runs.json`: every bot run, with its recorded inputs', '- `playtest/bots/summary.jsonl`: per bot and hero summary',
      '- `playtest/explore/report.json`: explorer coverage and broken states', '- `playtest/replay_check.json`: replay results', '- `playtest/model.json`: numbers model output', '']
open(P('PLAYTEST.md'), 'w').write('\n'.join(L))
print('wrote PLAYTEST.md')

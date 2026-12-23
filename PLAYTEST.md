# Cinderdeep playtest report

Generated 2026-12-22 by `tools/playtest_report.py` for ROM `0255d764a691` (matches the ROM the bots played).

**45 bot playthroughs, 483 minutes of explorer play: 0 invariant errors, 0 hangs, 0 stalls, 0 broken explorer states, and 15 of 15 recorded runs replay exactly.**

| Check | Result |
| --- | --- |
| Bot runs (5 bot styles x 3 heroes, up to 45 min each) | 45 |
| Invariant errors caught by the ROM | 0 |
| Game loop stopped (crash or hang) | 0 |
| Stalls (no change for 30 s while pressing buttons) | 0 |
| Explorer bursts / distinct states | 4464 / 1214 |
| Explorer broken states | 0 |
| Replays matching the recorded end state | 15 of 15 |

## Progress by bot and hero

![Act clears](docs/playtest/clears.png)

| Bot | Hero | Clears | Deaths | Runs with a death before the boss | Level at end, median | Clear time, median (game minutes) |
| --- | --- | --- | --- | --- | --- | --- |
| Careful | Vanguard | 3 of 3 | 0 | 0 | 8 | 5.4 |
| Careful | Ashcaller | 3 of 3 | 1 | 1 | 9 | 4.7 |
| Careful | Stalker | 3 of 3 | 1 | 0 | 10 | 5.8 |
| Looter | Vanguard | 3 of 3 | 0 | 0 | 9 | 6.2 |
| Looter | Ashcaller | 3 of 3 | 0 | 0 | 10 | 8.4 |
| Looter | Stalker | 3 of 3 | 0 | 0 | 9 | 8.7 |
| Slow learner | Vanguard | 2 of 3 | 6 | 0 | 10 | 18.1 |
| Slow learner | Ashcaller | 3 of 3 | 1 | 0 | 10 | 11.5 |
| Slow learner | Stalker | 3 of 3 | 0 | 0 | 11 | 17.8 |
| Rusher | Vanguard | 0 of 3 | 25 | 2 | 15 | - |
| Rusher | Ashcaller | 3 of 3 | 8 | 2 | 10 | 14.4 |
| Rusher | Stalker | 3 of 3 | 15 | 3 | 13 | 22.9 |
| Masher | Vanguard | 0 of 3 | 0 | 0 | 2 | - |
| Masher | Ashcaller | 0 of 3 | 0 | 0 | 2 | - |
| Masher | Stalker | 0 of 3 | 1 | 1 | 3 | - |

The Masher presses random buttons as a fuzz test; it is not expected to progress past floor 1.

## Boss fight

![Boss fight length](docs/playtest/boss.png)

Times run from the first frame the boss is on screen to its death, so they include retreats to town and deaths. The numbers model expects about 40 s for a Vanguard, 37 s for an Ashcaller and 24 s for a Stalker in a clean fight.

## Loot

Careful and Looter runs (18 runs, 1465 kills, chests and boss included):

| Rarity | Drops | Per kill | Per run | Base rate per normal kill |
| --- | --- | --- | --- | --- |
| Common | 427 | 1 in 3 | 23.7 | 1 in 6 |
| Magic | 171 | 1 in 9 | 9.5 | 1 in 16 |
| Rare | 70 | 1 in 21 | 3.9 | 1 in 90 |
| Relic | 11 | 1 in 133 | 0.6 | 1 in 700 |

The Monte Carlo model expects a median of 18 magic-or-better items per act (10th to 90th percentile: 14 to 23) and 0.361 relics.

## Hits to kill (numbers model)

| Floor | Hero level | Monster | Vanguard (skill) | Ashcaller (skill) | Stalker (skill) |
| --- | --- | --- | --- | --- | --- |
| 1 | 1 | Miner | 3 | 2 | 3 |
| 1 | 1 | Rat | 1 | 1 | 1 |
| 2 | 3 | Imp | 2 | 2 | 2 |
| 2 | 3 | Miner | 4 | 2 | 3 |
| 2 | 3 | Rat | 2 | 1 | 2 |
| 3 | 5 | Crawler | 4 | 5 | 5 |
| 3 | 5 | Imp | 2 | 2 | 2 |
| 3 | 5 | Miner | 2 | 3 | 3 |
| 3 | 5 | Rat | 1 | 1 | 1 |
| 4 | 7 | Crawler | 5 | 4 | 5 |
| 4 | 7 | Imp | 2 | 2 | 2 |
| 4 | 7 | Miner | 3 | 2 | 3 |

## Explorer coverage

The explorer keeps a library of save states sorted by how unusual they are and keeps playing from the rarest ones.

| Covered | Values |
| --- | --- |
| Modes | dungeon, town |
| Menus | bag, healer, hero, map, none, shop, skills, waystone |
| Floors (0 is town) | 0, 1, 2, 3, 4, 5 |
| Boss phases | 0, 1 |
| Heroes | Vanguard, Ashcaller, Stalker |
| Level bands | 0, 2, 4, 6 |
| Bag fill bands | 0, 4, 8, 12, 16 |

## Replays

| Bot | Hero | Seed | Frames | Same end state |
| --- | --- | --- | --- | --- |
| Careful | Vanguard | 1260 | 18477 | yes |
| Careful | Ashcaller | 1277 | 15453 | yes |
| Careful | Stalker | 1294 | 62334 | yes |
| Rusher | Vanguard | 1603 | 162000 | yes |
| Rusher | Ashcaller | 1620 | 51759 | yes |
| Rusher | Stalker | 1637 | 74115 | yes |
| Looter | Vanguard | 1293 | 12555 | yes |
| Looter | Ashcaller | 1310 | 39918 | yes |
| Looter | Stalker | 1327 | 37536 | yes |
| Slow learner | Vanguard | 1420 | 57885 | yes |
| Slow learner | Ashcaller | 1437 | 84513 | yes |
| Slow learner | Stalker | 1454 | 79620 | yes |
| Masher | Vanguard | 1139 | 162000 | yes |
| Masher | Ashcaller | 1156 | 162000 | yes |
| Masher | Stalker | 1173 | 162000 | yes |

## Bugs found by playtesting

| Date | Build | Found | Fix |
| --- | --- | --- | --- |
| 2026-12-22 | expansion | Lava pools could cut the only lava-free way to the stairs in the caves | A pool that blocks the way is undone during generation |
| 2026-12-22 | act 1 | Melee heroes had no warning before the boss slam | The Kiln Warden flashes during its wind-up |
| 2026-12-22 | act 1 | The mine entrance read the tile above the hero's feet | Triggers use the feet tile, same as collision |
| 2026-12-22 | act 1 | A hero could farm floor 4 up to level 30 | Heroes far above a floor's level get less experience there |
| 2026-12-22 | act 1 | A town portal sent heroes straight back to town when they stepped off it | The portal now closes behind the hero |

## Open balance points

- The Kiln Warden fight runs longer than the 45 to 90 second target for careful melee play, and rushing Vanguards die to it repeatedly
- Magic-or-better drops sit at the top of the 8 to 15 per act target in bot runs (about 14), and the numbers model expects about 18, so drop rates may need a small cut
- Slag Crawlers take 4 to 7 hits to kill, above the 1 to 3 target for normal monsters
- The explorer has not reached boss phases 2 and 3 or the victory screen; the bots have

## Raw data

- `playtest/bots/runs.json`: every bot run, with its recorded inputs
- `playtest/bots/summary.jsonl`: per bot and hero summary
- `playtest/explore/report.json`: explorer coverage and broken states
- `playtest/replay_check.json`: replay results
- `playtest/model.json`: numbers model output

# Cinderdeep playtest report

Generated 2026-12-22 by `tools/playtest_report.py` for ROM `e8c38b6d13cb` (matches the ROM the bots played).

**105 bot playthroughs, 519 minutes of explorer play: 0 invariant errors, 0 hangs, 0 stalls, 0 broken explorer states, and 45 of 45 recorded runs replay exactly.**

| Check | Result |
| --- | --- |
| Bot runs on Normal (5 bot styles x 3 heroes, up to 45 min each) | 45 |
| Bot runs started on Veteran / Inferno, and full campaigns | 24 / 24, 12 |
| Game time played by bots | 36.7 hours |
| Invariant errors caught by the ROM | 0 |
| Game loop stopped (crash or hang) | 0 |
| Stalls (no change for 30 s while pressing buttons) | 0 |
| Explorer bursts / distinct states | 4798 / 1065 |
| Explorer broken states | 0 |
| Replays matching the recorded end state | 45 of 45 |

## Normal: progress by bot and hero

![Act clears](docs/playtest/clears.png)

| Bot | Hero | Clears | Deaths | Runs with a death before the boss | Level at end, median | Clear time, median (game minutes) |
| --- | --- | --- | --- | --- | --- | --- |
| Careful | Vanguard | 3 of 3 | 0 | 0 | 11 | 8.1 |
| Careful | Ashcaller | 3 of 3 | 3 | 1 | 12 | 8.4 |
| Careful | Stalker | 3 of 3 | 0 | 0 | 8 | 5.8 |
| Looter | Vanguard | 3 of 3 | 0 | 0 | 6 | 10.8 |
| Looter | Ashcaller | 3 of 3 | 0 | 0 | 7 | 7.3 |
| Looter | Stalker | 3 of 3 | 0 | 0 | 7 | 7.3 |
| Slow learner | Vanguard | 2 of 3 | 14 | 2 | 13 | 27.1 |
| Slow learner | Ashcaller | 3 of 3 | 0 | 0 | 10 | 11.4 |
| Slow learner | Stalker | 3 of 3 | 7 | 1 | 13 | 24.9 |
| Rusher | Vanguard | 0 of 3 | 27 | 3 | 12 | - |
| Rusher | Ashcaller | 3 of 3 | 8 | 0 | 9 | 20.0 |
| Rusher | Stalker | 2 of 3 | 26 | 3 | 12 | 21.2 |
| Masher | Vanguard | 0 of 3 | 0 | 0 | 2 | - |
| Masher | Ashcaller | 0 of 3 | 0 | 0 | 3 | - |
| Masher | Stalker | 0 of 3 | 0 | 0 | 2 | - |

The Masher presses random buttons as a fuzz test; it is not expected to progress past floor 1.

## Boss fight

![Boss fight length](docs/playtest/boss.png)

Times run from the first frame the boss is on screen to its death, so they include retreats to town and deaths. The numbers model expects about 36 s for a Vanguard, 34 s for an Ashcaller and 22 s for a Stalker in a clean fight.

## Difficulties

Beating the Kiln Warden unlocks the next difficulty: Normal, then Veteran, then Inferno. Monsters on Veteran floor 1 are as strong as floor 6 would be, and Inferno floor 1 as floor 11. Veteran and Inferno runs below use the ROM's test start: a hero at level 9 (Veteran) or 15 (Inferno), the median levels at which campaign bots cleared the difficulty below, with magic gear of that depth.

![Difficulty results](docs/playtest/difficulty.png)

| Difficulty | Bot | Hero | Clears | Deaths | Level at end, median | Clear time, median (game minutes) | Warden fight, median |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Veteran | Careful | Vanguard | 2 of 2 | 0 | 16.5 | 4.8 | 85 s |
| Veteran | Careful | Ashcaller | 2 of 2 | 0 | 13.5 | 4.1 | 88 s |
| Veteran | Careful | Stalker | 2 of 2 | 0 | 17.5 | 7.6 | 240 s |
| Veteran | Looter | Vanguard | 2 of 2 | 0 | 15.0 | 7.6 | 194 s |
| Veteran | Looter | Ashcaller | 2 of 2 | 0 | 14.5 | 6.7 | 221 s |
| Veteran | Looter | Stalker | 2 of 2 | 0 | 15.0 | 5.1 | 118 s |
| Veteran | Slow learner | Vanguard | 2 of 2 | 0 | 15.0 | 10.4 | 160 s |
| Veteran | Slow learner | Ashcaller | 2 of 2 | 0 | 15.0 | 11.4 | 169 s |
| Veteran | Slow learner | Stalker | 2 of 2 | 3 | 19.0 | 15.2 | 95 s |
| Veteran | Rusher | Vanguard | 2 of 2 | 0 | 12.0 | 5.3 | 232 s |
| Veteran | Rusher | Ashcaller | 2 of 2 | 0 | 12.5 | 4.8 | 184 s |
| Veteran | Rusher | Stalker | 2 of 2 | 0 | 17.0 | 5.3 | 185 s |
| Inferno | Careful | Vanguard | 2 of 2 | 0 | 20.0 | 5.5 | 128 s |
| Inferno | Careful | Ashcaller | 2 of 2 | 0 | 21.0 | 7.5 | 249 s |
| Inferno | Careful | Stalker | 2 of 2 | 0 | 19.5 | 7.5 | 197 s |
| Inferno | Looter | Vanguard | 2 of 2 | 0 | 22.0 | 6.0 | 108 s |
| Inferno | Looter | Ashcaller | 2 of 2 | 0 | 20.5 | 6.5 | 135 s |
| Inferno | Looter | Stalker | 2 of 2 | 0 | 20.0 | 6.2 | 140 s |
| Inferno | Slow learner | Vanguard | 2 of 2 | 0 | 20.5 | 13.5 | 216 s |
| Inferno | Slow learner | Ashcaller | 2 of 2 | 1 | 23.0 | 17.2 | 164 s |
| Inferno | Slow learner | Stalker | 2 of 2 | 1 | 25.0 | 18.7 | 413 s |
| Inferno | Rusher | Vanguard | 2 of 2 | 8 | 25.5 | 27.0 | 1353 s |
| Inferno | Rusher | Ashcaller | 2 of 2 | 0 | 19.0 | 5.9 | 260 s |
| Inferno | Rusher | Stalker | 2 of 2 | 0 | 18.5 | 9.6 | 466 s |

The numbers model, for a clean fight with no retreats: Normal Warden at level 10: about 21 s for a Vanguard, 33 s for an Ashcaller, 13 s for a Stalker; Veteran Warden at level 18: about 23 s for a Vanguard, 60 s for an Ashcaller, 15 s for a Stalker; Inferno Warden at level 26: about 30 s for a Vanguard, 96 s for an Ashcaller, 19 s for a Stalker.

## Full campaign: Normal to Inferno with one hero

These bots start a new hero and keep going after each clear, so they play all three difficulties in one save (capped at 150 game minutes).

| Bot | Hero | Normal clear | Veteran clear | Inferno clear | Deaths |
| --- | --- | --- | --- | --- | --- |
| Careful | Vanguard | 5 min, level 9 | 9 min, level 17 | 18 min, level 26 | 1 |
| Careful | Vanguard | 10 min, level 9 | 15 min, level 15 | 24 min, level 21 | 0 |
| Careful | Ashcaller | 7 min, level 10 | 13 min, level 16 | 21 min, level 22 | 0 |
| Careful | Ashcaller | 10 min, level 9 | 16 min, level 14 | 21 min, level 18 | 1 |
| Careful | Stalker | 10 min, level 8 | 26 min, level 16 | 49 min, level 29 | 6 |
| Careful | Stalker | 7 min, level 7 | 14 min, level 13 | 45 min, level 29 | 5 |
| Looter | Vanguard | 14 min, level 14 | 70 min, level 30 | - | 70 |
| Looter | Vanguard | 7 min, level 9 | 76 min, level 30 | - | 53 |
| Looter | Ashcaller | 7 min, level 11 | 10 min, level 16 | 36 min, level 24 | 19 |
| Looter | Ashcaller | 8 min, level 10 | 18 min, level 16 | 47 min, level 29 | 6 |
| Looter | Stalker | 11 min, level 9 | 40 min, level 23 | 113 min, level 30 | 18 |
| Looter | Stalker | 8 min, level 8 | 31 min, level 20 | 52 min, level 28 | 5 |

## Monsters

Kills across every bot run. The last five are new in this round.

| Monster | What it does | Kills |
| --- | --- | --- |
| Ash Rat | Fast swarmer | 5310 |
| Hollow Miner | Slow, hits hard | 2747 |
| Cinder Imp | Keeps distance, throws fire | 1413 |
| Slag Crawler | Tanky, splits into two rats | 806 |
| Kiln Warden | Boss: slam, fire ring, summons | 113 |
| Ember Bat | Flutters in, swoops, backs off | 1560 |
| Ash Shaman | Stays back and heals its pack | 441 |
| Magma Brute | Winds up and charges in a line | 325 |
| Tunnel Lurker | Hides underground, bursts out, burrows again when hurt | 543 |
| Slag Spitter | Lobs slag that leaves a burning pool | 454 |

Shaman heals cast: 1954. Elite traits fired: 213 Blinking teleports and 158 Volatile bursts.

## Fourth skill tree

Casts of the new skills (levels 12, 16 and 20) in Veteran, Inferno and campaign runs. Passive skills show as passive.

| Hero | Skill 1 | Skill 2 | Skill 3 |
| --- | --- | --- | --- |
| Vanguard | War Cry: 493 casts | Iron Will: passive, learned in 13 of 20 runs | Avalanche: 405 casts |
| Ashcaller | Kiln Heart: passive, learned in 15 of 20 runs | Ember Orbit: 204 casts | Cataclysm: 163 casts |
| Stalker | Venom Arrow: 0 casts | Hawk Call: 259 casts | Volley: 65 casts |

Skills check (`tests/skills_check.py`): each active fourth-tree skill is forced onto the B button of a careful bot on Veteran for 6 game minutes. War Cry 53 casts, 16529 damage; Avalanche 39 casts, 14448 damage; Ember Orbit 66 casts, 5021 damage; Cataclysm 87 casts, 24865 damage; Venom Arrow 211 casts, 15304 damage; Hawk Call 116 casts, 11332 damage; Volley 162 casts, 12801 damage. No invariant errors.

## Loot

Careful and Looter runs (18 runs, 1129 kills, chests and boss included):

| Rarity | Drops | Per kill | Per run | Base rate per normal kill |
| --- | --- | --- | --- | --- |
| Common | 346 | 1 in 3 | 19.2 | 1 in 6 |
| Magic | 112 | 1 in 10 | 6.2 | 1 in 16 |
| Rare | 67 | 1 in 17 | 3.7 | 1 in 90 |
| Relic | 15 | 1 in 75 | 0.8 | 1 in 700 |

The Monte Carlo model expects a median of 18 magic-or-better items per act (10th to 90th percentile: 14 to 23) and 0.361 relics.

## Hits to kill on Normal (numbers model)

| Floor | Hero level | Monster | Vanguard (skill) | Ashcaller (skill) | Stalker (skill) |
| --- | --- | --- | --- | --- | --- |
| 1 | 1 | Bat | 1 | 1 | 1 |
| 1 | 1 | Miner | 3 | 2 | 3 |
| 1 | 1 | Rat | 1 | 1 | 1 |
| 2 | 3 | Bat | 1 | 1 | 1 |
| 2 | 3 | Imp | 2 | 2 | 2 |
| 2 | 3 | Lurker | 4 | 2 | 4 |
| 2 | 3 | Miner | 4 | 2 | 3 |
| 2 | 3 | Rat | 2 | 1 | 2 |
| 3 | 5 | Crawler | 4 | 5 | 5 |
| 3 | 5 | Imp | 2 | 2 | 2 |
| 3 | 5 | Lurker | 2 | 3 | 3 |
| 3 | 5 | Miner | 2 | 3 | 3 |
| 3 | 5 | Shaman | 2 | 2 | 2 |
| 3 | 5 | Spitter | 2 | 2 | 2 |
| 4 | 7 | Brute | 5 | 5 | 5 |
| 4 | 7 | Crawler | 5 | 4 | 5 |
| 4 | 7 | Imp | 2 | 2 | 2 |
| 4 | 7 | Shaman | 2 | 2 | 2 |
| 4 | 7 | Spitter | 2 | 2 | 2 |

## Explorer coverage

The explorer keeps a library of save states sorted by how unusual they are and keeps playing from the rarest ones.

| Covered | Values |
| --- | --- |
| Modes | dungeon, town, victory |
| Menus | bag, healer, hero, map, none, shop, skills, stash, waystone |
| Floors (0 is town) | 0, 1, 2, 3, 4, 5 |
| Boss phases | 0, 1, 2, 3 |
| Heroes | Vanguard, Ashcaller, Stalker |
| Level bands | 0, 2, 4, 8, 10, 12, 14, 16 |
| Bag fill bands | 0, 4, 8, 12, 16 |
| Difficulties | Normal, Veteran, Inferno |

## Replays

| Bot | Hero | Start | Seed | Frames | Same end state |
| --- | --- | --- | --- | --- | --- |
| Careful | Vanguard | Normal | 1260 | 16749 | yes |
| Careful | Ashcaller | Normal | 1277 | 57114 | yes |
| Careful | Stalker | Normal | 1294 | 20883 | yes |
| Rusher | Vanguard | Normal | 1603 | 162000 | yes |
| Rusher | Ashcaller | Normal | 1620 | 48627 | yes |
| Rusher | Stalker | Normal | 1637 | 69570 | yes |
| Looter | Vanguard | Normal | 1293 | 39033 | yes |
| Looter | Ashcaller | Normal | 1310 | 39090 | yes |
| Looter | Stalker | Normal | 1327 | 33036 | yes |
| Slow learner | Vanguard | Normal | 1420 | 121824 | yes |
| Slow learner | Ashcaller | Normal | 1437 | 41166 | yes |
| Slow learner | Stalker | Normal | 1454 | 51807 | yes |
| Masher | Vanguard | Normal | 1139 | 162000 | yes |
| Masher | Ashcaller | Normal | 1156 | 162000 | yes |
| Masher | Stalker | Normal | 1173 | 162000 | yes |
| Careful | Vanguard | Veteran | 1582 | 18177 | yes |
| Careful | Ashcaller | Veteran | 1599 | 12486 | yes |
| Careful | Stalker | Veteran | 1616 | 31413 | yes |
| Looter | Vanguard | Veteran | 1664 | 21387 | yes |
| Looter | Ashcaller | Veteran | 1681 | 12912 | yes |
| Looter | Stalker | Veteran | 1698 | 20982 | yes |
| Slow learner | Vanguard | Veteran | 1065 | 43725 | yes |
| Slow learner | Ashcaller | Veteran | 1082 | 41184 | yes |
| Slow learner | Stalker | Veteran | 1099 | 36387 | yes |
| Rusher | Vanguard | Veteran | 1155 | 16242 | yes |
| Rusher | Ashcaller | Veteran | 1172 | 21822 | yes |
| Rusher | Stalker | Veteran | 1189 | 19638 | yes |
| Careful | Vanguard | Inferno | 1851 | 19608 | yes |
| Careful | Ashcaller | Inferno | 1868 | 36255 | yes |
| Careful | Stalker | Inferno | 1885 | 15864 | yes |
| Looter | Vanguard | Inferno | 1288 | 21102 | yes |
| Looter | Ashcaller | Inferno | 1305 | 21642 | yes |
| Looter | Stalker | Inferno | 1322 | 16347 | yes |
| Slow learner | Vanguard | Inferno | 1378 | 38292 | yes |
| Slow learner | Ashcaller | Inferno | 1395 | 52389 | yes |
| Slow learner | Stalker | Inferno | 1412 | 46017 | yes |
| Rusher | Vanguard | Inferno | 1368 | 15897 | yes |
| Rusher | Ashcaller | Inferno | 1385 | 9207 | yes |
| Rusher | Stalker | Inferno | 1402 | 17217 | yes |
| Careful | Vanguard | campaign | 1761 | 63942 | yes |
| Careful | Ashcaller | campaign | 1778 | 75588 | yes |
| Careful | Stalker | campaign | 1795 | 175896 | yes |
| Looter | Vanguard | campaign | 1712 | 540000 | yes |
| Looter | Ashcaller | campaign | 1729 | 130116 | yes |
| Looter | Stalker | campaign | 1746 | 406194 | yes |

## Bugs found by playtesting

| Date | Build | Found | Fix |
| --- | --- | --- | --- |
| 2026-12-22 | difficulties | A bot walking over an awakened waystone in the mine kept reopening the travel menu and getting sent back to the entrance | Bots step around awakened waystones in the mine (a test fix; players just close the menu) |
| 2026-12-22 | difficulties | Long magic item names could run past the end of the name buffer | Item names are cut to 29 characters, the width of the screen |
| 2026-12-22 | difficulties | Monsters showed the wrong sprite on every other walking frame (a rat flickered into a miner) | Each monster keeps its own two walking frames |
| 2026-12-22 | difficulties | Using a town portal shard in the boss room after the Warden fell also removed the exit, so the act could never be finished | The exit is its own kind of portal and shards leave it alone |
| 2026-12-22 | expansion | Lava pools could cut the only lava-free way to the stairs in the caves | A pool that blocks the way is undone during generation |
| 2026-12-22 | act 1 | Melee heroes had no warning before the boss slam | The Kiln Warden flashes during its wind-up |
| 2026-12-22 | act 1 | The mine entrance read the tile above the hero's feet | Triggers use the feet tile, same as collision |
| 2026-12-22 | act 1 | A hero could farm floor 4 up to level 30 | Heroes far above a floor's level get less experience there |
| 2026-12-22 | act 1 | A town portal sent heroes straight back to town when they stepped off it | The portal now closes behind the hero |

## Open balance points

- The Kiln Warden fight on Normal still runs past the 45 to 90 second target in bot play (medians of about 100 to 330 s for careful bots, retreats to town included), and Rusher Vanguards do not beat it
- Looter Vanguards get stuck at the Veteran Warden (50 to 70 deaths, level 30 before the clear) because the Looter bot sells its whole bag in town and wears weaker gear; careful Vanguards clear Veteran in 9 to 15 game minutes, so the Vanguard is the hero that depends most on gear there
- With fitting level and gear, Veteran and Inferno test starts are only a little harder for bots than Normal (4 of 48 runs had a death), partly because heroes level fast there; most deaths on those difficulties come in campaigns from heroes who arrive with weaker gear
- Several campaign heroes reach the level 30 cap before clearing Inferno
- Slag Crawlers take 4 to 7 hits to kill, above the 1 to 3 target for normal monsters
- Bots never put Venom Arrow on a button, so it is covered by the skills check rather than by bot play

## Raw data

- `playtest/bots/runs.json`: every Normal bot run, with its recorded inputs
- `playtest/bots/runs-veteran.json`, `runs-inferno.json`, `runs-campaign.json`: test-start and campaign runs
- `playtest/bots/summary.jsonl`: per bot and hero summary
- `playtest/explore/report.json`: explorer coverage and broken states
- `playtest/replay_check.json`: replay results
- `playtest/model.json`: numbers model output

# Cinderdeep

An original loot-driven action RPG for the Game Boy Advance. Act 1, "The Hollow Mine": the town of Emberwick,
four randomly built floors (mine tunnels, then lava caves) and the Kiln Warden boss, played on three difficulties
(Normal, Veteran, Inferno) that unlock one after another. Three heroes, each with four skill trees, ten monster types
with their own behaviours, random loot with rarity tiers and affixes, potions, a smith, a stash, waystones and town portals.

![Cinderdeep: title, mine tunnels, Veteran caves and the Inferno Kiln Warden](docs/screenshots/banner.png)

**Version 1.0.** The tested ROM is [`build/cinderdeep.gba`](build/cinderdeep.gba) in this repository (also on the
[releases page](https://github.com/Zabin/ZabCinderdeep/releases) once published), or build it yourself (see Build below). What changed in each version is in [CHANGELOG.md](CHANGELOG.md).

## Features

- **Three heroes:** the Vanguard (sword and shield), the Ashcaller (fire magic) and the Stalker (bow, traps and crits).
- **Twelve skills per hero** in four trees, with two on buttons at once.
- **Three difficulties:** Normal, Veteran and Inferno, each unlocked by beating the one before, with the same hero.
- **Ten monster types** that each behave differently, elite packs with seven possible traits, and a three-phase boss.
- **Loot:** 47 item bases in four tiers, 25 affixes, 8 named relics, gear that keeps scaling on the harder difficulties.
- **Maps rebuilt every descent:** mine tunnels on floors 1 and 2, lava caves on floors 3 and 4, the boss on floor 5.
- **Tested by bots:** every build is played by scripted bots and a save-state explorer in an emulator, with per-frame
  checks and exact replays. See [PLAYTEST.md](PLAYTEST.md).

![Class select](docs/screenshots/class-select.png)

## Screenshots

| | |
| --- | --- |
| ![Title](docs/screenshots/title.png) | ![Emberwick](docs/screenshots/town.png) |
| Title screen | Emberwick, the town hub |
| ![Vanguard in the mine](docs/screenshots/vanguard-floor2.png) | ![Stalker in the lava caves](docs/screenshots/stalker-floor3.png) |
| Vanguard on floor 2: mine tunnels | Stalker on floor 3: lava caves |
| ![Ashcaller in the caves](docs/screenshots/ashcaller-floor4.png) | ![Elite pack](docs/screenshots/vanguard-elite.png) |
| Ashcaller on floor 4: lava caves | A gold elite pack leader |
| ![Boss](docs/screenshots/stalker-boss.png) | ![Victory](docs/screenshots/victory.png) |
| The Stalker against the Kiln Warden | Act 1 complete |

### Veteran and Inferno

| | |
| --- | --- |
| ![Waystone and difficulty](docs/screenshots/menu-waystone.png) | ![Veteran unlocked](docs/screenshots/victory-veteran.png) |
| The waystone in town switches between unlocked difficulties | Beating Veteran opens Inferno |
| ![Veteran caves](docs/screenshots/stalker-veteran-floor3.png) | ![Inferno caves](docs/screenshots/ashcaller-inferno-floor4.png) |
| Stalker on Veteran floor 3 (V on the top bar) | Ashcaller on Inferno floor 4 (I on the top bar) |
| ![Inferno boss](docs/screenshots/ashcaller-inferno-boss.png) | ![Fourth skill tree](docs/screenshots/menu-skills-fourth-tree.png) |
| The Inferno Kiln Warden | Skills menu with the fourth tree (Kiln) |

### New monsters

| | |
| --- | --- |
| ![Ember Bat](docs/screenshots/monster-bat.png) | ![Ash Shaman](docs/screenshots/monster-shaman.png) |
| Ember Bat: flutters in and swoops | Ash Shaman: heals its pack from the back |
| ![Magma Brute](docs/screenshots/monster-brute.png) | ![Tunnel Lurker](docs/screenshots/monster-lurker.png) |
| Magma Brute: flashes, then charges in a line | Tunnel Lurker: waits under a dirt mound |
| ![Slag Spitter](docs/screenshots/monster-spitter.png) | ![Inferno elite](docs/screenshots/ashcaller-inferno-elite.png) |
| Slag Spitter: lobs slag that leaves burning pools | An elite pack on Inferno |

### Menus

| | |
| --- | --- |
| ![Bag](docs/screenshots/menu-bag.png) | ![Hero](docs/screenshots/menu-hero.png) |
| Bag: 7 worn slots and a 16-slot bag | Hero: stats, damage, crit, resistances |
| ![Skills](docs/screenshots/menu-skills.png) | ![Map](docs/screenshots/menu-map.png) |
| Skills: four trees of three | Floor map of explored areas |
| ![Smith](docs/screenshots/menu-smith.png) | ![Smith, selling](docs/screenshots/menu-smith-sell.png) |
| Smith: buy | Smith: sell |

## Heroes and skill trees

Each skill takes up to 5 points; the second and third skill in a tree need a point in the one before. The first three
trees open at levels 1, 4 and 8; the fourth tree is for Veteran and Inferno and opens at levels 12, 16 and 20.
Two skills go on buttons at once (B and R). Stats rise by themselves along class lines.

| Hero | Play style | Tree 1 | Tree 2 | Tree 3 | Tree 4 (levels 12, 16, 20) |
| --- | --- | --- | --- | --- | --- |
| Vanguard | Sword and shield, high life | Blade: Cleave, Shield Bash, Whirl | Iron: Iron Skin (passive), Rally Cry, Bulwark | Wrath: Charge, Ground Stomp, Earthsplitter | Valor: War Cry (stuns and exposes everything near), Iron Will (passive life and armour), Avalanche (leap and crash down) |
| Ashcaller | Fire magic from range | Fire: Ember Bolt, Flame Wave, Meteor Seed | Ward: Warm Blood (passive), Cinder Ward, Ash Step | Pyre: Fire Ring, Living Flame (seeking), Firestorm | Kiln: Kiln Heart (passive spell damage), Ember Orbit (circling embers), Cataclysm (meteors on every monster in reach) |
| Stalker | Bow, traps and crits | Bow: Quick Shot, Split Arrow, Arrow Rain | Traps: Spike Trap, Snare, Blast Trap | Shadow: Keen Eye (passive), Evasion (passive), Shadow Step | Wild: Venom Arrow (poison over time), Hawk Call (a hawk hunts nearby), Volley (seven-arrow fan) |

## Difficulties

Beating the Kiln Warden unlocks the next difficulty and takes the hero straight into it, keeping level, gear and stash.
The town waystone switches between unlocked difficulties (Left and Right), and each difficulty keeps its own waystones.

| Difficulty | Unlocked by | Monster strength | Also |
| --- | --- | --- | --- |
| Normal | New game | Floors 1 to 4 | |
| Veteran | Beating Normal | Floor 1 is as strong as floor 6 would be, with 25% more life and 35% more damage | Champions get an elite trait; fire resistance -20; the Warden has 3 times the life, fire rings come faster, it lobs slag at heroes who keep their distance and summons bats |
| Inferno | Beating Veteran | Floor 1 is as strong as floor 11 would be, with 50% more life and 70% more damage | All of Veteran's changes, monsters 10% faster, fire resistance -40; the Warden has 6 times the life and summons spitters |

Monster level, item level and gold follow the deeper floor number, so Veteran and Inferno drop tier 4 items and
affixes past the Normal ranges.

## Monsters

| Monster | First floor | Behaviour |
| --- | --- | --- |
| Ash Rat | 1 | Fast swarmer |
| Hollow Miner | 1 | Slow, hits hard |
| Ember Bat | 1 | Flutters in, swoops at the hero, backs off, comes again |
| Cinder Imp | 2 | Keeps its distance and throws fire bolts |
| Tunnel Lurker | 2 | Waits underground under a dirt mound, bursts out when you come close, burrows again once when hurt |
| Slag Crawler | 3 | Tanky; splits into two rats when it dies |
| Ash Shaman | 3 | Stays back, throws ash bolts and heals every hurt monster near it |
| Slag Spitter | 3 | Lobs slag that leaves a burning pool for a few seconds |
| Magma Brute | 4 | Flashes while it winds up, then charges in a straight line; stunned if it hits a wall |
| Kiln Warden | 5 | Boss: slam with a wind-up flash, fire rings, summons; more attacks on Veteran and Inferno |

Elite pack leaders get one trait: Swift, Burning, Hardened, Thorned, and new this round Vampiric (heals when it hits
you), Blinking (teleports next to you) and Volatile (bursts into fire a moment after it dies).

## Loot

- **Rarity:** white common, blue magic (1 to 2 affixes), gold rare (3 to 4 affixes), orange relic (8 fixed named items).
- **Slots:** weapon, helm, body, gloves, boots, ring, amulet.
- **47 base items** in four tiers that unlock with depth: swords, axes, maces, staves, wands and bows, plus armour, rings and amulets. Tier 4 (Cinder Blade, Magma Maul, Pyre Staff, Ashen Bow, Kiln Plate and more) drops from Veteran floor 4 and on Inferno.
- Items found deeper than Normal floor 5 grow stronger: base damage, armour and affix values rise with item level.
- **25 affixes**, for example Deadly (crit chance), Crushing (stun chance), of the Sage (+1 to all skills), of the Ghoul (life per kill), of Echoes (mana per kill), Searing (fire damage).
- Elite pack leaders always drop magic or better; chests and the boss drop more.

## Maps

- Floors are 64 by 64 tiles and rebuilt from a seed every descent.
- Floors 1 and 2 are mine tunnels: rooms and corridors, with bones on floor 1 and flooded rooms on floor 2.
- Floors 3 and 4 are lava caves grown with a cave-smoothing method; lava pools burn but never cut the way to the stairs.
- Waystones on floors 2 and 4, the Kiln Warden's arena on floor 5.

## Play

Load `build/cinderdeep.gba` in any GBA emulator (mGBA, or a phone emulator). Saves go to battery save RAM
whenever you return to town. Saves from earlier versions do not carry over.

| Button | Action |
| --- | --- |
| D-pad | Move |
| A | Attack (aims at the nearest enemy in front); talk to townsfolk; pick up plain (white) items |
| B / R | The two skills you assigned in the Skills menu |
| L | Drink a potion (life first, mana if life is full) |
| Start | Bag, Hero and Skills menus (L/R switches tab) |
| Select | Floor map |

Gold, potions, shards and magic or better items are picked up by walking over them. Use an Ember Shard from the
bottom of the bag list to open a portal to town; the portal closes behind you when you come back.

Real GBA hardware also needs the 156-byte Nintendo logo in the header, which is not included here.
Put it in `tools/nintendo_logo.bin` and rebuild, or run the ROM through `gbafix`.

## Playtest results

Every update is played by scripted bots and a random explorer in the mGBA emulator before it ships. The full report, with charts, per-bot tables, balance notes and the bugs found and fixed, is in **[PLAYTEST.md](PLAYTEST.md)**.

Latest run (ROM `e8c38b6d13cb`): 105 bot playthroughs (36.7 hours of game time across Normal, Veteran, Inferno and full
campaigns) and 519 minutes of explorer play found 0 invariant errors, 0 hangs, 0 stalls and 0 broken states, and 45 of 45
recorded runs replayed exactly. Careful and Looter bots cleared Normal with every hero (18 of 18), every bot cleared
Veteran and Inferno from a test start (48 of 48), and all six careful campaign bots took one hero from a new game
through Normal, Veteran and Inferno in 18 to 49 game minutes.

![Act clears by bot and hero](docs/playtest/clears.png)
![Results by difficulty](docs/playtest/difficulty.png)

Open balance points are listed at the end of the report: the Normal Warden fight still runs long for bots, Looter
Vanguards get stuck at the Veteran Warden with weak gear, and Veteran and Inferno are only a little harder than Normal
for a hero with fitting gear.

## Build

Ubuntu packages only: `gcc-arm-none-eabi libnewlib-arm-none-eabi binutils-arm-none-eabi` for the game and
`libmgba-dev` plus Python 3 with Pillow and NumPy for the tests.

    make                      # art is generated by tools/make_art.py, ROM lands in build/cinderdeep.gba
    gcc -O2 -shared -fPIC -o harness/libgbashim.so harness/gbashim.c -lmgba

## Test

    python3 tests/smoke.py                                   # boots, picks a class, reaches town
    python3 harness/run_bots.py --runs 9 --minutes 45        # bot playthroughs on Normal, recorded and checked every frame
    python3 harness/run_bots.py --runs 6 --profiles careful,looter,slow,rusher --diff 1 --level 9 --tag veteran
    python3 harness/run_bots.py --runs 6 --profiles careful,looter,slow,rusher --diff 2 --level 15 --minutes 60 --tag inferno
    python3 harness/run_bots.py --runs 6 --profiles careful,looter --campaign --minutes 150 --tag campaign
    python3 harness/summarize.py playtest/bots/runs.json     # balance and progress summary
    python3 harness/explore.py --minutes 15                  # save-state explorer
    python3 tests/replay_check.py playtest/bots/runs*.json   # replays recorded runs and checks they match
    python3 tests/skills_check.py                            # casts every new skill in real play
    python3 tools/model.py                                   # fast model of combat and loot numbers
    python3 tools/screens.py 0 1260 docs/screenshots menus   # retakes the README screenshots
    python3 tools/screens.py 1 1400 out menus 2 20           # same, on Inferno at level 20 (test start)
    python3 tools/playtest_report.py                         # rebuilds PLAYTEST.md and its charts

- **Bots** (`harness/bots.py`): Careful, Rusher, Looter, Slow learner and Masher read game state from the test
  hook block at 0x02000000 and press buttons on the real ROM in mGBA.
- **Record and replay**: every bot run stores its seed and inputs; replays must end in the same state.
- **Test start**: tools can write a difficulty and level into the hook block before a class is chosen, so Veteran and
  Inferno are played with a hero of fitting level and gear. Campaign runs play all three difficulties with one hero.
- **Per-frame checks**: the ROM checks its own invariants every frame (life and mana in range, hero not inside a
  wall, monsters in bounds, item, affix, class and skill ids valid, gold in range) and the harness also watches for
  a stopped game loop and for stalls.

## Layout

    src/        C source: main loop and saving, world generation, actors and combat, items, UI, sound
    tools/      art generator, font, header fixer, balance model, screenshot tool
    harness/    libmgba wrapper, Python emulator driver, bots, bot runner, explorer, summary
    tests/      smoke test, replay check, skills check
    docs/       README screenshots and playtest charts
    playtest/   bot and explorer results

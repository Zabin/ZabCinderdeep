# Cinderdeep

An original loot-driven action RPG for the Game Boy Advance. Act 1, "The Hollow Mine": the town of Emberwick,
four randomly built floors (mine tunnels, then lava caves) and the Kiln Warden boss. Three heroes, each with three
skill trees, random loot with rarity tiers and affixes, potions, a smith, a stash, waystones and town portals.

![Class select](docs/screenshots/class-select.png)

## Screenshots

| | |
| --- | --- |
| ![Title](docs/screenshots/title.png) | ![Emberwick](docs/screenshots/town.png) |
| Title screen | Emberwick, the town hub |
| ![Vanguard in the mine](docs/screenshots/vanguard-floor2.png) | ![Stalker in the lava caves](docs/screenshots/stalker-floor3.png) |
| Vanguard on floor 2: mine tunnels | Stalker on floor 3: lava caves |
| ![Ashcaller in the caves](docs/screenshots/ashcaller-floor4.png) | ![Elite pack](docs/screenshots/vanguard-elite.png) |
| Ashcaller on floor 4, by a waystone | A gold elite pack leader |
| ![Boss](docs/screenshots/stalker-boss.png) | ![Victory](docs/screenshots/victory.png) |
| The Stalker against the Kiln Warden | Act 1 complete |

### Menus

| | |
| --- | --- |
| ![Bag](docs/screenshots/menu-bag.png) | ![Hero](docs/screenshots/menu-hero.png) |
| Bag: 7 worn slots and a 16-slot bag | Hero: stats, damage, crit, resistances |
| ![Skills](docs/screenshots/menu-skills.png) | ![Map](docs/screenshots/menu-map.png) |
| Skills: three trees of three | Floor map of explored areas |
| ![Smith](docs/screenshots/menu-smith.png) | ![Smith, selling](docs/screenshots/menu-smith-sell.png) |
| Smith: buy | Smith: sell |

## Heroes and skill trees

Each skill takes up to 5 points; the second and third skill in a tree need a point in the one before, at levels 4 and 8.
Two skills go on buttons at once (B and R). Stats rise by themselves along class lines.

| Hero | Play style | Tree 1 | Tree 2 | Tree 3 |
| --- | --- | --- | --- | --- |
| Vanguard | Sword and shield, high life | Blade: Cleave, Shield Bash, Whirl | Iron: Iron Skin (passive), Rally Cry, Bulwark | Wrath: Charge, Ground Stomp, Earthsplitter |
| Ashcaller | Fire magic from range | Fire: Ember Bolt, Flame Wave, Meteor Seed | Ward: Warm Blood (passive), Cinder Ward, Ash Step | Pyre: Fire Ring, Living Flame (seeking), Firestorm |
| Stalker | Bow, traps and crits | Bow: Quick Shot, Split Arrow, Arrow Rain | Traps: Spike Trap, Snare, Blast Trap | Shadow: Keen Eye (passive), Evasion (passive), Shadow Step |

## Loot

- **Rarity:** white common, blue magic (1 to 2 affixes), gold rare (3 to 4 affixes), orange relic (8 fixed named items).
- **Slots:** weapon, helm, body, gloves, boots, ring, amulet.
- **36 base items** in three tiers that unlock with floor depth: swords, axes, maces, staves, wands and bows, plus armour, rings and amulets.
- **25 affixes**, for example Deadly (crit chance), Crushing (stun chance), of the Sage (+1 to all skills), of the Ghoul (life per kill), of Echoes (mana per kill), Searing (fire damage).
- Elite pack leaders always drop magic or better; chests and the boss drop more.

## Maps

- Floors are 64 by 64 tiles and rebuilt from a seed every descent.
- Floors 1 and 2 are mine tunnels: rooms and corridors, with bones on floor 1 and flooded rooms on floor 2.
- Floors 3 and 4 are lava caves grown with a cave-smoothing method; lava pools burn but never cut the way to the stairs.
- Waystones on floors 2 and 4, the Kiln Warden's arena on floor 5.

## Play

Load `build/cinderdeep.gba` in any GBA emulator (mGBA, or a phone emulator). Saves go to battery save RAM
whenever you return to town. Saves from the two-class version do not carry over.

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

Latest run (ROM `0255d764a691`): 45 bot playthroughs and 483 minutes of explorer play found 0 invariant errors, 0 hangs and 0 broken states, and 15 of 15 recorded runs replayed exactly. Careful and Looter bots cleared act 1 with every hero (18 of 18).

![Act clears by bot and hero](docs/playtest/clears.png)

Open balance points are listed at the end of the report: the Vanguard's Kiln Warden fight runs long (about 160 s against a 45 to 90 s target) and a reckless Vanguard does not beat it.

## Build

Ubuntu packages only: `gcc-arm-none-eabi libnewlib-arm-none-eabi binutils-arm-none-eabi` for the game and
`libmgba-dev` plus Python 3 with Pillow and NumPy for the tests.

    make                      # art is generated by tools/make_art.py, ROM lands in build/cinderdeep.gba
    gcc -O2 -shared -fPIC -o harness/libgbashim.so harness/gbashim.c -lmgba

## Test

    python3 tests/smoke.py                                   # boots, picks a class, reaches town
    python3 harness/run_bots.py --runs 9 --minutes 45        # bot playthroughs, recorded and checked every frame
    python3 harness/summarize.py playtest/bots/runs.json     # balance and progress summary
    python3 harness/explore.py --minutes 15                  # save-state explorer
    python3 tests/replay_check.py                            # replays recorded runs and checks they match
    python3 tools/model.py                                   # fast model of combat and loot numbers
    python3 tools/screens.py 0 1260 docs/screenshots menus   # retakes the README screenshots

- **Bots** (`harness/bots.py`): Careful, Rusher, Looter, Slow learner and Masher read game state from the test
  hook block at 0x02000000 and press buttons on the real ROM in mGBA.
- **Record and replay**: every bot run stores its seed and inputs; replays must end in the same state.
- **Per-frame checks**: the ROM checks its own invariants every frame (life and mana in range, hero not inside a
  wall, monsters in bounds, item, affix, class and skill ids valid, gold in range) and the harness also watches for
  a stopped game loop and for stalls.

## Layout

    src/        C source: main loop and saving, world generation, actors and combat, items, UI, sound
    tools/      art generator, font, header fixer, balance model, screenshot tool
    harness/    libmgba wrapper, Python emulator driver, bots, bot runner, explorer, summary
    tests/      smoke test, replay check
    docs/       README screenshots
    playtest/   bot and explorer results

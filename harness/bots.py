"""Bot players for Cinderdeep. Each bot reads game state from the test hooks and presses buttons."""
import os, re, random, struct, collections
from emu import Emu, KEY

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
MT = {}
for line in open(os.path.join(ROOT, 'src', 'art.h')):
    m = re.match(r'#define MT_(\w+) (\d+)', line)
    if m and m.group(1) != 'COUNT': MT[m.group(1)] = int(m.group(2))
SOLID = {MT[n] for n in ('VOID', 'WALLTOP', 'WALLFACE', 'WALLTORCH', 'HOUSE', 'WINDOW', 'ROOF', 'WATER', 'FENCE', 'TREE', 'BRAZIER', 'DOOR', 'CAVETOP', 'CAVEFACE', 'POOL')}
AVOID = SOLID | {MT['LAVA']}
BASE_SLOT = [0] * 18 + [1] * 3 + [2] * 3 + [3] * 3 + [4] * 3 + [5] * 3 + [6] * 3 + [0] * 5 + [1, 2, 3, 4, 5, 6]
CASTER_BASES = {3, 4, 9, 10, 15, 16, 38, 39}
BOW_BASES = {5, 11, 17, 40}
BASE_TIER = [1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3] + [1, 2, 3] * 6 + [4] * 11
NSKILL = 12
SKILL_COST = {0: [2, 3, 5, 0, 6, 6, 4, 6, 8, 7, 0, 10], 1: [2, 5, 8, 0, 6, 4, 5, 6, 12, 0, 8, 16], 2: [1, 4, 8, 4, 5, 8, 0, 0, 5, 4, 8, 9]}
SKILL_REQ = [1, 4, 8] * 3 + [12, 16, 20]
PASSIVE = {0: {3, 10}, 1: {3, 9}, 2: {6, 7}}
# which learned skills go on B (main attack) and R (situational)
BEST_B = {0: {0, 8}, 1: {0, 8}, 2: {0, 2}}
BEST_R = {0: {7, 1, 9, 11}, 1: {7, 1, 10, 11}, 2: {1, 3, 10, 11}}
# skill plans (order of points) per class; the fourth tree opens at level 12
SKILL_PLAN = {0: [0, 3, 6, 1, 7, 0, 7, 2, 2, 8, 2, 9, 8, 10, 3, 11, 10, 11, 8, 11, 4],
              1: [0, 3, 6, 1, 7, 7, 2, 8, 8, 9, 2, 10, 9, 11, 1, 11, 9, 11, 3, 4],
              2: [0, 6, 1, 7, 3, 1, 2, 2, 6, 9, 7, 10, 2, 11, 10, 11, 1, 11, 0, 8]}
HIDDEN = 64
PLAYER_EQUIP, PLAYER_BAG = 126, 210
NSLOT = 7
GK = dict(ITEM=0, GOLD=1, LIFEPOT=2, MANAPOT=3, SHARD=4, CHEST=5, PORTAL=6, EXIT=7)
TOWN = dict(healer=(6, 6), smith=(23, 6), stash=(7, 14), waystone=(14, 8), mine=(14, 20), portal=(16, 9), start=(14, 11))

def bfs(cells, w, h, start, goals, limit=6000, avoid=None):
    avoid = AVOID if avoid is None else avoid
    """Shortest path over walkable cells. goals: set of cells. Returns list of cells (excluding start)."""
    if start in goals: return []
    prev = {start: None}; q = collections.deque([start]); n = 0
    while q and n < limit:
        c = q.popleft(); n += 1
        x, y = c
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            nx, ny = x + dx, y + dy
            if nx < 0 or ny < 0 or nx >= w or ny >= h: continue
            nc = (nx, ny)
            if nc in prev: continue
            if cells[ny * w + nx] in avoid and nc not in goals: continue
            prev[nc] = c
            if nc in goals:
                path = [nc]
                while prev[path[-1]] != start: path.append(prev[path[-1]])
                return path[::-1]
            q.append(nc)
    return None

class Bot:
    name = 'base'
    def __init__(self, emu, rng, cls=0):
        self.e = emu; self.rng = rng; self.cls = cls
        self.cells = None; self.mapkey = None; self.path = []; self.goal = None
        self.macro = []  # queued (keys, frames)
        self.stuck = 0; self.lastpos = None; self.unstick = 0; self.unstick_keys = 0
        self.floor_frames = 0; self.plan_i = 0; self.town_plan = None
        self.stats = collections.Counter()
        self.potion_cd = 0

    # ---------- state helpers ----------
    def load_map(self, hk):
        key = (hk['mode'], hk['floor'], hk['map_addr'], hk['stairs_x'], hk['entry_x'], hk['seed'], hk['town_visits'], hk['deaths'], hk['waystones'], hk['difficulty'])
        if key != self.mapkey or self.cells is None:
            self.cells, self.w, self.h = self.e.map_cells(hk); self.mapkey = key; self.path = []; self.goal = None
            if hk['mode_name'] == 'town' and self.w == 30:  # walk around the waystone unless it is the goal
                c = bytearray(self.cells); c[8 * self.w + 14] = MT['VOID']; self.cells = bytes(c)
            if hk['mode_name'] == 'dungeon' and hk['waystones'] & (1 << hk['floor']):  # and around awakened waystones in the mine, which open the travel menu
                c = bytearray(self.cells)
                for i, v in enumerate(c):
                    if v == MT['WAYSTONE']: c[i] = MT['VOID']
                self.cells = bytes(c)
            if hk['mode_name'] == 'dungeon' and hk['floor'] == 1 and 0 <= hk['entry_y'] * self.w + hk['entry_x'] < len(self.cells):  # the floor 1 ladder leads back to town
                c = bytearray(self.cells); c[hk['entry_y'] * self.w + hk['entry_x']] = MT['VOID']; self.cells = bytes(c)
            self.floor_frames = 0

    def pcell(self, hk): return (hk['px'] // 16, hk['py'] // 16)

    def steer(self, hk, tx, ty):
        dx, dy = tx - hk['px'], ty - hk['py']
        k = 0
        if dx > 2: k |= KEY['RIGHT']
        elif dx < -2: k |= KEY['LEFT']
        if dy > 2: k |= KEY['DOWN']
        elif dy < -2: k |= KEY['UP']
        return k

    def go(self, hk, goal_cells, exact=None):
        """Return keys to move along a path toward any goal cell."""
        start = self.pcell(hk)
        goals = set(goal_cells)
        if not goals: return 0
        if self.goal != goals or not self.path or self.path[0] == start or (self.path and abs(self.path[0][0] - start[0]) + abs(self.path[0][1] - start[1]) > 1):
            p = bfs(self.cells, self.w, self.h, start, goals)
            if p is None: p = bfs(self.cells, self.w, self.h, start, goals, avoid=SOLID)  # cross lava if there is no other way
            if p is None: return None
            self.path = p; self.goal = goals
        if not self.path:
            if exact: return self.steer(hk, *exact)
            return 0
        nx, ny = self.path[0]
        if (nx, ny) == start: self.path.pop(0)
        if not self.path: return self.steer(hk, *(exact or (nx * 16 + 8, ny * 16 + 8)))
        nx, ny = self.path[0]
        return self.steer(hk, nx * 16 + 8, ny * 16 + 8)

    def los(self, ax, ay, bx, by):
        n = max(abs(bx - ax), abs(by - ay)) // 6 + 1
        for i in range(n + 1):
            x = ax + (bx - ax) * i // n; y = ay + (by - ay) * i // n
            c = self.cells[(y // 16) * self.w + x // 16] if 0 <= x < self.w * 16 and 0 <= y < self.h * 16 else MT['VOID']
            if c in SOLID: return False
        return True

    def read_items(self, hk):
        raw = self.e.read(hk['player_addr'] + PLAYER_EQUIP, 12 * (NSLOT + 16))
        items = [raw[i * 12:(i + 1) * 12] for i in range(NSLOT + 16)]
        return items[:NSLOT], items[NSLOT:]

    def item_score(self, it, slot):
        if it[0] == 0xFF: return -1
        if it[0] >= len(BASE_SLOT): return -1
        if slot == 0:
            want = CASTER_BASES if self.cls == 1 else BOW_BASES if self.cls == 2 else None
            if want is not None and it[0] not in want: return 0
            if want is None and (it[0] in CASTER_BASES or it[0] in BOW_BASES): return 0
        return it[1] * 10 + BASE_TIER[it[0]] * 8 + it[2]

    def pick_objective(self, hk, gs, mons):
        want = []
        for g in gs:
            if g['kind'] == GK['ITEM'] and (g['rarity'] > 0 or self.picks_common) and hk['bag_count'] < 16: want.append(g)
            elif g['kind'] in (GK['GOLD'], GK['CHEST']): want.append(g)
            elif g['kind'] == GK['LIFEPOT'] and hk['lifepots'] < 6: want.append(g)
            elif g['kind'] == GK['MANAPOT'] and hk['manapots'] < 6: want.append(g)
            elif g['kind'] == GK['SHARD'] and hk['shards'] < 9: want.append(g)
            elif g['kind'] == GK['EXIT']: want.append(g)
        if want:
            want.sort(key=lambda g: abs(g['x'] - hk['px']) + abs(g['y'] - hk['py']))
            g = want[0]
            if abs(g['x'] - hk['px']) + abs(g['y'] - hk['py']) < (400 if self.clears else 120) or g['kind'] == GK['EXIT']:
                return dict(kind='ground', x=g['x'], y=g['y'], gk=g['kind'], ttl=200)
        if self.clears and mons and self.floor_frames < 60 * 150 and self.tick >= getattr(self, 'ignore_until', 0):
            return dict(kind='hunt', ttl=60)
        if hk['floor'] < 5 and hk['stairs_x'] >= 0:
            return dict(kind='stairs', floor=hk['floor'], ttl=400)
        return None

    # ---------- macros ----------
    def queue(self, *steps):
        for s in steps: self.macro.append(s)

    def tap(self, key, hold=2, gap=3):
        self.queue((KEY[key], hold), (0, gap))

    def spend_skill(self, hk):
        sk = [hk['s%d' % i] for i in range(NSKILL)]
        plan = SKILL_PLAN[self.cls]
        need = collections.Counter(); target = None
        for s in plan:
            need[s] += 1
            if sk[s] >= need[s] + (1 if s == 0 else 0): continue
            req = SKILL_REQ[s]
            if hk['level'] >= req and sk[s] < 5 and (s % 3 == 0 or sk[s - 1] > 0):
                target = s; break
        if target is None:
            for s in range(NSKILL):
                if hk['level'] >= SKILL_REQ[s] and sk[s] < 5 and (s % 3 == 0 or sk[s - 1] > 0): target = s; break
        if target is None: return False
        self.tap('START'); self.tap('R'); self.tap('R')
        for _ in range(target): self.tap('DOWN')
        self.tap('A')
        if target not in PASSIVE[self.cls]:
            if target in BEST_B[self.cls]: self.tap('SELECT')
            elif target in BEST_R[self.cls]: self.tap('START')
        self.tap('B')
        return True

    def equip_upgrades(self, hk):
        eq, bag = self.read_items(hk)
        for bi, it in enumerate(bag):
            if it[0] == 0xFF or it[0] >= len(BASE_SLOT): continue
            slot = BASE_SLOT[it[0]]
            if self.item_score(it, slot) > self.item_score(eq[slot], slot) and self.item_score(it, slot) > 0:
                self.tap('START')
                idx = NSLOT + bi
                for _ in range(idx): self.tap('DOWN', 1, 2)
                self.tap('A'); self.tap('B')
                return True
        return False

    def use_shard(self):
        self.tap('START'); self.tap('UP'); self.tap('A')

    # ---------- policies ----------
    def town(self, hk):
        """Heal, buy potions, then head back down."""
        if self.town_plan is None:
            plan = []
            if hk['gold'] >= 40 and (hk['lifepots'] < 4 or hk['manapots'] < 2): plan.append('healer')
            if self.sells and hk['bag_count'] >= 4: plan.append('smith')
            port = hk['town_visits'] and self.portal_open
            plan.append('portal' if port else ('waystone' if hk['waystones'] & 0x14 else 'mine'))
            self.town_plan = plan
        if not self.town_plan: self.town_plan = None; return 0
        step = self.town_plan[0]
        tgt = TOWN[step]
        pc = self.pcell(hk)
        if step in ('healer', 'smith'):
            if abs(pc[0] - tgt[0]) + abs(pc[1] - tgt[1]) <= 1:
                self.town_plan.pop(0)
                self.tap('A')
                if step == 'healer':
                    for _ in range(max(0, min(4 - hk['lifepots'], (hk['gold'] - 20) // 20))): self.tap('A')
                    self.tap('DOWN')
                    for _ in range(max(0, min(2 - hk['manapots'], 2))): self.tap('A')
                else:
                    self.tap('R')
                    for _ in range(16): self.tap('A', 1, 2); self.tap('DOWN', 1, 2)
                self.tap('B')
                return 0
        k = self.go(hk, [tgt])
        if step == 'waystone' and pc == tgt:
            pass
        if k is None: self.town_plan.pop(0); return 0
        return k

    def handle_menu(self, hk):
        if hk['menu_name'] == 'waystone' and hk['mode_name'] == 'dungeon':  # stepped on one by accident: stay
            self.tap('B'); return
        if hk['menu_name'] == 'waystone':
            # choose the deepest waystone (list: 1, [2], [4], [town])
            n = 1 + bool(hk['waystones'] & 4) + bool(hk['waystones'] & 16)
            for _ in range(n - 1): self.tap('DOWN')
            self.tap('A'); self.town_plan = None
            return
        self.tap('B')

    def step(self, hk):
        """Return the key mask to hold for the next few frames."""
        raise NotImplementedError

class Careful(Bot):
    name = 'careful'; dodges = True; drink_at = 0.5; sells = False; picks_common = False; equips = True; clears = True; lag = 0; noise = 0.0
    def __init__(self, *a, **k):
        super().__init__(*a, **k); self.portal_open = False; self.hist = collections.deque()

    def step(self, hk):
        m = hk['mode_name']
        if m == 'title': return KEY['START'] if self.rng.random() < 0.5 else 0
        if m == 'class':
            for _ in range(self.cls): self.tap('RIGHT', 2, 4)
            self.tap('A', 2, 4); return 0
        if m == 'dead': self.portal_open = False; self.town_plan = None; return KEY['A'] if hk['frame'] % 8 < 4 else 0
        if m == 'victory': self.portal_open = False; self.town_plan = None; return KEY['A'] if hk['frame'] % 8 < 4 else 0
        if hk['menu_name'] != 'none': self.handle_menu(hk); return 0
        self.load_map(hk)
        pos = (hk['px'], hk['py'])
        if pos == self.lastpos and (getattr(self, 'lastkeys', 0) & 0xF0): self.stuck += 1
        elif pos != self.lastpos: self.stuck = 0
        self.lastpos = pos
        if self.unstick > 0:
            self.unstick -= 1; return self.unstick_keys | (KEY['A'] if self.unstick % 4 == 0 else 0)
        if self.stuck > 40:
            self.stuck = 0; self.unstick = 12; self.path = []; self.goal = None
            self.unstick_keys = self.rng.choice([KEY['UP'], KEY['DOWN'], KEY['LEFT'], KEY['RIGHT']])
            self.stats['unstick'] += 1
            return self.unstick_keys
        if m == 'dungeon' and getattr(self, 'prev_mode', None) == 'town': self.portal_open = False
        self.prev_mode = m
        if m == 'town':
            k = self.town(hk)
        else:
            self.town_plan = None
            self.floor_frames += 3
            k = self.dungeon(hk)
        self.lastkeys = k or 0
        return k

    def dungeon(self, hk):
        px, py = hk['px'], hk['py'] - 6
        hpf = hk['hp'] / max(1, hk['hpmax'])
        if self.potion_cd: self.potion_cd -= 1
        if hpf < self.drink_at and hk['lifepots'] and not self.potion_cd:
            self.potion_cd = 20; return KEY['L']
        if self.cls in (1, 2) and hk['mp'] < 6 and hk['manapots'] and hk['hp'] >= hk['hpmax'] and not self.potion_cd:
            self.potion_cd = 20; return KEY['L']
        mons = [mm for mm in self.e.monsters(hk) if not mm['flags'] & HIDDEN]  # burrowed lurkers cannot be hit
        near = [(abs(mm['x'] - px) + abs(mm['y'] - 6 - py), mm) for mm in mons]
        near.sort(key=lambda t: t[0])
        threat = [mm for d, mm in near if d < 100]
        if hpf < 0.3 and not hk['lifepots'] and hk['shards'] and threat is not None and len(threat) > 0:
            self.portal_open = True; self.use_shard(); self.stats['retreats'] += 1; return 0
        if hk['skillpts'] and not threat:
            if self.spend_skill(hk): return 0
        if self.equips and not threat and hk['bag_count'] and hk['frame'] % 300 < 3:
            if self.equip_upgrades(hk): return 0
        if self.sells and hk['bag_count'] >= 14 and hk['shards'] and not threat:
            self.portal_open = True; self.use_shard(); return 0
        # fight
        self.why = 'fight'
        self.tick = getattr(self, 'tick', 0) + 1
        if hk['dmg_dealt'] != getattr(self, 'last_dmg', -1): self.last_dmg = hk['dmg_dealt']; self.fight_idle = 0
        elif getattr(self, 'why', '') == 'fight': self.fight_idle = getattr(self, 'fight_idle', 0) + 1
        if getattr(self, 'fight_idle', 0) > 150: self.fight_idle = 0; self.ignore_until = self.tick + 300; self.stats['gave_up_fight'] += 1
        calm = self.tick < getattr(self, 'ignore_until', 0)
        engage = [(d, mm) for d, mm in near if (d < 30) or (not calm and (d < (90 if self.clears else 40) or (mm['flags'] & 16 and d < (160 if self.clears else 40))))]
        if engage and engage[0][0] > 30:
            # only chase targets that are close by walking, not just close in a straight line
            d, t = engage[0]
            p = bfs(self.cells, self.w, self.h, self.pcell(hk), {(t['x'] // 16, (t['y'] - 4) // 16)}, limit=600)
            if p is None or len(p) > 12: engage = []
        if engage:
            d, t = engage[0]
            tx, ty = t['x'], t['y'] - 6
            big = t['type'] == 4
            reach = 26 if big else 16
            if t['type'] == 7 and t['state'] == 4 and d < 90 and self.dodges:  # a brute winding up a charge: step out of its line
                sx, sy = (0, 1) if abs(tx - px) > abs(ty - py) else (1, 0)
                return self.steer(hk, hk['px'] + sx * 24, hk['py'] + sy * 24)
            if big and t['state'] == 2 and d < 48 and self.dodges:  # the boss flashes before a slam: step back
                sx = -1 if tx > px else 1
                sy = -1 if ty > py else 1
                return self.steer(hk, hk['px'] + sx * 20, hk['py'] + sy * 20)
            if self.cls == 0:
                if d <= reach + 4:
                    sk = hk['skillB']
                    if sk >= 0 and hk['mp'] >= SKILL_COST[0][sk] + 2 and (len(threat) >= 2 or big) and self.rng.random() < 0.6: return KEY['B']
                    if hk['skillR'] >= 0 and hk['mp'] >= SKILL_COST[0][hk['skillR']] + 4 and self.rng.random() < 0.2: return KEY['R']
                    return KEY['A'] | self.steer(hk, tx, ty + 6) if d > reach else KEY['A']
                k = self.go(hk, [(tx // 16, (ty + 4) // 16)], exact=(tx, ty + 6))
                return k or 0
            else:
                los = self.los(px, py, tx, ty)
                if d < 34:  # too close: blast it, or step away from it
                    sk = hk['skillB']
                    if self.rng.random() < 0.35:
                        sx = -1 if tx > px else 1 if tx < px else self.rng.choice((-1, 1))
                        sy = -1 if ty > py else 1 if ty < py else self.rng.choice((-1, 1))
                        return self.steer(hk, hk['px'] + sx * 16, hk['py'] + sy * 16)
                    if sk >= 0 and hk['mp'] >= SKILL_COST[self.cls][sk] + 1: return KEY['B']
                    return KEY['A']
                if d < 100 and los:
                    sk, sr = hk['skillB'], hk['skillR']
                    if sr >= 0 and hk['mp'] >= SKILL_COST[self.cls][sr] + 2 and (len(threat) >= 3 or big) and self.rng.random() < 0.4: return KEY['R']
                    if sk >= 0 and hk['mp'] >= SKILL_COST[self.cls][sk] + 1 and self.rng.random() < 0.7: return KEY['B']
                    return KEY['A']
                k = self.go(hk, [(tx // 16, (ty + 4) // 16)], exact=(tx, ty + 6))
                return k or 0
        # non-combat objective, kept until done so the bot does not flip between goals
        gs = self.e.grounds(hk)
        obj = getattr(self, 'obj', None)
        if obj is not None:
            obj['ttl'] -= 1
            if obj['ttl'] <= 0: obj = None
            elif obj['kind'] == 'ground' and not any(g['x'] == obj['x'] and g['y'] == obj['y'] and g['kind'] == obj['gk'] for g in gs): obj = None
            elif obj['kind'] == 'hunt' and not mons: obj = None
            elif obj['kind'] == 'stairs' and hk['floor'] != obj['floor']: obj = None
        if obj is None:
            obj = self.pick_objective(hk, gs, mons)
        self.obj = obj
        if obj is not None:
            self.why = obj['kind']
            if obj['kind'] == 'ground':
                k = self.go(hk, [(obj['x'] // 16, obj['y'] // 16)], exact=(obj['x'], obj['y']))
                if k is not None:
                    if obj['gk'] == GK['ITEM'] and abs(obj['x'] - hk['px']) < 8 and abs(obj['y'] - hk['py']) < 8: return KEY['A'] if hk['frame'] % 6 < 3 else 0
                    return k
                self.obj = None
            elif obj['kind'] == 'hunt':
                tgt = [(mm['x'] // 16, (mm['y'] - 4) // 16) for mm in mons]
                k = self.go(hk, tgt)
                if k: return k
                self.obj = None
            elif obj['kind'] == 'stairs':
                k = self.go(hk, [(hk['stairs_x'], hk['stairs_y'])])
                if k is not None: return k
                self.obj = None
        return self.rng.choice([KEY['UP'], KEY['DOWN'], KEY['LEFT'], KEY['RIGHT']])

class Rusher(Careful):
    name = 'rusher'; drink_at = 0.4; clears = False; equips = False; dodges = False
class Looter(Careful):
    name = 'looter'; sells = True; picks_common = True
class SlowLearner(Careful):
    name = 'slow'; drink_at = 0.25; equips = False; dodges = False
    def step(self, hk):
        # reacts to old information and makes mistakes
        self.hist.append(hk)
        old = self.hist[0] if len(self.hist) > 8 else hk
        if len(self.hist) > 8: self.hist.popleft()
        if self.rng.random() < 0.12: return self.rng.choice([KEY['A'], KEY['B'], KEY['UP'], KEY['LEFT'], 0, KEY['R']])
        if old['mode'] != hk['mode'] or old['menu'] != hk['menu']: old = hk
        if hk['skillpts'] and hk['level'] % 2 == 1: old = dict(old); old['skillpts'] = 0
        return super().step(old)
class Masher(Bot):
    name = 'masher'
    def __init__(self, *a, **k): super().__init__(*a, **k); self.cur = 0; self.left = 0
    def step(self, hk):
        if self.left <= 0:
            r = self.rng.random()
            if r < 0.6:
                self.cur = self.rng.choice([KEY['UP'], KEY['DOWN'], KEY['LEFT'], KEY['RIGHT'], KEY['UP'] | KEY['LEFT'], KEY['DOWN'] | KEY['RIGHT']])
                if self.rng.random() < 0.5: self.cur |= KEY['A']
            elif r < 0.97: self.cur = self.rng.choice([KEY['A'], KEY['B'], KEY['R'], KEY['L'], KEY['A'] | KEY['B'], 0])
            else: self.cur = self.rng.choice([KEY['START'], KEY['SELECT']])
            self.left = self.rng.randint(1, 12)
        self.left -= 1
        return self.cur

PROFILES = {'careful': Careful, 'rusher': Rusher, 'looter': Looter, 'slow': SlowLearner, 'masher': Masher}

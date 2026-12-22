"""Python driver for the Cinderdeep ROM on libmgba (through libgbashim.so)."""
import ctypes, os, struct
HERE = os.path.dirname(os.path.abspath(__file__))
_lib = ctypes.CDLL(os.path.join(HERE, 'libgbashim.so'))
_lib.emu_open.restype = ctypes.c_void_p; _lib.emu_open.argtypes = [ctypes.c_char_p]
for n, a, r in [('emu_close', [ctypes.c_void_p], None), ('emu_reset', [ctypes.c_void_p], None),
                ('emu_set_keys', [ctypes.c_void_p, ctypes.c_uint32], None), ('emu_run', [ctypes.c_void_p, ctypes.c_int], None),
                ('emu_frame', [ctypes.c_void_p], ctypes.c_uint32), ('emu_read8', [ctypes.c_void_p, ctypes.c_uint32], ctypes.c_uint32),
                ('emu_read', [ctypes.c_void_p, ctypes.c_uint32, ctypes.c_char_p, ctypes.c_int], None),
                ('emu_write8', [ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint8], None),
                ('emu_state_size', [ctypes.c_void_p], ctypes.c_size_t), ('emu_save_state', [ctypes.c_void_p, ctypes.c_char_p], ctypes.c_int),
                ('emu_load_state', [ctypes.c_void_p, ctypes.c_char_p], ctypes.c_int), ('emu_width', [ctypes.c_void_p], ctypes.c_uint),
                ('emu_height', [ctypes.c_void_p], ctypes.c_uint), ('emu_pixels', [ctypes.c_void_p, ctypes.c_char_p], None)]:
    f = getattr(_lib, n); f.argtypes = a; f.restype = r

KEY = dict(A=1, B=2, SELECT=4, START=8, RIGHT=16, LEFT=32, UP=64, DOWN=128, R=256, L=512)
HOOKS = 0x02000000
HOOK_FMT = '<IIIBBBBBBBBhhhhiiIIHH4HHHBBBBBBBBIIIIIIHHhhhhiIIIHHHHI12BbbBBIHHHHIIHH12B10HBBH3BBHH'
HOOK_FIELDS = ('magic version frame mode menu cls floor level deepest waystones boss_phase hp hpmax mp mpmax px py gold xp '
               'kills deaths d0 d1 d2 d3 potions_used levelups skillpts bag_count nmon nproj nground cursor lifepots manapots '
               'seed seed_override map_addr mon_addr ground_addr proj_addr map_w map_h stairs_x stairs_y entry_x entry_y boss_hp '
               'err_flags err_count player_addr gold_drops chests_opened damage_taken_hits boss_kills rng_draws '
               's0 s1 s2 s3 s4 s5 s6 s7 s8 s9 s10 s11 skillB skillR difficulty diff_unlocked dmg_dealt shards act_clears town_visits portal_uses '
               'state_hash crits trap_triggers lava_hits c0 c1 c2 c3 c4 c5 c6 c7 c8 c9 c10 c11 '
               'k0 k1 k2 k3 k4 k5 k6 k7 k8 k9 debug_diff debug_level heals_cast clear0 clear1 clear2 padh blinks explosions').split()
NSKILL = 12
HOOK_SIZE = struct.calcsize(HOOK_FMT)
MODES = ['title', 'class', 'town', 'dungeon', 'dead', 'victory']
MENUS = ['none', 'bag', 'hero', 'skills', 'shop', 'healer', 'waystone', 'map', 'stash']
MON_FMT = '<iihhhhBBBBBBBBhhhhiiBBh'; MON_SIZE = struct.calcsize(MON_FMT)
GROUND_FMT = '<hhBBBBHH12s'; GROUND_SIZE = struct.calcsize(GROUND_FMT)

class Emu:
    def __init__(self, rom):
        self.h = _lib.emu_open(rom.encode())
        if not self.h: raise RuntimeError('cannot open ' + rom)
        self.keys = 0
        self.ssize = _lib.emu_state_size(self.h)
    def close(self):
        if self.h: _lib.emu_close(self.h); self.h = None
    def __del__(self): self.close()
    def press(self, *names):
        self.keys = 0
        for n in names: self.keys |= KEY[n]
        _lib.emu_set_keys(self.h, self.keys)
    def set_keys(self, mask): self.keys = mask; _lib.emu_set_keys(self.h, mask)
    def run(self, frames=1): _lib.emu_run(self.h, frames)
    def tap(self, name, hold=2, after=2):
        self.press(name); self.run(hold); self.press(); self.run(after)
    def read(self, addr, n):
        b = ctypes.create_string_buffer(n); _lib.emu_read(self.h, addr, b, n); return b.raw
    def write8(self, addr, v): _lib.emu_write8(self.h, addr, v)
    def hooks(self):
        vals = struct.unpack(HOOK_FMT, self.read(HOOKS, HOOK_SIZE))
        d = dict(zip(HOOK_FIELDS, vals))
        d['mode_name'] = MODES[d['mode']] if d['mode'] < len(MODES) else '?'
        d['menu_name'] = MENUS[d['menu']] if d['menu'] < len(MENUS) else '?'
        return d
    def set_debug_start(self, diff, level):
        self.write8(HOOKS + 204, diff); self.write8(HOOKS + 205, level)
    def set_seed(self, seed):
        for i in range(4): self.write8(HOOKS + 72 + i, (seed >> (8 * i)) & 0xFF)
    def save_state(self):
        b = ctypes.create_string_buffer(self.ssize); _lib.emu_save_state(self.h, b); return b.raw
    def load_state(self, s): _lib.emu_load_state(self.h, s)
    def frame(self): return _lib.emu_frame(self.h)
    def screenshot(self, path=None):
        w, h = _lib.emu_width(self.h), _lib.emu_height(self.h)
        b = ctypes.create_string_buffer(w * h * 4); _lib.emu_pixels(self.h, b)
        from PIL import Image
        img = Image.frombytes('RGBA', (w, h), b.raw).convert('RGB')
        if path: img.save(path)
        return img
    def map_cells(self, hk):
        w, h = hk['map_w'], hk['map_h']
        return self.read(hk['map_addr'], w * h), w, h
    def monsters(self, hk):
        raw = self.read(hk['mon_addr'], MON_SIZE * 32); out = []
        for i in range(32):
            v = struct.unpack_from(MON_FMT, raw, i * MON_SIZE)
            x, y, hp, hpmax, dlo, dhi, typ, flags, state = v[0] >> 8, v[1] >> 8, v[2], v[3], v[4], v[5], v[6], v[7], v[8]
            if flags & 1: out.append(dict(x=x, y=y, hp=hp, hpmax=hpmax, type=typ, flags=flags, state=state))
        return out
    def grounds(self, hk):
        raw = self.read(hk['ground_addr'], GROUND_SIZE * 24); out = []
        for i in range(24):
            x, y, kind, alive, anim, pad, amount, pad2, it = struct.unpack_from(GROUND_FMT, raw, i * GROUND_SIZE)
            if alive: out.append(dict(x=x, y=y, kind=kind, rarity=it[1], base=it[0]))
        return out

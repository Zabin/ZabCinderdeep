// Items: base types, affixes, rarity rolls, names and the player's derived stats.
#include "common.h"
#include <string.h>

enum { K_MELEE, K_CASTER, K_BOW, K_ARMOR, K_JEWEL };
typedef struct { const char *name; u8 slot, kind, tier; u16 icon; s16 a, b, spell; } Base;
// a,b: damage range for weapons, armour for armour; spell: +% spell damage
static const Base BASES[] = {
    {"SHORT SWORD", SLOT_WEAPON, K_MELEE, 1, SPR_I_SWORD, 3, 6, 0},     {"HAND AXE", SLOT_WEAPON, K_MELEE, 1, SPR_I_AXE, 4, 7, 0},
    {"CLUB", SLOT_WEAPON, K_MELEE, 1, SPR_I_MACE, 2, 7, 0},             {"ASH STAFF", SLOT_WEAPON, K_CASTER, 1, SPR_I_STAFF, 2, 5, 10},
    {"BONE WAND", SLOT_WEAPON, K_CASTER, 1, SPR_I_WAND, 1, 4, 15},      {"SHORT BOW", SLOT_WEAPON, K_BOW, 1, SPR_I_BOW, 2, 6, 0},
    {"BROADSWORD", SLOT_WEAPON, K_MELEE, 2, SPR_I_SWORD, 6, 11, 0},     {"BATTLE AXE", SLOT_WEAPON, K_MELEE, 2, SPR_I_AXE, 7, 13, 0},
    {"FLANGED MACE", SLOT_WEAPON, K_MELEE, 2, SPR_I_MACE, 6, 14, 0},    {"EMBER STAFF", SLOT_WEAPON, K_CASTER, 2, SPR_I_STAFF, 4, 8, 20},
    {"GLASS WAND", SLOT_WEAPON, K_CASTER, 2, SPR_I_WAND, 2, 6, 25},     {"HUNTER BOW", SLOT_WEAPON, K_BOW, 2, SPR_I_BOW, 4, 10, 0},
    {"RUNEBLADE", SLOT_WEAPON, K_MELEE, 3, SPR_I_SWORD, 10, 17, 0},     {"GREAT AXE", SLOT_WEAPON, K_MELEE, 3, SPR_I_AXE, 12, 21, 0},
    {"WAR HAMMER", SLOT_WEAPON, K_MELEE, 3, SPR_I_MACE, 11, 22, 0},     {"KILN STAFF", SLOT_WEAPON, K_CASTER, 3, SPR_I_STAFF, 6, 12, 35},
    {"OBSIDIAN WAND", SLOT_WEAPON, K_CASTER, 3, SPR_I_WAND, 4, 9, 40},  {"WAR BOW", SLOT_WEAPON, K_BOW, 3, SPR_I_BOW, 7, 15, 0},
    {"LEATHER CAP", SLOT_HELM, K_ARMOR, 1, SPR_I_HELM, 2, 0, 0},        {"IRON HELM", SLOT_HELM, K_ARMOR, 2, SPR_I_HELM, 5, 0, 0},
    {"GREAT HELM", SLOT_HELM, K_ARMOR, 3, SPR_I_HELM, 9, 0, 0},         {"PADDED VEST", SLOT_BODY, K_ARMOR, 1, SPR_I_BODY, 4, 0, 0},
    {"CHAIN SHIRT", SLOT_BODY, K_ARMOR, 2, SPR_I_BODY, 10, 0, 0},       {"PLATE COAT", SLOT_BODY, K_ARMOR, 3, SPR_I_BODY, 18, 0, 0},
    {"WRAPS", SLOT_GLOVES, K_ARMOR, 1, SPR_I_GLOVES, 1, 0, 0},          {"GAUNTLETS", SLOT_GLOVES, K_ARMOR, 2, SPR_I_GLOVES, 3, 0, 0},
    {"WAR GAUNTLETS", SLOT_GLOVES, K_ARMOR, 3, SPR_I_GLOVES, 6, 0, 0},  {"SANDALS", SLOT_BOOTS, K_ARMOR, 1, SPR_I_BOOTS, 1, 0, 0},
    {"GREAVES", SLOT_BOOTS, K_ARMOR, 2, SPR_I_BOOTS, 3, 0, 0},          {"IRON BOOTS", SLOT_BOOTS, K_ARMOR, 3, SPR_I_BOOTS, 6, 0, 0},
    {"COPPER RING", SLOT_RING, K_JEWEL, 1, SPR_I_RING, 0, 0, 0},        {"SILVER RING", SLOT_RING, K_JEWEL, 2, SPR_I_RING, 0, 0, 0},
    {"GOLD RING", SLOT_RING, K_JEWEL, 3, SPR_I_RING, 0, 0, 0},          {"BONE CHARM", SLOT_AMULET, K_JEWEL, 1, SPR_I_AMULET, 0, 0, 0},
    {"EMBER AMULET", SLOT_AMULET, K_JEWEL, 2, SPR_I_AMULET, 0, 0, 0},   {"KILN HEART", SLOT_AMULET, K_JEWEL, 3, SPR_I_AMULET, 0, 0, 0},
    // tier 4: found on Veteran and Inferno
    {"CINDER BLADE", SLOT_WEAPON, K_MELEE, 4, SPR_I_SWORD, 15, 25, 0},  {"MAGMA MAUL", SLOT_WEAPON, K_MELEE, 4, SPR_I_MACE, 16, 30, 0},
    {"PYRE STAFF", SLOT_WEAPON, K_CASTER, 4, SPR_I_STAFF, 9, 17, 50},   {"SOOT WAND", SLOT_WEAPON, K_CASTER, 4, SPR_I_WAND, 6, 12, 55},
    {"ASHEN BOW", SLOT_WEAPON, K_BOW, 4, SPR_I_BOW, 10, 21, 0},         {"WARDEN HELM", SLOT_HELM, K_ARMOR, 4, SPR_I_HELM, 14, 0, 0},
    {"KILN PLATE", SLOT_BODY, K_ARMOR, 4, SPR_I_BODY, 28, 0, 0},        {"DEEP GAUNTLETS", SLOT_GLOVES, K_ARMOR, 4, SPR_I_GLOVES, 10, 0, 0},
    {"LAVA TREADS", SLOT_BOOTS, K_ARMOR, 4, SPR_I_BOOTS, 10, 0, 0},     {"OBSIDIAN RING", SLOT_RING, K_JEWEL, 4, SPR_I_RING, 0, 0, 0},
    {"WARDEN SEAL", SLOT_AMULET, K_JEWEL, 4, SPR_I_AMULET, 0, 0, 0},
};
// items found deeper than floor 5 of Normal grow stronger: base damage, armour and affixes scale with item level
static int ilvl_scale(const Item *it) { return (it->rarity != RAR_RELIC && it->ilvl > 5) ? 100 + 8 * (it->ilvl - 5) : 100; }
const u8 BASE_COUNT = sizeof(BASES) / sizeof(BASES[0]);

enum { A_FIRE, A_ATKSPD, A_LIFE, A_ARMOR, A_DMGPCT, A_MANA, A_SPELL, A_MOVE, A_GOLD, A_MF, A_CRIT, A_STUN,
       A_MIGHT, A_AGI, A_WILL, A_VIG, A_FIRERES, A_LEECH, A_MEND, A_THORNS, A_FOCUS, A_WARD, A_SKILLS, A_LIFEKILL, A_MANAKILL, A_COUNT };
#define A_FIRST_SUFFIX A_MIGHT
static const char *const AFF_NAME[A_COUNT] = {
    "SEARING", "KEEN", "STOUT", "STURDY", "BRUTAL", "MYSTIC", "FERVENT", "SWIFT", "GILDED", "LUCKY", "DEADLY", "CRUSHING",
    "OF THE OX", "OF THE FOX", "OF THE OWL", "OF THE BEAR", "OF EMBERS", "OF LEECHING", "OF MENDING",
    "OF THORNS", "OF FOCUS", "OF WARDING", "OF THE SAGE", "OF THE GHOUL", "OF ECHOES"};
static const char *const AFF_DESC[A_COUNT] = {
    "+FIRE DMG", "% ATK SPEED", "+LIFE", "+ARMOR", "% DAMAGE", "+MANA", "% SPELL DMG", "% MOVE SPEED",
    "% GOLD FIND", "% MAGIC FIND", "% CRIT CHANCE", "% STUN CHANCE", "+MIGHT", "+AGILITY", "+WILL", "+VIGOR", "% FIRE RESIST",
    "LIFE PER HIT", "LIFE REGEN", "THORNS", "MANA REGEN", "DMG REDUCED", "+ALL SKILLS", "LIFE PER KILL", "MANA PER KILL"};
// roll ranges per tier (ilvl 1-2, 3-4, 5+)
static const u8 AFF_RANGE[A_COUNT][3][2] = {
    {{1,3},{2,6},{4,9}}, {{8,12},{12,18},{18,25}}, {{5,10},{10,18},{18,30}}, {{3,6},{6,12},{10,20}},
    {{10,20},{20,35},{35,50}}, {{5,10},{10,20},{20,30}}, {{10,20},{20,35},{35,50}}, {{5,7},{8,11},{12,15}},
    {{20,40},{40,70},{70,100}}, {{10,20},{20,35},{35,50}}, {{3,5},{5,8},{8,12}}, {{4,7},{7,10},{10,15}},
    {{2,4},{4,7},{7,10}}, {{2,4},{4,7},{7,10}}, {{2,4},{4,7},{7,10}}, {{2,4},{4,7},{7,10}},
    {{8,15},{15,25},{25,35}}, {{1,1},{1,2},{2,3}}, {{1,1},{1,2},{2,3}}, {{2,4},{4,7},{7,12}},
    {{1,1},{1,2},{2,3}}, {{1,1},{1,2},{2,3}}, {{1,1},{1,1},{1,2}}, {{1,3},{2,4},{3,6}}, {{1,2},{1,3},{2,4}}};
// which slots an affix may appear on (bit per slot: weapon 1, helm 2, body 4, gloves 8, boots 16, ring 32, amulet 64)
#define SW 1
#define SA 0x1E
#define SJ 0x60
static const u8 AFF_SLOTS[A_COUNT] = {
    SW|SJ|8, SW|8|SJ, SA|SJ, SA, SW|SJ, SA|SJ|SW, SW|SJ|2, 16|4, SA|SJ, SA|SJ, SW|8|SJ, SW|8,
    0x7F, 0x7F, 0x7F, 0x7F, SA|SJ, SW|8|SJ, SA|SJ, 4|2, SA|SJ|SW, SA, SW|2|64, SW|SJ|8, SW|SJ|2};

// Relics: fixed named items. base, affixes and values.
typedef struct { const char *name; u8 base; u8 naff; u8 aff[4]; u8 val[4]; } Relic;
#define NRELIC 8
static const Relic RELICS[NRELIC] = {
    {"THE FIRST PICK", 7, 4, {A_DMGPCT, A_LEECH, A_MIGHT, A_ATKSPD}, {60, 3, 8, 15}},
    {"WARDENS COAL", 32, 4, {A_FIRE, A_FIRERES, A_LIFE, A_MF}, {8, 30, 20, 40}},
    {"HEARTHGUARD", 22, 4, {A_ARMOR, A_LIFE, A_MEND, A_WARD}, {25, 30, 3, 3}},
    {"CINDERSONG", 9, 4, {A_SPELL, A_MANA, A_WILL, A_FOCUS}, {60, 25, 8, 3}},
    {"GREYFEATHER", 11, 4, {A_DMGPCT, A_CRIT, A_AGI, A_ATKSPD}, {70, 15, 8, 20}},
    {"MINERS LANTERN", 19, 4, {A_SKILLS, A_MF, A_LIFE, A_FIRERES}, {1, 50, 25, 20}},
    {"STONEBLOOD", 34, 4, {A_VIG, A_LEECH, A_ARMOR, A_LIFEKILL}, {10, 2, 20, 4}},
    {"EMBERSTEP", 28, 4, {A_MOVE, A_AGI, A_FIRERES, A_WARD}, {15, 6, 25, 2}},
};
static const char *const RARE_A[8] = {"ASH", "GLOOM", "DREAD", "EMBER", "IRON", "GRIM", "SOOT", "RUIN"};
static const char *const RARE_B[8] = {"FANG", "GUARD", "CROWN", "GRIP", "STRIDE", "LOOP", "BITE", "SHELL"};

int item_kind(const Item *it) { return it->base < BASE_COUNT ? BASES[it->base].kind : -1; }
static const u8 PASSIVE[CLS_COUNT][NSKILL] = {{0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0}, {0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0}, {0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0}};
int skill_is_passive(int s) { return s >= 0 && s < NSKILL && PASSIVE[pl.cls][s]; }
int skill_level(int s) { return (s >= 0 && s < NSKILL && pl.skill[s]) ? pl.skill[s] + pl.allskills : 0; }

int item_valid(const Item *it) {
    if (it->base >= BASE_COUNT) return it->base == 0xFF && it->rarity == 0 && it->naff == 0;
    if (it->rarity > RAR_RELIC || it->naff > 4) return 0;
    for (int i = 0; i < it->naff; i++) if (it->aff[i] >= A_COUNT) return 0;
    if (it->rarity == RAR_RELIC && it->ilvl >= NRELIC) return 0;  // ilvl holds relic id
    return 1;
}
int item_slot(const Item *it) { return BASES[it->base].slot; }
int item_icon(const Item *it) { return BASES[it->base].icon; }

void item_make_base(Item *it, int base) {
    memset(it, 0, sizeof(*it)); it->base = base; it->ilvl = 1;
}

int item_roll_rarity(int quality, int mf) {
    // quality: 0 normal kill, 1 champion, 2 elite leader, 3 chest, 4 boss. Returns -1 for no item.
    int r = rndr(0, 9999);
    int bonus = 100 + mf;
    int relic = 14 * bonus / 100, rare = 110 * bonus / 100, magic = 625 * bonus / 100, common = 1667;
    if (quality == 1) { relic *= 2; rare *= 2; magic *= 2; }
    if (quality == 3) { relic *= 2; rare *= 2; magic *= 2; common = 10000; }
    if (quality == 2) { relic = 250; rare = 2500; magic = 10000; }
    if (quality == 4) { relic = 1500; rare = 10000; magic = 10000; }
    if (r < relic) return RAR_RELIC;
    if (r < relic + rare) return RAR_RARE;
    if (r < relic + rare + magic) return RAR_MAGIC;
    if (r < relic + rare + magic + common) return RAR_COMMON;
    return -1;
}

void item_roll(Item *it, int ilvl, int rarity) {
    if (rarity == RAR_RELIC) {
        int id = rndr(0, NRELIC - 1);
        const Relic *r = &RELICS[id];
        memset(it, 0, sizeof(*it));
        it->base = r->base; it->rarity = RAR_RELIC; it->ilvl = id; it->naff = r->naff;
        for (int i = 0; i < 4; i++) { it->aff[i] = r->aff[i]; it->val[i] = r->val[i]; }
        return;
    }
    // pick a base appropriate to item level: the highest tier allowed is most likely
    int maxt = ilvl <= 2 ? 1 : ilvl <= 4 ? 2 : ilvl <= 8 ? 3 : 4;
    int b;
    for (int tries = 0; ; tries++) {
        b = rndr(0, BASE_COUNT - 1);
        int tier = BASES[b].tier;
        if (tier > maxt && tries < 40) continue;
        if (tier < maxt && rndr(0, 2) && tries < 40) continue;
        break;
    }
    if (BASES[b].kind == K_JEWEL && rarity == RAR_COMMON) rarity = RAR_MAGIC;
    memset(it, 0, sizeof(*it));
    it->base = b; it->rarity = rarity; it->ilvl = ilvl;
    int n = rarity == RAR_MAGIC ? rndr(1, 2) : rarity == RAR_RARE ? rndr(3, 4) : 0;
    int tier = ilvl <= 2 ? 0 : ilvl <= 4 ? 1 : 2;
    int slotbit = 1 << BASES[b].slot;
    int haspre = 0, hassuf = 0;
    for (int i = 0; i < n; i++) {
        for (int tries = 0; tries < 40; tries++) {
            int a = rndr(0, A_COUNT - 1);
            if (!(AFF_SLOTS[a] & slotbit)) continue;
            int dup = 0;
            for (int j = 0; j < it->naff; j++) if (it->aff[j] == a) dup = 1;
            if (dup) continue;
            if (rarity == RAR_MAGIC) {  // magic: at most one prefix and one suffix
                if (a < A_FIRST_SUFFIX && haspre) continue;
                if (a >= A_FIRST_SUFFIX && hassuf) continue;
            }
            if (a < A_FIRST_SUFFIX) haspre = 1; else hassuf = 1;
            it->aff[it->naff] = a;
            int v = rndr(AFF_RANGE[a][tier][0], AFF_RANGE[a][tier][1]);
            if (a != A_SKILLS && ilvl > 5) { v = v * (100 + 8 * (ilvl - 5)) / 100; if (v > 255) v = 255; }
            it->val[it->naff] = v;
            it->naff++;
            break;
        }
    }
    if (rarity == RAR_RARE) it->val[3] |= 0;  // name seed comes from base+ilvl+first value
}

static void cat(char *d, const char *s) { while (*d) d++; while (*s) *d++ = *s++; *d = 0; }

static void item_name_full(const Item *it, char *out);
void item_name(const Item *it, char *out) {   // at most 29 characters so it fits the screen and callers' buffers
    char full[64]; item_name_full(it, full);
    int i = 0; for (; i < 29 && full[i]; i++) out[i] = full[i];
    out[i] = 0;
}
static void item_name_full(const Item *it, char *out) {
    out[0] = 0;
    if (it->rarity == RAR_RELIC) { cat(out, RELICS[it->ilvl].name); return; }
    if (it->rarity == RAR_RARE) {
        int s = it->base * 7 + it->val[0] * 3 + it->aff[1];
        cat(out, RARE_A[s & 7]); cat(out, " "); cat(out, RARE_B[(s >> 3) & 7]); return;
    }
    if (it->rarity == RAR_MAGIC) {
        for (int i = 0; i < it->naff; i++) if (it->aff[i] < A_FIRST_SUFFIX) { cat(out, AFF_NAME[it->aff[i]]); cat(out, " "); }
    }
    cat(out, BASES[it->base].name);
    if (it->rarity == RAR_MAGIC) {
        for (int i = 0; i < it->naff; i++) if (it->aff[i] >= A_FIRST_SUFFIX) { cat(out, " "); cat(out, AFF_NAME[it->aff[i]]); }
    }
}

void num_to_str(s32 v, char *out) {
    char tmp[12]; int n = 0, neg = v < 0;
    if (neg) v = -v;
    do { tmp[n++] = '0' + v % 10; v /= 10; } while (v && n < 11);
    int i = 0; if (neg) out[i++] = '-';
    while (n) out[i++] = tmp[--n];
    out[i] = 0;
}

// line 0: base stats, 1..4: affixes. Returns empty string if nothing.
void item_desc(const Item *it, int line, char *out) {
    char n[12]; out[0] = 0;
    const Base *b = &BASES[it->base];
    if (line == 0) {
        if (b->slot == SLOT_WEAPON) {
            cat(out, "DAMAGE "); num_to_str(b->a * ilvl_scale(it) / 100, n); cat(out, n); cat(out, "-"); num_to_str(b->b * ilvl_scale(it) / 100, n); cat(out, n);
            if (b->spell) { cat(out, " SPELL+"); num_to_str(b->spell, n); cat(out, n); cat(out, "%"); }
        } else if (b->slot == SLOT_RING) { cat(out, "RING"); }
        else if (b->slot == SLOT_AMULET) { cat(out, "AMULET"); }
        else { cat(out, "ARMOR "); num_to_str(b->a * ilvl_scale(it) / 100, n); cat(out, n); }
        return;
    }
    int i = line - 1;
    if (i >= it->naff) return;
    int a = it->aff[i];
    num_to_str(it->val[i], n);
    if (AFF_DESC[a][0] != '%' && AFF_DESC[a][0] != '+') { cat(out, n); cat(out, " "); cat(out, AFF_DESC[a]); }
    else if (AFF_DESC[a][0] == '%') { cat(out, "+"); cat(out, n); cat(out, AFF_DESC[a]); }
    else { cat(out, "+"); cat(out, n); cat(out, AFF_DESC[a] + 1); }
}

int item_value(const Item *it) {
    int v = 5 + BASES[it->base].tier * 10 + it->ilvl * 2;
    if (it->rarity == RAR_MAGIC) v = v * 3;
    if (it->rarity == RAR_RARE) v = v * 8;
    if (it->rarity == RAR_RELIC) v = 400;
    return v;
}

void player_recalc(void) {
    s16 add[A_COUNT]; memset(add, 0, sizeof(add));
    int wlo = 1, whi = 2, spell = 0, armor = 0;
    for (int s = 0; s < SLOT_COUNT; s++) {
        Item *it = &pl.equip[s];
        if (it->base >= BASE_COUNT) continue;
        const Base *b = &BASES[it->base];
        int sc = ilvl_scale(it);
        if (s == SLOT_WEAPON) { wlo = b->a * sc / 100; whi = b->b * sc / 100; spell += b->spell; }
        else if (s != SLOT_RING) armor += b->a * sc / 100;
        for (int i = 0; i < it->naff; i++) add[it->aff[i]] += it->val[i];
    }
    int might = pl.might + add[A_MIGHT], agi = pl.agi + add[A_AGI], will = pl.will + add[A_WILL], vig = pl.vig + add[A_VIG];
    int c = pl.cls;
    pl.allskills = add[A_SKILLS];
    static const u8 HPB[3] = {50, 42, 46}, HPL[3] = {6, 5, 5}, MPB[3] = {12, 24, 16}, MPL[3] = {1, 3, 2};
    pl.hpmax = HPB[c] + vig * 4 + pl.level * HPL[c] + add[A_LIFE];
    if (c == CLS_VANGUARD) pl.hpmax += pl.hpmax * skill_level(10) * 6 / 100;  // Iron Will
    pl.mpmax = MPB[c] + will * 2 + pl.level * MPL[c] + add[A_MANA] + (c == CLS_ASHCALLER ? skill_level(3) * 5 : 0);
    pl.dmg_pct = 100 + add[A_DMGPCT] + (c == CLS_VANGUARD ? might * 3 : c == CLS_STALKER ? agi * 3 : will * 2) + (pl.rally ? 10 : 0);
    pl.spell_pct = 100 + spell + add[A_SPELL] + will * 3 + (c == CLS_ASHCALLER ? skill_level(9) * 10 : 0);  // Kiln Heart
    pl.dlo = wlo; pl.dhi = whi;
    pl.firedmg_lo = add[A_FIRE] / 2 + (add[A_FIRE] ? 1 : 0); pl.firedmg_hi = add[A_FIRE];
    pl.armor = armor + add[A_ARMOR] + agi / 2;
    if (c == CLS_VANGUARD) pl.armor += pl.armor * skill_level(3) * 15 / 100 + skill_level(3) * 3 + skill_level(10) * 2;
    pl.atkspd = add[A_ATKSPD] + agi;
    pl.movespd = add[A_MOVE];
    pl.leech = add[A_LEECH]; pl.mending = add[A_MEND]; pl.thorns = add[A_THORNS];
    pl.focus = add[A_FOCUS] + (c == CLS_ASHCALLER ? skill_level(3) : 0);
    static const s8 RES_PENALTY[NDIFF] = {0, 20, 40};  // harder difficulties burn hotter
    pl.warding = add[A_WARD]; pl.fireres = (add[A_FIRERES] > 75 ? 75 : add[A_FIRERES]) - RES_PENALTY[difficulty];
    pl.gold_pct = add[A_GOLD]; pl.mf_pct = add[A_MF];
    pl.dodge = agi / 2 > 25 ? 25 : agi / 2;
    if (c == CLS_STALKER) { pl.dodge += skill_level(7) * 4; if (pl.dodge > 40) pl.dodge = 40; }
    pl.crit = add[A_CRIT] + (c == CLS_STALKER ? agi / 4 + skill_level(6) * 5 : 0); if (pl.crit > 60) pl.crit = 60;
    pl.lifekill = add[A_LIFEKILL]; pl.manakill = add[A_MANAKILL]; pl.stunpct = add[A_STUN];
    if (pl.hp > pl.hpmax) pl.hp = pl.hpmax;
    if (pl.mp > pl.mpmax) pl.mp = pl.mpmax;
}

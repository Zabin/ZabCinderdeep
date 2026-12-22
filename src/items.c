// Items: base types, affixes, rarity rolls, names and the player's derived stats.
#include "common.h"
#include <string.h>

typedef struct { const char *name; u8 slot, icon_off, tier; s16 a, b, spell; } Base;
// a,b: damage range for weapons, armour for armour; spell: +% spell damage
static const Base BASES[] = {
    {"SHORT SWORD", SLOT_WEAPON, 0, 1, 3, 6, 0},   {"HAND AXE", SLOT_WEAPON, 1, 1, 4, 7, 0},
    {"CLUB", SLOT_WEAPON, 2, 1, 2, 7, 0},          {"ASH STAFF", SLOT_WEAPON, 3, 1, 2, 5, 10},
    {"BONE WAND", SLOT_WEAPON, 4, 1, 1, 4, 15},    {"BROADSWORD", SLOT_WEAPON, 0, 2, 6, 11, 0},
    {"BATTLE AXE", SLOT_WEAPON, 1, 2, 7, 13, 0},   {"FLANGED MACE", SLOT_WEAPON, 2, 2, 6, 14, 0},
    {"EMBER STAFF", SLOT_WEAPON, 3, 2, 4, 8, 20},  {"GLASS WAND", SLOT_WEAPON, 4, 2, 2, 6, 25},
    {"LEATHER CAP", SLOT_HELM, 5, 1, 2, 0, 0},     {"IRON HELM", SLOT_HELM, 5, 2, 5, 0, 0},
    {"PADDED VEST", SLOT_BODY, 6, 1, 4, 0, 0},     {"CHAIN SHIRT", SLOT_BODY, 6, 2, 10, 0, 0},
    {"WRAPS", SLOT_GLOVES, 7, 1, 1, 0, 0},         {"GAUNTLETS", SLOT_GLOVES, 7, 2, 3, 0, 0},
    {"SANDALS", SLOT_BOOTS, 8, 1, 1, 0, 0},        {"GREAVES", SLOT_BOOTS, 8, 2, 3, 0, 0},
    {"COPPER RING", SLOT_RING, 9, 1, 0, 0, 0},     {"SILVER RING", SLOT_RING, 9, 2, 0, 0, 0},
};
const u8 BASE_COUNT = sizeof(BASES) / sizeof(BASES[0]);

enum { A_FIRE, A_ATKSPD, A_LIFE, A_ARMOR, A_DMGPCT, A_MANA, A_SPELL, A_MOVE, A_GOLD, A_MF,
       A_MIGHT, A_AGI, A_WILL, A_VIG, A_FIRERES, A_LEECH, A_MEND, A_THORNS, A_FOCUS, A_WARD, A_COUNT };
static const char *const AFF_NAME[A_COUNT] = {
    "SEARING", "KEEN", "STOUT", "STURDY", "BRUTAL", "MYSTIC", "FERVENT", "SWIFT", "GILDED", "LUCKY",
    "OF THE OX", "OF THE FOX", "OF THE OWL", "OF THE BEAR", "OF EMBERS", "OF LEECHING", "OF MENDING",
    "OF THORNS", "OF FOCUS", "OF WARDING"};
static const char *const AFF_DESC[A_COUNT] = {
    "+FIRE DMG", "% ATK SPEED", "+LIFE", "+ARMOR", "% DAMAGE", "+MANA", "% SPELL DMG", "% MOVE SPEED",
    "% GOLD FIND", "% MAGIC FIND", "+MIGHT", "+AGILITY", "+WILL", "+VIGOR", "% FIRE RESIST",
    "LIFE PER HIT", "LIFE REGEN", "THORNS", "MANA REGEN", "DMG REDUCED"};
// roll ranges per tier (ilvl 1-2, 3-4, 5+)
static const u8 AFF_RANGE[A_COUNT][3][2] = {
    {{1,3},{2,6},{4,9}}, {{8,12},{12,18},{18,25}}, {{5,10},{10,18},{18,30}}, {{3,6},{6,12},{10,20}},
    {{10,20},{20,35},{35,50}}, {{5,10},{10,20},{20,30}}, {{10,20},{20,35},{35,50}}, {{5,7},{8,11},{12,15}},
    {{20,40},{40,70},{70,100}}, {{10,20},{20,35},{35,50}}, {{2,4},{4,7},{7,10}}, {{2,4},{4,7},{7,10}},
    {{2,4},{4,7},{7,10}}, {{2,4},{4,7},{7,10}}, {{8,15},{15,25},{25,35}}, {{1,1},{1,2},{2,3}},
    {{1,1},{1,2},{2,3}}, {{2,4},{4,7},{7,12}}, {{1,1},{1,2},{2,3}}, {{1,1},{1,2},{2,3}}};
// which slots an affix may appear on (bit per slot)
#define SW 1
#define SA 0x1E
#define SR 0x20
static const u8 AFF_SLOTS[A_COUNT] = {
    SW|SR|8, SW|8, SA|SR, SA, SW|SR, SA|SR|SW, SW|SR|2, 16|4, SA|SR, SA|SR,
    0x3F, 0x3F, 0x3F, 0x3F, SA|SR, SW|8|SR, SA|SR, 4|2, SA|SR|SW, SA};

// Relics: fixed named items. base, affixes and values.
typedef struct { const char *name; u8 base; u8 naff; u8 aff[4]; u8 val[4]; } Relic;
static const Relic RELICS[4] = {
    {"THE FIRST PICK", 6, 4, {A_DMGPCT, A_LEECH, A_MIGHT, A_ATKSPD}, {60, 3, 8, 15}},
    {"WARDENS COAL", 19, 4, {A_FIRE, A_FIRERES, A_LIFE, A_MF}, {8, 30, 20, 40}},
    {"HEARTHGUARD", 13, 4, {A_ARMOR, A_LIFE, A_MEND, A_WARD}, {25, 30, 3, 3}},
    {"CINDERSONG", 8, 4, {A_SPELL, A_MANA, A_WILL, A_FOCUS}, {60, 25, 8, 3}},
};
static const char *const RARE_A[8] = {"ASH", "GLOOM", "DREAD", "EMBER", "IRON", "GRIM", "SOOT", "RUIN"};
static const char *const RARE_B[8] = {"FANG", "GUARD", "CROWN", "GRIP", "STRIDE", "LOOP", "BITE", "SHELL"};

int item_valid(const Item *it) {
    if (it->base >= BASE_COUNT) return it->base == 0xFF && it->rarity == 0 && it->naff == 0;
    if (it->rarity > RAR_RELIC || it->naff > 4) return 0;
    for (int i = 0; i < it->naff; i++) if (it->aff[i] >= A_COUNT) return 0;
    if (it->rarity == RAR_RELIC && it->ilvl >= 4) return 0;  // ilvl holds relic id
    return 1;
}
int item_slot(const Item *it) { return BASES[it->base].slot; }
int item_icon(const Item *it) { return SPR_I_SWORD + BASES[it->base].icon_off; }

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
        int id = rndr(0, 3);
        const Relic *r = &RELICS[id];
        memset(it, 0, sizeof(*it));
        it->base = r->base; it->rarity = RAR_RELIC; it->ilvl = id; it->naff = r->naff;
        for (int i = 0; i < 4; i++) { it->aff[i] = r->aff[i]; it->val[i] = r->val[i]; }
        return;
    }
    // pick a base appropriate to item level
    int b;
    for (int tries = 0; ; tries++) {
        b = rndr(0, BASE_COUNT - 1);
        int tier = BASES[b].tier;
        if (tier == 2 && ilvl < 3 && tries < 20) continue;
        if (tier == 1 && ilvl >= 4 && rndr(0, 2) && tries < 20) continue;
        if (BASES[b].slot == SLOT_RING && rarity == RAR_COMMON) { rarity = RAR_MAGIC; }
        break;
    }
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
                if (a < A_MIGHT && haspre) continue;
                if (a >= A_MIGHT && hassuf) continue;
            }
            if (a < A_MIGHT) haspre = 1; else hassuf = 1;
            it->aff[it->naff] = a;
            it->val[it->naff] = rndr(AFF_RANGE[a][tier][0], AFF_RANGE[a][tier][1]);
            it->naff++;
            break;
        }
    }
    if (rarity == RAR_RARE) it->val[3] |= 0;  // name seed comes from base+ilvl+first value
}

static void cat(char *d, const char *s) { while (*d) d++; while (*s) *d++ = *s++; *d = 0; }

void item_name(const Item *it, char *out) {
    out[0] = 0;
    if (it->rarity == RAR_RELIC) { cat(out, RELICS[it->ilvl].name); return; }
    if (it->rarity == RAR_RARE) {
        int s = it->base * 7 + it->val[0] * 3 + it->aff[1];
        cat(out, RARE_A[s & 7]); cat(out, " "); cat(out, RARE_B[(s >> 3) & 7]); return;
    }
    if (it->rarity == RAR_MAGIC) {
        for (int i = 0; i < it->naff; i++) if (it->aff[i] < A_MIGHT) { cat(out, AFF_NAME[it->aff[i]]); cat(out, " "); }
    }
    cat(out, BASES[it->base].name);
    if (it->rarity == RAR_MAGIC) {
        for (int i = 0; i < it->naff; i++) if (it->aff[i] >= A_MIGHT) { cat(out, " "); cat(out, AFF_NAME[it->aff[i]]); }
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
            cat(out, "DAMAGE "); num_to_str(b->a, n); cat(out, n); cat(out, "-"); num_to_str(b->b, n); cat(out, n);
            if (b->spell) { cat(out, " SPELL+"); num_to_str(b->spell, n); cat(out, n); cat(out, "%"); }
        } else if (b->slot == SLOT_RING) { cat(out, "RING"); }
        else { cat(out, "ARMOR "); num_to_str(b->a, n); cat(out, n); }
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
        if (s == SLOT_WEAPON) { wlo = b->a; whi = b->b; spell += b->spell; }
        else if (s != SLOT_RING) armor += b->a;
        for (int i = 0; i < it->naff; i++) add[it->aff[i]] += it->val[i];
    }
    int might = pl.might + add[A_MIGHT], agi = pl.agi + add[A_AGI], will = pl.will + add[A_WILL], vig = pl.vig + add[A_VIG];
    int vang = pl.cls == CLS_VANGUARD;
    pl.hpmax = (vang ? 50 : 42) + vig * 4 + pl.level * (vang ? 6 : 5) + add[A_LIFE];
    pl.mpmax = (vang ? 12 : 24) + will * 2 + pl.level * (vang ? 1 : 3) + add[A_MANA] + pl.skill[3] * (vang ? 0 : 5);
    pl.dmg_pct = 100 + add[A_DMGPCT] + (vang ? might * 3 : will * 2) + (pl.rally ? 10 : 0);
    pl.spell_pct = 100 + spell + add[A_SPELL] + will * 3;
    pl.dlo = wlo; pl.dhi = whi;
    pl.firedmg_lo = add[A_FIRE] / 2 + (add[A_FIRE] ? 1 : 0); pl.firedmg_hi = add[A_FIRE];
    pl.armor = armor + add[A_ARMOR] + agi / 2;
    if (vang) pl.armor += pl.armor * pl.skill[3] * 15 / 100 + pl.skill[3] * 3;
    pl.atkspd = add[A_ATKSPD] + agi;
    pl.movespd = add[A_MOVE];
    pl.leech = add[A_LEECH]; pl.mending = add[A_MEND]; pl.thorns = add[A_THORNS];
    pl.focus = add[A_FOCUS] + (vang ? 0 : pl.skill[3]);
    pl.warding = add[A_WARD]; pl.fireres = add[A_FIRERES] > 75 ? 75 : add[A_FIRERES];
    pl.gold_pct = add[A_GOLD]; pl.mf_pct = add[A_MF];
    pl.dodge = agi / 2 > 25 ? 25 : agi / 2;
    if (pl.hp > pl.hpmax) pl.hp = pl.hpmax;
    if (pl.mp > pl.mpmax) pl.mp = pl.mpmax;
}

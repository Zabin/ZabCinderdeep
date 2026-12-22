// Simple sound effects on the GBA's square and noise channels.
#include "common.h"
void sfx_init(void) {
    REG_SOUNDCNT_X = 0x80;
    REG_SOUNDCNT_L = 0x9977;
    REG_SOUNDCNT_H = 2;
}
void sfx(int id) {
    switch (id) {
    case SFX_HIT: REG_SOUND4CNT_L = 0xA100; REG_SOUND4CNT_H = 0x8033; break;
    case SFX_DIE: REG_SOUND4CNT_L = 0xF300; REG_SOUND4CNT_H = 0x8055; break;
    case SFX_PICK: REG_SOUND1CNT_L = 0x0016; REG_SOUND1CNT_H = 0xA180; REG_SOUND1CNT_X = 0x8000 | 1750; break;
    case SFX_LEVEL: REG_SOUND1CNT_L = 0x0027; REG_SOUND1CNT_H = 0xF380; REG_SOUND1CNT_X = 0x8000 | 1600; break;
    case SFX_POTION: REG_SOUND1CNT_L = 0x001F; REG_SOUND1CNT_H = 0xB280; REG_SOUND1CNT_X = 0x8000 | 1400; break;
    case SFX_CAST: REG_SOUND1CNT_L = 0x002E; REG_SOUND1CNT_H = 0x9140; REG_SOUND1CNT_X = 0x8000 | 1500; break;
    case SFX_MENU: REG_SOUND1CNT_L = 0; REG_SOUND1CNT_H = 0x6080; REG_SOUND1CNT_X = 0x8000 | 1800; break;
    case SFX_STAIRS: REG_SOUND1CNT_L = 0x001E; REG_SOUND1CNT_H = 0xC380; REG_SOUND1CNT_X = 0x8000 | 1300; break;
    }
}

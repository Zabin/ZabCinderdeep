// Minimal GBA hardware definitions for Cinderdeep (written for this project).
#ifndef GBA_H
#define GBA_H
#include <stdint.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32;
typedef int8_t s8; typedef int16_t s16; typedef int32_t s32;
#define REG16(a) (*(volatile u16*)(a))
#define REG32(a) (*(volatile u32*)(a))
#define REG_DISPCNT  REG16(0x04000000)
#define REG_DISPSTAT REG16(0x04000004)
#define REG_VCOUNT   REG16(0x04000006)
#define REG_BG0CNT   REG16(0x04000008)
#define REG_BG1CNT   REG16(0x0400000A)
#define REG_BG2CNT   REG16(0x0400000C)
#define REG_BG0HOFS  REG16(0x04000010)
#define REG_BG0VOFS  REG16(0x04000012)
#define REG_BG1HOFS  REG16(0x04000014)
#define REG_BG1VOFS  REG16(0x04000016)
#define REG_BG2HOFS  REG16(0x04000018)
#define REG_BG2VOFS  REG16(0x0400001A)
#define REG_BLDCNT   REG16(0x04000050)
#define REG_BLDALPHA REG16(0x04000052)
#define REG_BLDY     REG16(0x04000054)
#define REG_SOUNDCNT_L REG16(0x04000080)
#define REG_SOUNDCNT_H REG16(0x04000082)
#define REG_SOUNDCNT_X REG16(0x04000084)
#define REG_SOUND1CNT_L REG16(0x04000060)
#define REG_SOUND1CNT_H REG16(0x04000062)
#define REG_SOUND1CNT_X REG16(0x04000064)
#define REG_SOUND4CNT_L REG16(0x04000078)
#define REG_SOUND4CNT_H REG16(0x0400007C)
#define REG_DMA3SAD  REG32(0x040000D4)
#define REG_DMA3DAD  REG32(0x040000D8)
#define REG_DMA3CNT  REG32(0x040000DC)
#define REG_KEYINPUT REG16(0x04000130)
#define REG_IE       REG16(0x04000200)
#define REG_IF       REG16(0x04000202)
#define REG_WAITCNT  REG16(0x04000204)
#define REG_IME      REG16(0x04000208)
#define MEM_PAL      ((volatile u16*)0x05000000)
#define MEM_PAL_OBJ  ((volatile u16*)0x05000200)
#define MEM_VRAM     ((volatile u16*)0x06000000)
#define MEM_OAM      ((volatile u16*)0x07000000)
#define MEM_SRAM     ((volatile u8*)0x0E000000)
#define CHARBLOCK(n) ((volatile u16*)(0x06000000 + (n)*0x4000))
#define SCREENBLOCK(n) ((volatile u16*)(0x06000000 + (n)*0x800))
#define OBJ_TILES    ((volatile u16*)0x06010000)
#define DCNT_MODE0 0x0000
#define DCNT_OBJ_1D 0x0040
#define DCNT_BG0 0x0100
#define DCNT_BG1 0x0200
#define DCNT_BG2 0x0400
#define DCNT_OBJ 0x1000
#define KEY_A 0x001
#define KEY_B 0x002
#define KEY_SELECT 0x004
#define KEY_START 0x008
#define KEY_RIGHT 0x010
#define KEY_LEFT 0x020
#define KEY_UP 0x040
#define KEY_DOWN 0x080
#define KEY_R 0x100
#define KEY_L 0x200
#define RGB15(r,g,b) ((u16)((r)|((g)<<5)|((b)<<10)))
static inline void dma3_copy32(void* dst, const void* src, u32 words) {
    REG_DMA3SAD = (u32)src; REG_DMA3DAD = (u32)dst; REG_DMA3CNT = words | 0x84000000;
}
static inline void vblank_wait(void) { __asm__ volatile("swi 0x05" ::: "r0","r1","r2","r3","memory"); }
#define EWRAM __attribute__((section(".ewram")))
#define IWRAM_DATA __attribute__((section(".iwram")))
#endif

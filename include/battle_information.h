#ifndef BATTLE_INFORMATION_H
#define BATTLE_INFORMATION_H
#include "battle.h"
#include "message.h"
// The native command screen uses sub BG character block 0 followed by four
// screen maps at 0x6000. Borrow its first map only while the menu owns input.
#define SUB_DISPLAY (*(volatile u32 *)0x04001000)
#define SUB_BG0 (*(volatile u16 *)0x04001008)
#define SUB_TILES ((volatile u32 *)0x06200000)
#define SUB_MAP ((volatile u16 *)0x06206000)
#define PANEL_PALETTE ((volatile u16 *)0x05000580)
#define TILE_WORDS (32 * 24 * 8)
#define TEXT_COLOR(fg) (((fg) << 16) | (1 << 8))

struct InfoPanel {
    u32 originalTiles[TILE_WORDS];
    u32 pixels[TILE_WORDS];
    u16 originalMap[32 * 24];
    u16 originalPalette[64];
    u16 originalFaded[64];
    u16 *faded;
    u32 display;
    u16 bg;
    int battler;
    BOOL inspect;
    String *text;
};
extern struct InfoPanel *gBattleInfoPanel;
void LONG_CALL BattleInfo_SetLabel(String *, const char *);
BOOL LONG_CALL BattleInfo_Open(struct BattleSystem *);
void LONG_CALL BattleInfo_Close(void);
const char *LONG_CALL BattleInfo_Weather(u32 flags);
void LONG_CALL BattleInfo_TypeIcon(int type, int tileX, int tileY);
#endif

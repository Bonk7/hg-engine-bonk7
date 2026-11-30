#include "battle_information.h"
#include "constants/file.h"

struct InfoPanel *gBattleInfoPanel __attribute__((section(".data"))) = NULL;

void BattleInfo_SetLabel(String *text, const char *label)
{
    u16 chars[64];
    unsigned i = 0;
    for (; label[i] && i < NELEMS(chars)-1; i++) {
        char c = label[i];
        if (c >= 'a' && c <= 'z') chars[i] = 0x145 + c-'a';
        else if (c >= 'A' && c <= 'Z') chars[i] = 0x12B + c-'A';
        else if (c >= '0' && c <= '9') chars[i] = 0x121 + c-'0';
        else if (c == '+') chars[i] = 0x1BD;
        else if (c == '-') chars[i] = 0x1BE;
        else chars[i] = 0x1DE;
    }
    chars[i] = 0xFFFF;
    CopyU16ArrayToString(text, chars);
}

u16 *LONG_CALL PaletteData_GetFadedBuf(void *data, int buffer);

void BattleInfo_Close(void)
{
    for (unsigned i = 0; i < TILE_WORDS; i++) SUB_TILES[i] = gBattleInfoPanel->originalTiles[i];
    for (unsigned i = 0; i < NELEMS(gBattleInfoPanel->originalMap); i++) SUB_MAP[i] = gBattleInfoPanel->originalMap[i];
    for (unsigned i = 0; i < 16; i++) PANEL_PALETTE[i] = gBattleInfoPanel->originalPalette[i];
    memcpy(gBattleInfoPanel->faded, gBattleInfoPanel->originalFaded, sizeof(gBattleInfoPanel->originalFaded));
    SUB_BG0 = gBattleInfoPanel->bg;
    SUB_DISPLAY = gBattleInfoPanel->display;
    String_Delete(gBattleInfoPanel->text);
    sys_FreeMemoryEz(gBattleInfoPanel);
    gBattleInfoPanel = NULL;
}

BOOL BattleInfo_Open(struct BattleSystem *battle)
{
    gBattleInfoPanel = sys_AllocMemory(HEAPID_BATTLE_HEAP, sizeof(*gBattleInfoPanel));
    if (!gBattleInfoPanel) return FALSE;
    gBattleInfoPanel->text = String_New(512, HEAPID_BATTLE_HEAP);
    if (!gBattleInfoPanel->text) {
        sys_FreeMemoryEz(gBattleInfoPanel);
        gBattleInfoPanel = NULL;
        return FALSE;
    }
    gBattleInfoPanel->battler = 1;
    if (battle->sp->battlemon[1].hp <= 0)
        gBattleInfoPanel->battler = BattleWorkClientSetMaxGet(battle) > 3 && battle->sp->battlemon[3].hp > 0 ? 3 : 0;
    gBattleInfoPanel->inspect = FALSE;
    gBattleInfoPanel->display = SUB_DISPLAY;
    gBattleInfoPanel->bg = SUB_BG0;
    for (unsigned i = 0; i < TILE_WORDS; i++) gBattleInfoPanel->originalTiles[i] = SUB_TILES[i];
    for (unsigned i = 0; i < NELEMS(gBattleInfoPanel->originalMap); i++) {
        gBattleInfoPanel->originalMap[i] = SUB_MAP[i];
        SUB_MAP[i] = 0xF000 | i;
    }
    static const u16 colors[] = {0,0x2483,0x7FFF,0x7F90,0x43F0,0x39BF,0x1442,0x30C5};
    for (unsigned i = 0; i < 16; i++) gBattleInfoPanel->originalPalette[i] = PANEL_PALETTE[i];
    // The battle VBlank task uploads the faded buffer even at rest.
    gBattleInfoPanel->faded = PaletteData_GetFadedBuf(battle->palette, 1) + 15 * 16;
    memcpy(gBattleInfoPanel->originalFaded, gBattleInfoPanel->faded, sizeof(gBattleInfoPanel->originalFaded));
    for (unsigned i = 0; i < NELEMS(colors); i++) {
        gBattleInfoPanel->faded[i] = colors[i];
        PANEL_PALETTE[i] = colors[i];
    }
    SUB_BG0 = 12 << 8;
    SUB_DISPLAY = (gBattleInfoPanel->display & ~0xFF07u) | 0x100;
    return TRUE;
}

const char *BattleInfo_Weather(u32 flags)
{
    if (flags & FIELD_CONDITION_HEAVY_RAIN) return "Heavy rain";
    if (flags & FIELD_CONDITION_EXTREMELY_HARSH_SUNLIGHT) return "Harsh sunlight";
    if (flags & FIELD_CONDITION_STRONG_WINDS) return "Strong winds";
    if (flags & FIELD_CONDITION_SUN_ALL) return "Sunlight";
    if (flags & FIELD_CONDITION_RAIN_ALL) return "Rain";
    if (flags & FIELD_CONDITION_HAIL_ALL) return "Hail";
    if (flags & FIELD_CONDITION_SNOW_ALL) return "Snow";
    if (flags & FIELD_CONDITION_SANDSTORM_ALL) return "Sandstorm";
    if (flags & FIELD_CONDITION_SHADOWY_AURA_ALL) return "Shadowy aura";
    if (flags & FIELD_CONDITION_FOG) return "Fog";
    return "Clear";
}

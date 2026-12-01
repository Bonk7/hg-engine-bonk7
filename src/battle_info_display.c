#include "battle_information.h"
#include "constants/file.h"
#include "sprite.h"
#include "pokepic.h"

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
    for (unsigned i = 0; i < 64; i++) PANEL_PALETTE[i] = gBattleInfoPanel->originalPalette[i];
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
    for (unsigned i = 0; i < 64; i++) gBattleInfoPanel->originalPalette[i] = PANEL_PALETTE[i];
    // The battle VBlank task uploads the faded buffer even at rest.
    gBattleInfoPanel->faded = PaletteData_GetFadedBuf(battle->palette, 1) + 12 * 16;
    memcpy(gBattleInfoPanel->originalFaded, gBattleInfoPanel->faded, sizeof(gBattleInfoPanel->originalFaded));
    // Three packed palettes from the native move-type icon NCLR.
    ReadFromNarcMemberByIdPair(gBattleInfoPanel->faded, ARC_BATTLE_GFX, 74, 0x28, 96);
    for (unsigned i = 0; i < 48; i++) PANEL_PALETTE[i] = gBattleInfoPanel->faded[i];
    for (unsigned i = 0; i < NELEMS(colors); i++) {
        gBattleInfoPanel->faded[48+i] = colors[i];
        PANEL_PALETTE[48+i] = colors[i];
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

int LONG_CALL BattleTypeIconFile(int type);
int LONG_CALL BattleTypeIconPalette(int type);

void BattleInfo_TypeIcon(int type, int tileX, int tileY)
{
    if ((unsigned)type > TYPE_DARK) return;
    NNSG2dCharacterData *image = NULL;
    void *buffer = GfGfxLoader_GetCharData(ARC_BATTLE_GFX, BattleTypeIconFile(type), TRUE,
                                           (void **)&image, HEAPID_BATTLE_HEAP);
    if (buffer && image && image->szByte >= 256) {
        int palette = 12 + BattleTypeIconPalette(type);
        for (int row = 0; row < 2; row++) {
            int tile = (tileY + row) * 32 + tileX;
            memcpy(&gBattleInfoPanel->pixels[tile * 8], (u8 *)image->pRawData + row * 128, 128);
            for (int col = 0; col < 4; col++)
                SUB_MAP[tile + col] = (palette << 12) | (tile + col);
        }
    }
    if (buffer) sys_FreeMemoryEz(buffer);
}

String *BattleHintText(const char *label, const char *suffix)
{
    u16 encoded[32];
    unsigned length = 0;
    const char *const parts[] = {label, suffix};
    for (unsigned i = 0; i < NELEMS(parts); i++) {
        for (const char *p = parts[i]; *p && length < NELEMS(encoded) - 1; p++) {
            const char character = *p;
            if (character >= '0' && character <= '9')
                encoded[length++] = 0x121 + character - '0';
            else if (character >= 'A' && character <= 'Z')
                encoded[length++] = 0x12B + character - 'A';
            else if (character >= 'a' && character <= 'z')
                encoded[length++] = 0x145 + character - 'a';
            else if (character == ' ')
                encoded[length++] = 0x1DE;
            else if (character == ':')
                encoded[length++] = 0x1C4;
            else if (character == '-')
                encoded[length++] = 0x1BE;
            else if (character == '*')
                encoded[length++] = 0x176; // Multiplication sign.
            else if (character == ',')
                encoded[length++] = 0x1AD;
        }
    }
    encoded[length] = 0xFFFF;

    String *text = String_New(length + 1, HEAPID_BATTLE_HEAP);
    if (text)
        CopyU16ArrayToString(text, encoded);
    return text;
}

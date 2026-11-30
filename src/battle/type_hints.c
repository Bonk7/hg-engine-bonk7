#include "battle.h"
#include "constants/file.h"
#include "constants/save.h"
#include "message.h"
#include "save.h"
#include "window.h"

#define HINT_COLOR(fg, shadow) (((fg) << 16) | ((shadow) << 8))

enum {
    EFFECT_NORMAL = 0,
    EFFECT_IMMUNE = 8,
    EFFECT_VARIES,
    EFFECT_UNAVAILABLE,
};

void LONG_CALL BattleInput_CreateTextObject(void *input, void *object, String *text, int font,
    int color, int palette, int resource, int x, int y, int centered, void *cachedText);

static int Matchup(u16 move, int attackType, int defenseType)
{
    int result = TYPE_MUL_NORMAL;
    for (int i = 0; TypeEffectivenessTable[i][0] != TYPE_ENDTABLE; i++) {
        if (TypeEffectivenessTable[i][0] == attackType && TypeEffectivenessTable[i][1] == defenseType) {
            result = TypeEffectivenessTable[i][2];
            break;
        }
    }
    if (move == MOVE_FREEZE_DRY && defenseType == TYPE_WATER) {
        return TYPE_MUL_SUPER_EFFECTIVE;
    }
    if (move == MOVE_THOUSAND_ARROWS && defenseType == TYPE_FLYING) {
        return TYPE_MUL_NORMAL;
    }
    return result;
}

static int AgainstOpponent(u16 move, int attackType, const struct BattlePokemon *mon)
{
    int tera = GetSanitisedType(mon->tera_type);
    int types[] = {GetSanitisedType(mon->type1), GetSanitisedType(mon->type2), GetSanitisedType(mon->type3)};
    if (mon->is_currently_terastallized && tera != TYPE_STELLAR) {
        types[0] = types[1] = types[2] = tera;
    }

    // Multiply the table's ratios, without integer rounding between types.
    int factor = 1;
    int neutral = 1;
    for (int i = 0; i < 3; i++) {
        int type = types[i];
        if ((i > 0 && type == types[0]) || (i == 2 && type == types[1])) {
            continue;
        }
        factor *= Matchup(move, attackType, type);
        neutral *= TYPE_MUL_NORMAL;
        if (move == MOVE_FLYING_PRESS) {
            factor *= Matchup(move, TYPE_FLYING, type);
            neutral *= TYPE_MUL_NORMAL;
        }
    }
    if (factor == 0) {
        return EFFECT_IMMUNE;
    }
    int power = 0;
    while (factor > neutral) {
        neutral *= 2;
        power++;
    }
    while (factor < neutral) {
        factor *= 2;
        power--;
    }
    return power;
}

static int GetHint(struct BattleSystem *battle, u16 move)
{
    if (!move || move > NUM_OF_MOVES || move == MOVE_STRUGGLE || CheckScriptFlag(FLAG_HIDE_BATTLE_TYPE_HINTS)
        || (BattleTypeGet(battle) & (BATTLE_TYPE_LINK | BATTLE_TYPE_TUTORIAL))) {
        return EFFECT_UNAVAILABLE;
    }
    struct BattleStruct *ctx = battle->sp;
    const struct BattleMove *data = &ctx->moveTbl[move];
    if (GetMoveSplit(ctx, move) == SPLIT_STATUS || data->type == TYPE_STELLAR) {
        return EFFECT_UNAVAILABLE;
    }

    int attackType = GetSanitisedType(data->type);
    int first = EFFECT_UNAVAILABLE;
    int battlers = BattleWorkClientSetMaxGet(battle);
    for (int i = 1; i < battlers; i += 2) {
        const struct BattlePokemon *opponent = &ctx->battlemon[i];
        if (!opponent->species || opponent->hp <= 0) {
            continue;
        }
        if (IS_CLIENT_IN_ILLUSION_NO_ABILITY(battle, i)) {
            return EFFECT_UNAVAILABLE;
        }
        int current = AgainstOpponent(move, attackType, opponent);
        if (first != EFFECT_UNAVAILABLE && first != current) {
            return EFFECT_VARIES;
        }
        first = current;
    }
    return first;
}

// The matchup combines up to three defending types and two attacking types.
static const char *MultiplierLabel(int effect)
{
    static const char *const labels[] = {
        "*0,015625", "*0,03125", "*0,0625", "*0,125", "*0,25", "*0,5",
        "*1", "*2", "*4", "*8", "*16", "*32", "*64"
    };
    return labels[effect + 6];
}

static String *HintText(const char *label, const char *suffix)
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

struct CachedMoveText {
    struct Window window;
    u16 tileWidth;
    u16 textWidth;
};

void BattleTypeHint_Create(void *input, void *object, u16 move, int UNUSED slot, int color,
                          int palette, int resource, int x, int y, int centered, const struct CachedMoveText *cached)
{
    const int effect = GetHint(*(struct BattleSystem **)input, move);
    String *text = NULL;
    if (effect == EFFECT_IMMUNE) {
        text = HintText("No effect", "");
        color = HINT_COLOR(7, 8);
    } else if (effect == EFFECT_VARIES) {
        text = HintText("Varies", "");
        color = HINT_COLOR(1, 2);
    } else if (effect != EFFECT_UNAVAILABLE) {
        text = HintText(MultiplierLabel(effect), "");
        color = effect > 0 ? HINT_COLOR(10, 9) : effect < 0 ? HINT_COLOR(5, 6) : HINT_COLOR(1, 2);
    }
    enum { LABEL_TILES = 8, LABEL_ROWS = 4, TILE_BYTES = 32, MATCHUP_Y = 11 };
    if (text && cached->window.pixelBuffer && cached->window.width <= LABEL_TILES
        && cached->window.height <= LABEL_ROWS) {
        // Keep the native PP label and its color. The same text object carries
        // both rows, so the matchup scrolls and is freed with the PP display.
        u32 tiles[LABEL_TILES * LABEL_ROWS * TILE_BYTES / sizeof(u32)] = {0};
        struct CachedMoveText output = *cached;
        const unsigned ppRowBytes = cached->window.width * TILE_BYTES;
        for (unsigned row = 0; row < cached->window.height; row++)
            memcpy((u8 *)tiles + row * LABEL_TILES * TILE_BYTES,
                   (const u8 *)cached->window.pixelBuffer + row * ppRowBytes, ppRowBytes);

        output.window.width = LABEL_TILES;
        output.window.height = LABEL_ROWS;
        output.window.pixelBuffer = tiles;
        output.tileWidth = LABEL_TILES;
        unsigned labelX = FontID_String_GetCenterAlignmentX(0, text, 0, 56);
        AddTextPrinterParameterizedWithColor(&output.window, 0, text, labelX, MATCHUP_Y, 0xFF, color, NULL);
        BattleInput_CreateTextObject(input, object, NULL, 0, color, palette, resource, x, y, centered, &output);
    } else {
        BattleInput_CreateTextObject(input, object, NULL, 0, color, palette, resource, x, y, centered, (void *)cached);
    }
    if (text)
        String_Delete(text);
}

struct MoveMenuTextObject {
    void *sprite;
    u32 transfer[3];
    u16 width;
};

_Static_assert(sizeof(struct MoveMenuTextObject) == 20, "Battle menu text object");

void LONG_CALL BattleMenu_DeleteFontSprite(void *sprite);
void LONG_CALL BattleMenu_ReleaseTextTiles(u32 *transfer);

BOOL BattleTypeHint_UpdateHelp(void *input, u16 move, int center, BOOL show)
{
    const char *label = "D-Pad  A: OK  START: Info";
    const char *suffix = "";
    if (show) {
        const int effect = GetHint(*(struct BattleSystem **)input, move);
        if (effect == EFFECT_UNAVAILABLE)
            label = "No type hint";
        else if (effect == EFFECT_IMMUNE)
            label = "No effect";
        else if (effect == EFFECT_VARIES)
            label = "Varies by target";
        else {
            label = effect > 0 ? "Super effective " : effect < 0 ? "Resisted " : "Normal effectiveness ";
            suffix = MultiplierLabel(effect);
        }
    }

    String *text = HintText(label, suffix);
    if (!text)
        return FALSE;
    // Native Fight menu: text object 4 is the label on the Back button.
    struct MoveMenuTextObject *object = (void *)((u8 *)input + 0x520);
    if (object->sprite) {
        BattleMenu_DeleteFontSprite(object->sprite);
        BattleMenu_ReleaseTextTiles(object->transfer);
        object->sprite = NULL;
    }
    BattleInput_CreateTextObject(input, object, text, 4, 0x0A0B0C, 2, 20023, center, 175, TRUE, NULL);
    String_Delete(text);
    return TRUE;
}

void LONG_CALL EnemyTypes_Start(HealthBox *, void (*)(HealthBox *, u8 *));

static void ReadHudTypes(HealthBox *box, u8 *types)
{
    struct BattleSystem *battle = box->battleSys;
    int battler = box->battler;
    const struct BattlePokemon *mon = &battle->sp->battlemon[battler];
    types[0] = types[1] = TYPE_NONE;
    int side = SanitizeClientForTeamAccess(battle, battler);
    if ((gIllusionStruct.isSideInIllusion & (1u << side))
        && gIllusionStruct.illusionClient[side] == battler
        && gIllusionStruct.illusionPos[side] == battle->sp->sel_mons_no[battler]) return;
    types[0] = mon->type1;
    if (mon->type2 != types[0]) types[1] = mon->type2;
}

void EnemyTypes_OnLoad(HealthBox *box)
{
    if (((box->type & 1) && box->type <= 5))
        EnemyTypes_Start(box, ReadHudTypes);
}

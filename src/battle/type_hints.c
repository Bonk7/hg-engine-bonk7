#include "battle.h"
#include "constants/file.h"
#include "constants/save.h"
#include "message.h"
#include "save.h"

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

static String *HintText(const char *label)
{
    u16 encoded[32];
    unsigned length = 0;
    for (const char *p = label; *p && length < NELEMS(encoded) - 1; p++) {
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
        else if (character == '/')
            encoded[length++] = 0x1B1;
        else if (character == '+')
            encoded[length++] = 0x1BD;
        else if (character == '-')
            encoded[length++] = 0x1BE;
        else if (character == '?')
            encoded[length++] = 0x1AC;
    }
    encoded[length] = 0xFFFF;

    String *text = String_New(length + 1, HEAPID_BATTLE_HEAP);
    if (text)
        CopyU16ArrayToString(text, encoded);
    return text;
}

void BattleTypeHint_Create(void *input, void *object, u16 move, int slot, int color,
                          int palette, int resource, int x, int y, int centered, void *cached)
{
    const int effect = GetHint(*(struct BattleSystem **)input, move);
    String *text = NULL;
    if (effect != EFFECT_NORMAL && effect != EFFECT_UNAVAILABLE) {
        u16 badge[7];
        unsigned n = 0;
        if (effect == EFFECT_IMMUNE) {
            badge[n++] = 0x176; // Cross (multiplication glyph).
            color = HINT_COLOR(7, 8);
        } else if (effect == EFFECT_VARIES) {
            badge[n++] = 0x1AC;
            color = HINT_COLOR(1, 2);
        } else {
            unsigned magnitude = 1u << (effect < 0 ? -effect : effect);
            badge[n++] = effect > 0 ? 0x1DB : 0x1DC;
            if (effect < 0) {
                badge[n++] = 0x122;
                badge[n++] = 0x1B1;
            }
            if (magnitude >= 10)
                badge[n++] = 0x121 + magnitude / 10;
            badge[n++] = 0x121 + magnitude % 10;
            color = effect > 0 ? HINT_COLOR(10, 9) : HINT_COLOR(5, 6);
        }
        badge[n] = 0xFFFF;
        text = String_New(n + 1, HEAPID_BATTLE_HEAP);
        if (text)
            CopyU16ArrayToString(text, badge);
    }
    if (text) {
        // The narrow badge sits on its own line below the type and PP.
        BattleInput_CreateTextObject(input, object, text, 0, color, palette, resource,
                                     (slot & 1) ? 192 : 64, y + 8, TRUE, NULL);
        String_Delete(text);
    } else {
        BattleInput_CreateTextObject(input, object, NULL, 0, color, palette, resource, x, y, centered, cached);
    }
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
    static const char *const stronger[] = {"Super effective", "Super effective x2",
        "Super effective x4", "Super effective x8", "Super effective x16", "Super effective x32", "Super effective x64"};
    static const char *const weaker[] = {"Resisted", "Resisted x1/2", "Resisted x1/4",
        "Resisted x1/8", "Resisted x1/16", "Resisted x1/32", "Resisted x1/64"};
    const char *label = "D-Pad  A: OK  START: Info";
    if (show) {
        const int effect = GetHint(*(struct BattleSystem **)input, move);
        if (effect == EFFECT_UNAVAILABLE)
            label = "No type hint";
        else if (effect == EFFECT_IMMUNE)
            label = "No effect x0";
        else if (effect == EFFECT_VARIES)
            label = "Varies by target";
        else if (effect == EFFECT_NORMAL)
            label = "Normal effectiveness";
        else
            label = effect > 0 ? stronger[effect] : weaker[-effect];
    }

    String *text = HintText(label);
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

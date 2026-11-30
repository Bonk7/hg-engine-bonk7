#include "battle.h"
#include "constants/buttons.h"
#include "constants/file.h"
#include "constants/item.h"
#include "system.h"
#include "window.h"

#include "battle_information.h"
void LONG_CALL BattleInput_CreateTextObject(void *, void *, String *, int, int, int, int, int, int, int, void *);

static void SetLabel(String *text, const char *label)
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

static void Print(struct Window *win, int x, int y, int color)
{
    AddTextPrinterParameterizedWithColor(win, 0, gBattleInfoPanel->text, x, y, 0xFF, TEXT_COLOR(color), NULL);
}

static void Label(struct Window *win, int x, int y, int color, const char *label)
{
    SetLabel(gBattleInfoPanel->text, label);
    Print(win, x, y, color);
}

static void DrawPanel(struct BattleSystem *battle)
{
    struct BattleStruct *ctx = battle->sp;
    const struct BattlePokemon *mon = &ctx->battlemon[gBattleInfoPanel->battler];
    struct Window win = {.width = 32, .height = 24, .pixelBuffer = gBattleInfoPanel->pixels};
    for (unsigned row = 0; row < 24; row++) {
        u32 fill = row < 3 || row >= 21 ? 0x66666666 : row == 14 || row == 15 ? 0x77777777 : 0x11111111;
        for (unsigned word = 0; word < 32 * 8; word++)
            gBattleInfoPanel->pixels[row * 32 * 8 + word] = fill;
    }
    Label(&win, 8, 3, 3, "Battle Information");
    Label(&win, 8, 25, 3, gBattleInfoPanel->battler & 1 ? "Opponent" : "Your side");
    CopyU16ArrayToString(gBattleInfoPanel->text, mon->nickname);
    Print(&win, 97, 25, 2);
    u16 item = mon->item;
    if (gBattleInfoPanel->inspect) {
        Label(&win, 8, 53, 3, "Held item");
    } else {
        static const char *const stats[] = {"Attack","Defense","Speed","Sp Atk","Sp Def","Accuracy","Evasion"};
        for (unsigned i = 0; i < NELEMS(stats); i++) {
            int x = 8 + (i / 4) * 127, y = 48 + (i % 4) * 15;
            int stage = mon->states[i+1] - 6;
            char value[] = {' ', '0', 0};
            value[0] = stage < 0 ? '-' : stage > 0 ? '+' : ' ';
            value[1] += stage < 0 ? -stage : stage;
            Label(&win, x, y, 2, stats[i]);
            Label(&win, x + 77, y, stage > 0 ? 4 : stage < 0 ? 5 : 2, value);
        }
        u32 flags = ctx->field_condition;
        Label(&win, 8, 115, 3, "Weather");
        Label(&win, 68, 115, 2, BattleInfo_Weather(flags));
        if (flags & FIELD_CONDITION_WEATHER) {
            if (flags & (FIELD_CONDITION_RAIN | FIELD_CONDITION_SUN | FIELD_CONDITION_HAIL |
                         FIELD_CONDITION_SANDSTORM | FIELD_CONDITION_SNOW_TEMP | FIELD_CONDITION_SHADOWY_AURA_TEMP)) {
                unsigned turns = ctx->fcc.weather_count;
                char count[] = "00 turns";
                count[0] = turns >= 10 ? '0' + (turns / 10) % 10 : ' ';
                count[1] += turns % 10;
                if (turns == 1) count[7] = 0;
                Label(&win, 174, 115, 2, count);
            } else Label(&win, 174, 115, 2, "No timer");
        }
        Label(&win, 8, 138, 3, "Held item");
    }
    if (item) {
        enum ItemGeneration gen = ITEM_GENERATION(item);
        MsgData *bank = OpenLazyMessageBank(ARC_MSG_DATA, MSG_DATA_ITEM_NAMES, HEAPID_BATTLE_HEAP);
        if (bank) {
            ReadMsgDataIntoString(bank, item, gBattleInfoPanel->text);
            Print(&win, 80, gBattleInfoPanel->inspect ? 53 : 138, 2);
            DestroyMsgData(bank);
        }
        if (gBattleInfoPanel->inspect) {
            u32 bankId = gen == CUSTOM ? MSG_DATA_ITEM_DESCRIPTION_CUSTOM : MSG_DATA_ITEM_FILE(MSG_DATA_ITEM_DESCRIPTION_GEN4, gen);
            bank = OpenLazyMessageBank(ARC_MSG_DATA, bankId, HEAPID_BATTLE_HEAP);
            if (bank) {
                ReadMsgDataIntoString(bank, ITEM_MSG_OFFSET(item), gBattleInfoPanel->text);
                Print(&win, 8, 76, 2);
                DestroyMsgData(bank);
            }
        }
    } else Label(&win, 80, 138, 2, "None");

    if (!gBattleInfoPanel->inspect) {
        Label(&win, 8, 170, 3, "Next mon");
        if (item) Label(&win, 90, 170, 3, "A Inspect");
    }
    Label(&win, 190, 170, 3, "B Back");
    for (unsigned i = 0; i < TILE_WORDS; i++) SUB_TILES[i] = gBattleInfoPanel->pixels[i];
}

BOOL BattleInformation_HandleInput(u8 *input)
{
    struct BattleSystem *battle = *(struct BattleSystem **)input;
    int menu = input[0x68B];
    if (menu < 1 || menu > 4 || (BattleTypeGet(battle) & BATTLE_TYPE_LINK)) return FALSE;
    int x = gSystem.touchX, y = gSystem.touchY;
    BOOL tap = gSystem.touchNew;
    int keys = gSystem.newKeys;
    if (!gBattleInfoPanel) {
        // Main menu owns text objects 0-3. Object 12 shares its normal teardown.
        void **object = (void **)(input + 0x520 + 8 * 20);
        if (!*object) {
            String *text = String_New(32, HEAPID_BATTLE_HEAP);
            if (text) {
                SetLabel(text, "Y  Battle Information");
                BattleInput_CreateTextObject(input, object, text, 4, 0x010203, 2, 20023, 128, 29, TRUE, NULL);
                String_Delete(text);
            }
        }
        if (!(keys & PAD_BUTTON_Y) && !(tap && y >= 19 && y < 39 && x >= 54 && x < 202)) return FALSE;
        if (BattleInfo_Open(battle)) DrawPanel(battle);
        return TRUE;
    }
    if ((keys & PAD_BUTTON_B) || (tap && y >= 164 && x >= 176)) {
        if (!gBattleInfoPanel->inspect) {
            BattleInfo_Close();
            return TRUE;
        }
        gBattleInfoPanel->inspect = FALSE;
    } else if (!gBattleInfoPanel->inspect && ((keys & (PAD_KEY_LEFT | PAD_KEY_RIGHT)) || (tap && y >= 164 && x < 84))) {
        int count = BattleWorkClientSetMaxGet(battle);
        int direction = keys & PAD_KEY_LEFT ? count - 1 : 1;
        for (int i = 0; i < count; i++) {
            gBattleInfoPanel->battler = (gBattleInfoPanel->battler + direction) % count;
            if (battle->sp->battlemon[gBattleInfoPanel->battler].hp > 0) break;
        }
    } else if (!gBattleInfoPanel->inspect && battle->sp->battlemon[gBattleInfoPanel->battler].item &&
               ((keys & PAD_BUTTON_A) || (tap && ((y >= 164 && x >= 84 && x < 176) || (y >= 134 && y < 160))))) {
        gBattleInfoPanel->inspect = TRUE;
    } else return TRUE;
    DrawPanel(battle);
    return TRUE;
}

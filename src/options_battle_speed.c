#include "types.h"
#include "constants/buttons.h"
#include "constants/sndseq.h"
#include "save.h"
#include "sound.h"
#include "sprite.h"
#include "system.h"
#include "window.h"

enum {
    SPEED_CHOICES = 4,
    ROW_SHIFT = 2,
    ROW_MASK = 7 << ROW_SHIFT,
    OPTIONS_HEAP = 38,
    CHOICE_START = 112,
    CHOICE_WIDTH = 28,
    COLOR_WHITE = 0x0F0200,
    COLOR_GREEN = 0x030200,
    NO_TRANSFER = 0xFF,
};

struct OptionsEntry {
    u16 count;
    u16 value;
    String *labels[20];
};

// Options overlay 54. The bytes at 0x2C are unused by the original menu.
struct OptionsSpeedView {
    u8 header[0x10];
    u32 flags;
    u8 nativeOptions[0x10];
    u16 *playerOptions;
    void *messageBank;
    u8 initialized;
    u8 speed;
    u8 speedPage;
    u8 padding[5];
    struct Window title;
    struct Window nativeRows;
    struct Window framePreview;
    struct Window quitButton;
    struct Window confirmButton;
    struct OptionsEntry entries[7];
    void *spriteSystem;
    void *spriteManager;
    void *sprites[9];
};

_Static_assert(offsetof(struct OptionsSpeedView, title) == 0x34, "Options title window");
_Static_assert(offsetof(struct OptionsSpeedView, entries) == 0x84, "Options entries");

void LONG_CALL OptionsApp_HandleNativeInput(struct OptionsSpeedView *view);
void LONG_CALL OptionsApp_HighlightRow(struct OptionsSpeedView *view, u32 row);

void LONG_CALL OptionsApp_RedrawNative(struct OptionsSpeedView *view);
void LONG_CALL OptionsApp_ToggleLayer(int layer, BOOL visible);

static unsigned CurrentRow(const struct OptionsSpeedView *view)
{
    return (view->flags & ROW_MASK) >> ROW_SHIFT;
}

static void DrawPage(struct OptionsSpeedView *view)
{
    u16 title[] = {0x139, 0x13A, 0x13E, 0x133, 0x139, 0x138, 0x13D, 0x1DE, 0x122, 0x1B1, 0x123, 0x1DE, 0x13C, 0xFFFF};

    String *text = String_New(16, OPTIONS_HEAP);
    if (text == NULL)
        return;

    if (view->speedPage) {
        title[8] = 0x123;
        title[12] = 0x136;
    }
    FillWindowPixelBuffer(&view->title, 0);
    CopyU16ArrayToString(text, title);
    AddTextPrinterParameterizedWithColor(&view->title, 0, text, 2, 2, 0, COLOR_WHITE, NULL);
    if (view->speedPage) {
        static const u16 label[] = {
            0x12C, 0x145, 0x158, 0x158, 0x150, 0x149, 0x1DE,
            0x157, 0x154, 0x149, 0x149, 0x148, 0xFFFF
        };
        FillWindowPixelBuffer(&view->nativeRows, 0);
        CopyU16ArrayToString(text, label);
        AddTextPrinterParameterizedWithColor(&view->nativeRows, 0, text, 4, 5, NO_TRANSFER, COLOR_WHITE, NULL);
        for (unsigned i = 0; i < SPEED_CHOICES; i++) {
            const u16 choice[] = {0x122 + i, 0x15C, 0xFFFF};
            CopyU16ArrayToString(text, choice);
            AddTextPrinterParameterizedWithColor(&view->nativeRows, 0, text, CHOICE_START + i * CHOICE_WIDTH,
                5, NO_TRANSFER, i == view->speed ? COLOR_GREEN : COLOR_WHITE, NULL);
        }
        CopyWindowToVram(&view->nativeRows);
    }
    String_Delete(text);
}

static void SwitchPage(struct OptionsSpeedView *view)
{
    view->speedPage = !view->speedPage;
    OptionsApp_ToggleLayer(2, !view->speedPage);
    for (unsigned i = 0; i < 7; i++)
        Sprite_SetDrawFlag(view->sprites[i], !view->speedPage);
    if (view->speedPage) {
        OptionsApp_ToggleLayer(0, FALSE);
    } else {
        FillWindowPixelBuffer(&view->nativeRows, 0);
        OptionsApp_RedrawNative(view);
        OptionsApp_HighlightRow(view, CurrentRow(view));

    }
    DrawPage(view);
}

static void ApplyNativeOptions(struct OptionsSpeedView *view)
{
    // Same packed save layout as the original Options exit handler.
    const struct OptionsEntry *entry = view->entries;
    *view->playerOptions = (*view->playerOptions & 0x8000)
        | entry[0].value | (entry[3].value << 4) | (entry[1].value << 7)
        | (entry[2].value << 6) | (entry[4].value << 8) | (entry[5].value << 10);
}

void OptionsBattleSpeed_HandleInput(struct OptionsSpeedView *view)
{
    if (!view->initialized) {
        u16 saved = GetScriptVar(VAR_BATTLE_ANIM_SPEED);
        view->speed = saved < SPEED_CHOICES ? saved : 0;
        // Main BG font palette, slot 13, foreground color 3.
        *(volatile u16 *)0x050001A6 = 15 | (31 << 5) | (14 << 10);
        view->initialized = TRUE;
        DrawPage(view);
    }

    const int keys = gSystem.newKeys;
    const BOOL touch = gSystem.touchNew;
    const unsigned x = gSystem.touchX;
    const unsigned y = gSystem.touchY;
    const BOOL tab = touch && x < 152 && y < 24;
    if (tab || (view->speedPage ? (gSystem.newKeysRaw & PAD_BUTTON_L)
                  || (keys & PAD_BUTTON_B)
                               : (gSystem.newKeysRaw & PAD_BUTTON_R))) {
        SwitchPage(view);
        return;
    }

    if (view->speedPage && touch && y >= 172)
        SwitchPage(view);

    if (view->speedPage) {
        const unsigned start = 8 + CHOICE_START;
        if (touch && y >= 24 && y < 48 && x >= start && x < start + SPEED_CHOICES * CHOICE_WIDTH) {
            view->speed = (x - start) / CHOICE_WIDTH;
        } else if (!touch && (keys & (PAD_KEY_LEFT | PAD_KEY_RIGHT))) {
            unsigned step = keys & PAD_KEY_RIGHT ? 1 : SPEED_CHOICES - 1;
            view->speed = (view->speed + step) % SPEED_CHOICES;
        } else {
            return;
        }
        SetScriptVar(VAR_BATTLE_ANIM_SPEED, view->speed);
        DrawPage(view);
        PlaySE(SEQ_SE_DP_SELECT);
        return;
    }

    if (!keys && !touch)
        return;

    OptionsApp_HandleNativeInput(view);
    ApplyNativeOptions(view);
    // Both exit paths retain the live settings.
    if ((view->flags & 3) == 2)
        view->flags = (view->flags & ~3u) | 1;
}

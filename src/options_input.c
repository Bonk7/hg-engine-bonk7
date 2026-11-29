#include "types.h"

struct OptionsEntry {
    u16 count;
    u16 value;
    void *labels[20];
};

// Native overlay 54 layout, with only the fields used by the live commit.
struct OptionsView {
    u8 header[0x10];
    u32 flags;
    u8 nativeOptions[0x10];
    u16 *playerOptions;
    u8 windows[0x5c];
    struct OptionsEntry entries[7];
};

_Static_assert(offsetof(struct OptionsView, entries) == 0x84, "Options entries");

void LONG_CALL OptionsApp_HandleNativeInput(struct OptionsView *view);

void OptionsLive_HandleInput(struct OptionsView *view)
{
    OptionsApp_HandleNativeInput(view);

    const struct OptionsEntry *entry = view->entries;
    *view->playerOptions = (*view->playerOptions & 0x8000)
        | entry[0].value | (entry[3].value << 4) | (entry[1].value << 7)
        | (entry[2].value << 6) | (entry[4].value << 8) | (entry[5].value << 10);

    // Both native exit actions keep the already applied settings.
    if ((view->flags & 3) == 2)
        view->flags = (view->flags & ~3u) | 1;
}

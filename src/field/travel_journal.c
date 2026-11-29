#include "constants/save.h"
#include "script.h"

void LONG_CALL FieldListMenu_AddOption(void *menu, u16 message, u16 description, u8 value);

struct JournalEntry {
    u16 started;
    u16 advanced;
    u16 completed;
    u16 title;
};

static const struct JournalEntry journal[] = {
    {FLAG_ECHO_FIRST, FLAG_ECHO_WON, FLAG_ECHO_REWARDED, 469},
    {FLAG_MORTAR_SURVEY, FLAG_MORTAR_FOUND, FLAG_MORTAR_PAID, 473},
    {FLAG_WHIRL_SURVEY, FLAG_WHIRL_FOUND, FLAG_WHIRL_PAID, 477},
    {0, FLAG_ROUTE_REMATCH_WON, FLAG_ROUTE_REMATCH_PAID, 481},
    {0, FLAG_ROUTE_REMATCH_WON + 1, FLAG_ROUTE_REMATCH_PAID + 1, 485},
    {0, FLAG_ROUTE_REMATCH_WON + 2, FLAG_ROUTE_REMATCH_PAID + 2, 489},
    {FLAG_FALKNER_EXCURSION, FLAG_FALKNER_EXCURSION_WON, FLAG_FALKNER_EXCURSION_PAID, 494},
    {FLAG_MORTY_EXCURSION, FLAG_MORTY_EXCURSION_WON, FLAG_MORTY_EXCURSION_PAID, 498},
    {FLAG_LEEK_TRAIL_STARTED, FLAG_LEEK_TRAIL_WON, FLAG_LEEK_TRAIL_PAID, 516},
    {FLAG_CLIFF_TRAIL_STARTED, FLAG_CLIFF_TRAIL_WON, FLAG_CLIFF_TRAIL_PAID, 520},
    {FLAG_TIDE_TRAIL_STARTED, FLAG_TIDE_TRAIL_WON, FLAG_TIDE_TRAIL_PAID, 524},
    {FLAG_BURROW_TRAIL_STARTED, FLAG_BURROW_TRAIL_WON, FLAG_BURROW_TRAIL_PAID, 554},
    {FLAG_GROVYLE_QUEST_STARTED, FLAG_GROVYLE_QUEST_RETURNED, FLAG_GROVYLE_QUEST_PAID, 563},
};

static const u8 rematchRoutes[] = {
#define ACE_REMATCH(route, ...) route,
#include "../../data/route_ace_rematches.def"
#undef ACE_REMATCH
};

static unsigned JournalStatus(SCRIPTCONTEXT *ctx, unsigned index)
{
    const struct JournalEntry *entry = &journal[index];
    if (CheckScriptFlag(entry->completed))
        return 3;
    if (CheckScriptFlag(entry->advanced))
        return 2;
    if (entry->started)
        return CheckScriptFlag(entry->started) || (index == 0 && CheckScriptFlag(FLAG_ECHO_AWAKE));

    unsigned route = rematchRoutes[index - 3] - 1;
    return CheckScriptFlag(FLAG_CHAMPION_CLEARED)
        && (VarGet(ctx->fsys, VAR_ROUTE_ACE_CLAIMED + route / 16) & (1u << (route % 16)));
}

void TravelJournal_Command(SCRIPTCONTEXT *ctx, unsigned command)
{
    u16 pinned = VarGet(ctx->fsys, VAR_TRAVEL_JOURNAL_PIN);
    if (command == 0) {
        void *menu = *(void **)FieldSysGetAttrAddr(ctx->fsys, SCRIPTENV_MENU_WINDOW);
        if (pinned && pinned <= NELEMS(journal) && JournalStatus(ctx, pinned - 1) < 3)
            FieldListMenu_AddOption(menu, 465, 255, pinned - 1);
        for (unsigned i = 0; i < NELEMS(journal); i++) {
            unsigned status = JournalStatus(ctx, i);
            if (status)
                FieldListMenu_AddOption(menu, journal[i].title, 255, i);
        }
        FieldListMenu_AddOption(menu, 466, 255, 250);
        FieldListMenu_AddOption(menu, 467, 255, 251);
        FieldListMenu_AddOption(menu, 131, 255, 255);
        return;
    }

    u16 index = VarGet(ctx->fsys, 0x8004);
    if (index >= NELEMS(journal))
        return;
    unsigned status = JournalStatus(ctx, index);
    if (command == 1) {
        u16 detail = journal[index].title + (status ? status : 1);
        if (status == 1 && index == 6 && CheckScriptFlag(FLAG_FALKNER_EXCURSION_CLUE))
            detail = 514;
        if (status == 1 && index == 7 && CheckScriptFlag(FLAG_MORTY_EXCURSION_CLUE))
            detail = 515;
        if (status == 1 && index == 8) {
            if (CheckScriptFlag(FLAG_LEEK_TRAIL_READY))
                detail = 549;
            else if (CheckScriptFlag(FLAG_LEEK_TRAIL_TRACKS))
                detail = 550;
        }
        if (status == 1 && index == 9) {
            if (CheckScriptFlag(FLAG_CLIFF_TRAIL_READY))
                detail = 551;
            else if (CheckScriptFlag(FLAG_CLIFF_TRAIL_HIGH))
                detail = 552;
        }
        if (status == 1 && index == 10 && CheckScriptFlag(FLAG_TIDE_TRAIL_READY))
            detail = 553;
        if (status == 1 && index == 11 && CheckScriptFlag(FLAG_BURROW_TRAIL_READY))
            detail = 562;
        VarSet(ctx->fsys, 0x8005, detail);
        VarSet(ctx->fsys, 0x8006, status == 3 ? 0 : pinned == index + 1 ? 468 : 493);
    } else if (command == 2 && status && status < 3) {
        VarSet(ctx->fsys, VAR_TRAVEL_JOURNAL_PIN, pinned == index + 1 ? 0 : index + 1);
    }
}

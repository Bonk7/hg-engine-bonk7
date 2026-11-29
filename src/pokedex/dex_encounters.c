#include "constants/buttons.h"
#include "system.h"
#include "route_search.h"
#include "save.h"

struct DexGuideEntry {
    u16 firstPage;
    u16 pageCount;
};

#define DEX_AREA_ARCHIVE 133
#define DEX_ENCOUNTER_INDEX_MEMBER 8603

u16 DexGuide_GetPage(u16 species, u16 guide)
{
    static BOOL hasEntry;
    static u16 selectedSpecies;
    static u16 selectedGuide;
    static u16 page;
    static u32 lastFrame;
    static struct DexGuideEntry entry;

    if (!hasEntry || selectedSpecies != species || selectedGuide != guide) {
        ReadFromNarcMemberByIdPair(&entry, DEX_AREA_ARCHIVE, guide == 2 ? 8606 : DEX_ENCOUNTER_INDEX_MEMBER + guide,
                                   (species & 0x7FF) * sizeof(entry), sizeof(entry));
        hasEntry = TRUE;
        selectedSpecies = species;
        selectedGuide = guide;
        page = 0;
        lastFrame = gSystem.frameCounter;
    } else if (lastFrame != gSystem.frameCounter) {
        u32 buttons = gSystem.heldKeys & (PAD_BUTTON_L | PAD_BUTTON_R);
        if (buttons == PAD_BUTTON_R && page + 1 < entry.pageCount) {
            page++;
        } else if (buttons == PAD_BUTTON_L && page > 0) {
            page--;
        }
        lastFrame = gSystem.frameCounter;
    }

    u16 textPage = entry.firstPage + page;
    if (guide == 0 && (gSystem.heldKeys & PAD_BUTTON_A)) {
        u16 map;
        ReadFromNarcMemberByIdPair(&map, DEX_AREA_ARCHIVE, DEX_ENCOUNTER_INDEX_MEMBER,
                                   2048 * sizeof(entry) + textPage * sizeof(map), sizeof(map));
        if (map && map == *(const u32 *)SaveArray_Get(SaveBlock2_get(), 5)) {
            gRouteSearch.map = map;
            gRouteSearch.species = species & 0x7ff;
            return 0xffff;
        }
        if (map)
            return 0xfffe;
    }
    return textPage;
}

BOOL LONG_CALL Pokedex_CheckMonCaughtFlag(const void *pokedex, u16 species);

u16 DexGuide_GetRoutePage(void)
{
    static u16 cachedMap = 0xffff;
    static u16 selectedMap = 0xffff;
    static u16 page;
    static u32 lastFrame;
    void *saveData = SaveBlock2_get();
    // The first Location in the local field save is the current map.
    u32 map = *(const u32 *)SaveArray_Get(saveData, 5);
    static struct DexGuideEntry entry;
    if (map >= 1024) {
        return 0;
    }
    if (cachedMap != map) {
        ReadFromNarcMemberByIdPair(&entry, DEX_AREA_ARCHIVE, 8605, map * sizeof(entry), sizeof(entry));
        cachedMap = map;
    }
    if (!entry.firstPage) {
        return 0;
    }
    if (selectedMap != map) {
        selectedMap = map;
        page = 0;
    } else if (lastFrame != gSystem.frameCounter) {
        u32 buttons = gSystem.heldKeys & (PAD_BUTTON_L | PAD_BUTTON_R);
        if (buttons == PAD_BUTTON_R && page + 1 < entry.pageCount) {
            page++;
        } else if (buttons == PAD_BUTTON_L && page) {
            page--;
        }
    }
    lastFrame = gSystem.frameCounter;
    u16 result = entry.firstPage + page * 2;
    static u16 cachedResult;
    static u16 species;
    if (result != cachedResult) {
        ReadFromNarcMemberByIdPair(&species, DEX_AREA_ARCHIVE, 8605, 4096 + result - 1, sizeof(species));
        cachedResult = result;
    }
    if (gSystem.heldKeys & PAD_BUTTON_A) {
        gRouteSearch.map = map;
        gRouteSearch.species = species;
        return 0xffff;
    }
    return result + !!Pokedex_CheckMonCaughtFlag(SaveData_GetDexPtr(saveData), species);
}

#include "constants/save.h"

u16 DexGuide_GetPassportPage(void)
{
    static u16 route = 29;
    static u32 lastFrame;
    if (lastFrame != gSystem.frameCounter) {
        u32 buttons = gSystem.newAndRepeatedKeys & (PAD_BUTTON_L | PAD_BUTTON_R);
        if (buttons == PAD_BUTTON_R && route < 48)
            route += route == 22 ? 2 : 1;
        else if (buttons == PAD_BUTTON_L && route > 1)
            route -= route == 24 ? 2 : 1;
        lastFrame = gSystem.frameCounter;
    }

    const u16 *vars = SaveArray_Get(SaveBlock2_get(), 4);
    u16 word = (route - 1) / 16;
    u16 bit = 1u << ((route - 1) % 16);
    u16 status = (vars[VAR_ROUTE_ACE_CLAIMED - 0x4000 + word] & bit) ? 2 :
                 !!(vars[VAR_ROUTE_ACE_WON - 0x4000 + word] & bit);
    if (status == 2 && CheckScriptFlag(FLAG_CHAMPION_CLEARED)) {
        static const u8 rematchRoutes[] = {
#define ACE_REMATCH(route, ...) route,
#include "../../data/route_ace_rematches.def"
#undef ACE_REMATCH
        };
        for (unsigned i = 0; i < NELEMS(rematchRoutes); i++) {
            if (route != rematchRoutes[i])
                continue;
            u16 rematch = CheckScriptFlag(FLAG_ROUTE_REMATCH_PAID + i) ? 2 :
                          CheckScriptFlag(FLAG_ROUTE_REMATCH_WON + i) ? 1 : 0;
            return 47 * 3 + i * 3 + rematch;
        }
    }
    return (route - 1 - (route > 23)) * 3 + status;
}

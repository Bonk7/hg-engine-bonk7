#include "constants/item.h"
#include "pokemon.h"
#include "save.h"

static void ApplyDarkBall(struct PartyPokemon *mon, struct PlayerProfile *profile)
{
    // First battles only. Johto follows story order, Kanto ascending ace level.
    static const u8 levels[] = {
        15, 21, 25, 30, 35, 40, 39, 48,
        58, 59, 60, 61, 62, 62, 65, 69, 100,
    };
    unsigned badges = 0;
    for (int i = 0; i < 16; i++) {
        badges += !!PlayerProfile_TestBadgeFlag(profile, i);
    }

    u8 level = levels[badges];
    u8 iv = 31;
    for (int i = 0; i < 6; i++) {
        SetMonData(mon, MON_DATA_HP_IV + i, &iv);
    }
    int species = GetMonData(mon, MON_DATA_SPECIES, NULL);
    int growth = PokePersonalParaGet(species, PERSONAL_EXP_GROUP);
    u32 experience = GetExpByGrowthRateAndLevel(growth, level);
    SetMonData(mon, MON_DATA_EXPERIENCE, &experience);
    SetMonData(mon, MON_DATA_LEVEL, &level);
    RecalcPartyPokemonStats(mon);

    // Scaling down can leave the old damage greater than the new HP total.
    u32 hp = GetMonData(mon, MON_DATA_HP, NULL);
    if (!hp || hp > GetMonData(mon, MON_DATA_MAXHP, NULL)) {
        hp = 1;
        SetMonData(mon, MON_DATA_HP, &hp);
    }
}

void ShinyBallFinalizeCapture(struct PartyPokemon *mon, void *profile,
                              int item, int location, int terrain, int heapId)
{
    // The save format stores native capture-animation IDs.
    u16 storedBall = item == ITEM_SHINY_BALL ? ITEM_POKE_BALL : item;
    if (item == ITEM_DARK_BALL) {
        storedBall = ITEM_DUSK_BALL;
        ApplyDarkBall(mon, profile);
    }
    sub_020720FC(mon, profile, storedBall, location, terrain, heapId);
    if (item == ITEM_SHINY_BALL) {
        u32 otId = GetMonData(mon, MON_DATA_OTID, NULL);
        u32 pid = GetMonData(mon, MON_DATA_PERSONALITY, NULL);
        u32 shinyPid = GenerateShinyPIDKeepSubstructuresIntact(otId, pid);
        if (shinyPid != pid) {
            if (!GET_MON_NATURE_OVERRIDE(mon) && GetNatureFromPersonality(shinyPid) != GetNatureFromPersonality(pid)) {
                SET_MON_NATURE_OVERRIDE(mon, GetNatureFromPersonality(pid));
            }
            SetMonData(mon, MON_DATA_PERSONALITY, &shinyPid);
        }
    }
}

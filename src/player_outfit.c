#include "constants/save.h"
#include "map_events_internal.h"
#include "save.h"

u32 PlayerOutfit_GetVanillaSprite(int state, u32 gender);

u32 PlayerOutfit_GetSprite(int state, u32 gender)
{
    // Keep the true avatar state intact so the story disguise is independent.
    if (state == PLAYER_STATE_WALKING || state == PLAYER_STATE_HEAL || state == PLAYER_STATE_SAVING) {
        SaveData *save = SaveBlock2_get();
        if (save != NULL && CheckScriptFlagPassSave(SavArray_Flags_get(save), FLAG_ROCKET_OUTFIT)) {
            if (state == PLAYER_STATE_HEAL) {
                state = PLAYER_STATE_ROCKET_HEAL;
            } else if (state == PLAYER_STATE_SAVING) {
                state = PLAYER_STATE_ROCKET_SAVING;
            } else {
                state = PLAYER_STATE_ROCKET;
            }
        }
    }
    return PlayerOutfit_GetVanillaSprite(state, gender);
}

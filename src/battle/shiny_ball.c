#include "types.h"
#include "constants/file.h"
#include "overlay.h"
#include "constants/item.h"
#include "pokemon.h"
#include "save.h"

void ShinyBallFinalizeCapture(struct PartyPokemon *mon, void *profile,
                              int item, int location, int terrain, int heapId)
{
    // The save format stores native capture-animation IDs.
    u16 storedBall = item == ITEM_SHINY_BALL ? ITEM_POKE_BALL : item;
    if (item == ITEM_DARK_BALL || item == ITEM_EVOLUTION_BALL) {
        storedBall = item == ITEM_DARK_BALL ? ITEM_DUSK_BALL : ITEM_NEST_BALL;
        // The ball shake overlay has finished. Reuse its slot for capture effects.
        if (HandleLoadOverlay(OVERLAY_CAPTURE_BALL_EFFECTS, 2)) {
            void (*apply)(struct PartyPokemon *, struct PlayerProfile *, int) = (void *)0x023C0401;
            apply(mon, profile, item);
            UnloadOverlayByID(OVERLAY_CAPTURE_BALL_EFFECTS);
        }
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

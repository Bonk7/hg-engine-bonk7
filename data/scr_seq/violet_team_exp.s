.include "asm/include/scriptmacros.inc"
.include "asm/include/soundeffects.inc"
.include "asm/include/vars.inc"

#include "constants/save.h"

.data
    play_se SEQ_SE_DP_SELECT
    lockall
    faceplayer
    goto_if_set FLAG_TEAM_EXP_ENABLED, OfferDisable
    msgbox_extern 40, 123
    yesno VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne Done
    setflag FLAG_TEAM_EXP_ENABLED
    goto Done

OfferDisable:
    msgbox_extern 40, 124
    yesno VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne Done
    clearflag FLAG_TEAM_EXP_ENABLED

Done:
    closemsg
    releaseall
    end

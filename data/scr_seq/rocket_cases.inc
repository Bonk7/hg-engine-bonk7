// Each officer rolls a culprit once. A declined battle or a loss keeps the clue.
// 0 unassigned, 1 west, 2 east, 3 rescued, 4 Ball owed, 5 closed.
.macro rocket_officer label, state, msg, species, level, item
\label:
    lockall
    faceplayer
    compare \state, 5
    goto_if_eq .Lclosed\@
    compare \state, 4
    goto_if_eq .Lball\@
    compare \state, 3
    goto_if_eq .Lrescue\@
    compare \state, 0
    goto_if_ne .Lclue\@
    msgbox_extern 40, \msg
    yesno VAR_SPECIAL_RESULT
    closemsg
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne EventQuestExit
    random VAR_SPECIAL_RESULT, 2
    copyvar \state, VAR_SPECIAL_RESULT
    addvar \state, 1
.Lclue\@:
    compare \state, 1
    goto_if_eq .Lwest\@
    msgbox_extern 40, (\msg + 2)
    goto EventQuestMessage
.Lwest\@:
    msgbox_extern 40, (\msg + 1)
    goto EventQuestMessage
.Lrescue\@:
    get_party_count VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 6
    goto_if_ge RocketCasePartyFull
    give_mon \species, \level, \item, 0, 0, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq RocketCasePartyFull
    setvar \state, 4
    play_fanfare SEQ_ME_POKEGET
    msgbox_extern 40, (\msg + 5)
    wait_fanfare
    wait_button
    closemsg
.Lball\@:
    giveitem ITEM_DARK_BALL, 1, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq RocketCaseBagFull
    setvar \state, 5
    msgbox_extern 40, 585
    goto EventQuestMessage
.Lclosed\@:
    msgbox_extern 40, (\msg + 6)
    goto EventQuestMessage
.endm

.macro rocket_suspect label, state, side, trainer, msg
\label:
    lockall
    faceplayer
    compare \state, 0
    goto_if_eq RocketCaseIdle
    compare \state, 3
    goto_if_ge RocketCaseOver
    compare \state, \side
    goto_if_ne .Linnocent\@
    msgbox_extern 40, (\msg + 3)
    yesno VAR_SPECIAL_RESULT
    closemsg
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne EventQuestExit
    count_alive_mons VAR_SPECIAL_RESULT, 6
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq EventQuestExit
    trainer_battle \trainer, 0, 0, 0
    check_battle_won VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq RouteAceLost
    setvar \state, 3
    msgbox_extern 40, (\msg + 4)
    goto EventQuestMessage
.Linnocent\@:
    msgbox_extern 40, 586
    goto EventQuestMessage
.endm

RocketCaseIdle:
    msgbox_extern 40, 582
    goto EventQuestMessage
RocketCasePartyFull:
    msgbox_extern 40, 583
    goto EventQuestMessage
RocketCaseBagFull:
    msgbox_extern 40, 584
    goto EventQuestMessage
RocketCaseOver:
    msgbox_extern 40, 587
    goto EventQuestMessage

#define ROCKET_CASE(route, state, msg, species, level, item, id, ...) \
    rocket_officer Officer##route, state, msg, SPECIES_##species, level, ITEM_##item ; \
    rocket_suspect West##route, state, 1, id, msg ; \
    rocket_suspect East##route, state, 2, (id + 1), msg
#include "../rocket_cases.def"
#undef ROCKET_CASE

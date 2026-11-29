// Each entry restores its parameters after battle, when special vars may change.
.macro route_ace label, number, prize
\label:
    lockall
    faceplayer
    setvar VAR_SPECIAL_x8004, \number
    RunNewCommand 31, 0
    compare VAR_SPECIAL_RESULT, 2
 .if \number == 29 || \number == 38 || \number == 15
    goto_if_eq RouteAceRematch\@
 .else
    goto_if_eq RouteAceThanks
 .endif
    compare VAR_SPECIAL_RESULT, 1
    goto_if_eq RouteAceReward\@
    buffer_item_name 0, \prize
    msgbox_extern 40, 447
    yesno VAR_SPECIAL_RESULT
    closemsg
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne EventQuestExit
    count_alive_mons VAR_SPECIAL_RESULT, 6
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq EventQuestExit
    trainer_battle (779 + \number + (\number > 23)), 0, 0, 0
    check_battle_won VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq RouteAceLost
    setvar VAR_SPECIAL_x8004, \number
    RunNewCommand 31, 1
RouteAceReward\@:
    giveitem \prize, 1, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq RouteAceFull
    RunNewCommand 31, 2
    buffer_item_name 0, \prize
    msgbox_extern 40, 448
    goto EventQuestMessage

 .if \number == 29 || \number == 38 || \number == 15
RouteAceRematch\@:
    RunNewCommand 32, 0
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq RouteAceThanks
    compare VAR_SPECIAL_RESULT, 2
    goto_if_eq RouteAceRematchReward\@
    buffer_item_name 0, VAR_SPECIAL_x8006
    msgbox_extern 40, 463
    yesno VAR_SPECIAL_RESULT
    closemsg
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne EventQuestExit
    count_alive_mons VAR_SPECIAL_RESULT, 6
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq EventQuestExit
    trainer_battle VAR_SPECIAL_x8005, 0, 0, 0
    check_battle_won VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq RouteAceLost
    setvar VAR_SPECIAL_x8004, \number
    RunNewCommand 32, 1
RouteAceRematchReward\@:
    giveitem VAR_SPECIAL_x8006, 1, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq RouteAceFull
    RunNewCommand 32, 2
    buffer_item_name 0, VAR_SPECIAL_x8006
    msgbox_extern 40, 448
    goto EventQuestMessage
 .endif
.endm
#define ROUTE_ACE(route, bank, x, z, person, sex, lvl, first, second, third, prize) route_ace RouteAce##route, route, ITEM_##prize
#include "../route_aces.def"
#undef ROUTE_ACE
RouteAceLost:
    white_out
    goto EventQuestExit
RouteAceFull:
    msgbox_extern 40, 449
    goto EventQuestMessage
RouteAceThanks:
    msgbox_extern 40, 450
    goto EventQuestMessage

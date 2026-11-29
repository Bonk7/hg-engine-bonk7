.equ GROVYLE_TIME_OBJECT, 90

GrovyleTimeQuest:
    lockall
    faceplayer
    goto_if_set FLAG_GROVYLE_QUEST_STARTED, GrovyleTimeReminder
    play_cry SPECIES_GROVYLE, 0
    wait_cry
    setflag FLAG_GROVYLE_QUEST_STARTED
    msgbox_extern 40, 567
    goto EventQuestMessage
GrovyleTimeReminder:
    msgbox_extern 40, 568
    goto EventQuestMessage

CelebiTimeQuest:
    lockall
    faceplayer
    goto_if_set FLAG_GROVYLE_QUEST_PAID, EventQuestExit
    goto_if_set FLAG_GROVYLE_QUEST_RETURNED, GrovyleTimeReward
    goto_if_unset FLAG_GROVYLE_QUEST_STARTED, GrovyleTimeWaiting
    msgbox_extern 40, 569
    wait_button
    closemsg
    msgbox_extern 40, 570
    wait_button
    closemsg
    play_cry SPECIES_CELEBI, 0
    wait_cry
    play_se SEQ_SE_PL_WARP
    fade_screen 6, 1, 0, RGB_WHITE
    wait_fade
    hide_person GROVYLE_TIME_OBJECT
    setflag FLAG_GROVYLE_QUEST_RETURNED
    fade_screen 6, 1, 1, RGB_WHITE
    wait_fade
    msgbox_extern 40, 571
    wait_button
    closemsg
GrovyleTimeReward:
    hasitem ITEM_TM092, 1, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne GrovyleTimeAlternateReward
    giveitem ITEM_TM092, 1, VAR_SPECIAL_RESULT
    setvar VAR_SPECIAL_x8004, 572
    goto GrovyleTimeFinishReward
GrovyleTimeAlternateReward:
    giveitem ITEM_PP_MAX, 1, VAR_SPECIAL_RESULT
    setvar VAR_SPECIAL_x8004, 575
GrovyleTimeFinishReward:
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq GrovyleTimeBagFull
    setflag FLAG_GROVYLE_QUEST_PAID
    msgbox_extern 40, VAR_SPECIAL_x8004
    wait_button
    closemsg
    hide_person VAR_SPECIAL_LAST_TALKED
    goto EventQuestExit
GrovyleTimeWaiting:
    msgbox_extern 40, 573
    goto EventQuestMessage
GrovyleTimeBagFull:
    msgbox_extern 40, 574
    goto EventQuestMessage

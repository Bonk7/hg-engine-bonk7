TravelJournal:
    lockall
TravelJournalList:
    touchscreen_menu_hide
    prepare_list_local_text 1, 1, 0, 1, VAR_SPECIAL_RESULT
    RunNewCommand 33, 0
    msgbox_extern 40, 464
    show_prepared_list
    touchscreen_menu_show
    closemsg
    compare VAR_SPECIAL_RESULT, 250
    goto_if_eq EventQuestLog
    compare VAR_SPECIAL_RESULT, 251
    goto_if_eq MegaQuestLog
    compare VAR_SPECIAL_RESULT, 250
    goto_if_ge EventQuestExit
    copyvar VAR_SPECIAL_x8004, VAR_SPECIAL_RESULT
    RunNewCommand 33, 1
    msgbox_extern 40, VAR_SPECIAL_x8005
    wait_button
    closemsg
    compare VAR_SPECIAL_x8006, 0
    goto_if_eq TravelJournalList
    msgbox_extern 40, VAR_SPECIAL_x8006
    yesno VAR_SPECIAL_RESULT
    closemsg
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne TravelJournalList
    RunNewCommand 33, 2
    goto TravelJournalList

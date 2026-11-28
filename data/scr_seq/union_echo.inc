// The deep, high and middle stones share the same persistent sequence.
EchoLow:
    lockall
    goto_if_set FLAG_ECHO_AWAKE, EchoHarmony
    clearflag FLAG_ECHO_SECOND
    setflag FLAG_ECHO_FIRST
    msgbox_extern 40, 437
    goto EventQuestMessage
EchoHigh:
    lockall
    goto_if_set FLAG_ECHO_AWAKE, EchoHarmony
    goto_if_unset FLAG_ECHO_FIRST, EchoReset
    goto_if_set FLAG_ECHO_SECOND, EchoReset
    setflag FLAG_ECHO_SECOND
    msgbox_extern 40, 438
    goto EventQuestMessage
EchoMiddle:
    lockall
    goto_if_set FLAG_ECHO_AWAKE, EchoHarmony
    goto_if_unset FLAG_ECHO_SECOND, EchoReset
    setflag FLAG_ECHO_AWAKE
    play_cry SPECIES_ONIX, 0
    wait_cry
    msgbox_extern 40, 439
    goto EventQuestMessage
EchoReset:
    clearflag FLAG_ECHO_FIRST
    clearflag FLAG_ECHO_SECOND
    msgbox_extern 40, 440
    goto EventQuestMessage
EchoHarmony:
    msgbox_extern 40, 441
    goto EventQuestMessage

EchoOnix:
    lockall
    faceplayer
    goto_if_set FLAG_ECHO_REWARDED, EchoRest
    goto_if_set FLAG_ECHO_WON, EchoReward
    goto_if_set FLAG_ECHO_AWAKE, EchoOffer
    msgbox_extern 40, 436
    goto EventQuestMessage
EchoOffer:
    msgbox_extern 40, 442
    yesno VAR_SPECIAL_RESULT
    closemsg
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne EventQuestExit
    count_alive_mons VAR_SPECIAL_RESULT, 6
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq EchoRetry
    wild_battle SPECIES_ONIX, 24, 0
    get_static_encounter_outcome VAR_SPECIAL_RESULT
    switch VAR_SPECIAL_RESULT
    case 1, EchoWon
    case 4, EchoWon
    case 2, EchoLost
    case 3, EchoLost
EchoRetry:
    msgbox_extern 40, 445
    goto EventQuestMessage
EchoLost:
    white_out
    goto EventQuestExit
EchoWon:
    setflag FLAG_ECHO_WON
EchoReward:
    giveitem ITEM_METAL_COAT, 1, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq EchoFull
    setflag FLAG_ECHO_REWARDED
    msgbox_extern 40, 443
    goto EventQuestMessage
EchoFull:
    msgbox_extern 40, 446
    goto EventQuestMessage
EchoRest:
    msgbox_extern 40, 444
    goto EventQuestMessage

.macro excursion_note label, badge, started, done, offer
\label:
    lockall
    goto_if_set \done, ExcursionDone
    goto_if_unset \badge, ExcursionLocked
    setflag \started
    msgbox_extern 40, \offer
    goto EventQuestMessage
.endm

.macro excursion_clue label, started, clue, notice
\label:
    lockall
    goto_if_unset \started, ExcursionFindNotice
    setflag \clue
    msgbox_extern 40, \notice
    goto EventQuestMessage
.endm

.macro excursion_battle label, started, clue, won, paid, ally, foe1, foe2, prize, dialogue, reward
\label:
    lockall
    faceplayer
    goto_if_set \paid, ExcursionDone
    goto_if_set \won, ExcursionPrize\@
    goto_if_unset \started, ExcursionFindNotice
    goto_if_unset \clue, ExcursionReadClue
    msgbox_extern 40, \dialogue
    yesno VAR_SPECIAL_RESULT
    closemsg
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne EventQuestExit
    count_alive_mons VAR_SPECIAL_RESULT, 6
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq EventQuestExit
    multi_battle \ally, \foe1, \foe2, 1
    check_battle_won VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq RouteAceLost
    setflag \won
ExcursionPrize\@:
    giveitem \prize, 1, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq RouteAceFull
    setflag \paid
    msgbox_extern 40, \reward
    goto EventQuestMessage
.endm

excursion_note FalknerNote, FLAG_GOT_TM51_FROM_FALKNER, FLAG_FALKNER_EXCURSION, FLAG_FALKNER_EXCURSION_PAID, 502
excursion_clue FalknerBeam, FLAG_FALKNER_EXCURSION, FLAG_FALKNER_EXCURSION_CLUE, 503
excursion_battle FalknerExcursion, FLAG_FALKNER_EXCURSION, FLAG_FALKNER_EXCURSION_CLUE, FLAG_FALKNER_EXCURSION_WON, FLAG_FALKNER_EXCURSION_PAID, 830, 831, 832, ITEM_SHARP_BEAK, 504, 505

excursion_note MortyNote, FLAG_GOT_TM30_FROM_MORTY, FLAG_MORTY_EXCURSION, FLAG_MORTY_EXCURSION_PAID, 506
excursion_clue MortyInscription, FLAG_MORTY_EXCURSION, FLAG_MORTY_EXCURSION_CLUE, 507
excursion_battle MortyExcursion, FLAG_MORTY_EXCURSION, FLAG_MORTY_EXCURSION_CLUE, FLAG_MORTY_EXCURSION_WON, FLAG_MORTY_EXCURSION_PAID, 833, 834, 835, ITEM_SPELL_TAG, 508, 509

ExcursionLocked:
    msgbox_extern 40, 510
    goto EventQuestMessage
ExcursionDone:
    msgbox_extern 40, 511
    goto EventQuestMessage
ExcursionFindNotice:
    msgbox_extern 40, 512
    goto EventQuestMessage
ExcursionReadClue:
    msgbox_extern 40, 513
    goto EventQuestMessage

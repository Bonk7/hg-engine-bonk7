.equ WILD_BATTLE_TRAIL_REWARD, 0x80

// Each trail keeps the encounter available after fleeing, and the reward
// available after the battle if the Bag could not hold it.
.macro wild_trail label, started, ready, won, paid, species, level, prize, intro, clue, offer, reward, tracked=0
\label\()Notice:
    lockall
    faceplayer
    goto_if_set \paid, WildTrailDone
    goto_if_set \won, WildTrailReturnToPrize
    setflag \started
    msgbox_extern 40, \intro
    goto EventQuestMessage

 .if \tracked
\label\()Tracks:
    lockall
    goto_if_set \paid, WildTrailDone
    goto_if_unset \started, WildTrailMissingLead
    setflag \tracked
    msgbox_extern 40, \clue
    goto EventQuestMessage
 .endif

\label\()Encounter:
    lockall
\label\()EncounterLocked:
    goto_if_set \paid, WildTrailDone
    goto_if_set \won, WildTrailReward\@
    goto_if_unset \ready, WildTrailMissingTracks
    msgbox_extern 40, \offer
    yesno VAR_SPECIAL_RESULT
    closemsg
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne EventQuestExit
    count_alive_mons VAR_SPECIAL_RESULT, 6
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq WildTrailRetry
    wild_battle \species, \level, WILD_BATTLE_TRAIL_REWARD
    get_static_encounter_outcome VAR_SPECIAL_RESULT
    switch VAR_SPECIAL_RESULT
    case 1, WildTrailWon\@
    case 4, WildTrailWon\@
    case 2, EchoLost
    case 3, EchoLost
    goto WildTrailRetry
WildTrailWon\@:
    setflag \won
WildTrailReward\@:
    giveitem \prize, 1, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq WildTrailBagFull
    setflag \paid
    hide_person VAR_SPECIAL_LAST_TALKED
    msgbox_extern 40, \reward
    goto EventQuestMessage
.endm

wild_trail LeekTrail, FLAG_LEEK_TRAIL_STARTED, FLAG_LEEK_TRAIL_READY, FLAG_LEEK_TRAIL_WON, FLAG_LEEK_TRAIL_PAID, SPECIES_FARFETCHD, 28, ITEM_LEEK, 528, 529, 531, 532, FLAG_LEEK_TRAIL_TRACKS
wild_trail CliffTrail, FLAG_CLIFF_TRAIL_STARTED, FLAG_CLIFF_TRAIL_READY, FLAG_CLIFF_TRAIL_WON, FLAG_CLIFF_TRAIL_PAID, SPECIES_GLIGAR, 40, ITEM_RAZOR_FANG, 533, 534, 536, 537
wild_trail TideTrail, FLAG_TIDE_TRAIL_STARTED, FLAG_TIDE_TRAIL_READY, FLAG_TIDE_TRAIL_WON, FLAG_TIDE_TRAIL_PAID, SPECIES_KINGLER, 55, ITEM_SHELL_BELL, 538, 539, 540, 541

wild_trail BurrowTrail, FLAG_BURROW_TRAIL_STARTED, FLAG_BURROW_TRAIL_READY, FLAG_BURROW_TRAIL_WON, FLAG_BURROW_TRAIL_PAID, SPECIES_DUNSPARCE, 8, ITEM_SMOKE_BALL, 558, 559, 560, 561, FLAG_BURROW_TRAIL_READY

LeekTrailBait:
    lockall
    goto_if_set FLAG_LEEK_TRAIL_READY, LeekTrailEncounterLocked
    goto_if_unset FLAG_LEEK_TRAIL_STARTED, WildTrailMissingLead
    goto_if_unset FLAG_LEEK_TRAIL_TRACKS, WildTrailMissingTracks
    hasitem ITEM_ORAN_BERRY, 1, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq LeekTrailNoBerry
    msgbox_extern 40, 530
    yesno VAR_SPECIAL_RESULT
    closemsg
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne EventQuestExit
    takeitem ITEM_ORAN_BERRY, 1, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq LeekTrailNoBerry
    setflag FLAG_LEEK_TRAIL_READY
    play_cry SPECIES_FARFETCHD, 0
    wait_cry
    goto LeekTrailEncounterLocked
LeekTrailNoBerry:
    msgbox_extern 40, 542
    goto EventQuestMessage

CliffTrailHighMark:
    lockall
    goto_if_unset FLAG_CLIFF_TRAIL_STARTED, WildTrailMissingLead
    setflag FLAG_CLIFF_TRAIL_HIGH
    msgbox_extern 40, 534
    goto EventQuestMessage
CliffTrailLowMark:
    lockall
    goto_if_unset FLAG_CLIFF_TRAIL_HIGH, WildTrailMissingTracks
    setflag FLAG_CLIFF_TRAIL_READY
    msgbox_extern 40, 535
    goto EventQuestMessage

TideTrailBoard:
    lockall
    goto_if_unset FLAG_TIDE_TRAIL_STARTED, WildTrailMissingLead
    setflag FLAG_TIDE_TRAIL_READY
    msgbox_extern 40, 539
    goto EventQuestMessage

WildTrailDone:
    msgbox_extern 40, 543
    goto EventQuestMessage
WildTrailMissingLead:
    msgbox_extern 40, 544
    goto EventQuestMessage
WildTrailMissingTracks:
    msgbox_extern 40, 545
    goto EventQuestMessage
WildTrailReturnToPrize:
    msgbox_extern 40, 546
    goto EventQuestMessage
WildTrailRetry:
    msgbox_extern 40, 547
    goto EventQuestMessage
WildTrailBagFull:
    msgbox_extern 40, 548
    goto EventQuestMessage

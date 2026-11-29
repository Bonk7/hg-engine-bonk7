// A fieldworker introduces each survey beside the entrance and pays on return.
.macro cave_survey label, assignment, found, paid, prize, offer, reminder, reward, report=0
\label:
    lockall
    faceplayer
    goto_if_set \paid, CaveSurveyDone
    goto_if_set \found, SurveyReward\@
    goto_if_set \assignment, SurveyReminder\@
    setflag \assignment
    msgbox_extern 40, \offer
    goto EventQuestMessage
SurveyReminder\@:
    msgbox_extern 40, \reminder
    goto EventQuestMessage
SurveyReward\@:
.if \report
    msgbox_extern 40, \report
    yesno VAR_SPECIAL_RESULT
    closemsg
    compare VAR_SPECIAL_RESULT, 0
    goto_if_ne CaveSurveyCheckMarker
.endif
    giveitem \prize, 1, VAR_SPECIAL_RESULT
    compare VAR_SPECIAL_RESULT, 0
    goto_if_eq RouteAceFull
    setflag \paid
    msgbox_extern 40, \reward
    goto EventQuestMessage
.endm

.macro survey_marker label, assignment, found, inscription
\label:
    lockall
    goto_if_unset \assignment, CaveSurveyUnknown
    setflag \found
    msgbox_extern 40, \inscription
    goto EventQuestMessage
.endm

cave_survey MortarSurvey, FLAG_MORTAR_SURVEY, FLAG_MORTAR_FOUND, FLAG_MORTAR_PAID, ITEM_EXPERT_BELT, 451, 452, 454
survey_marker MortarMarker, FLAG_MORTAR_SURVEY, FLAG_MORTAR_FOUND, 453
cave_survey WhirlSurvey, FLAG_WHIRL_SURVEY, FLAG_WHIRL_FOUND, FLAG_WHIRL_PAID, ITEM_MYSTIC_WATER, 455, 456, 458, 461
survey_marker WhirlMarker, FLAG_WHIRL_SURVEY, FLAG_WHIRL_FOUND, 457

CaveSurveyUnknown:
    msgbox_extern 40, 459
    goto EventQuestMessage
CaveSurveyDone:
    msgbox_extern 40, 460
    goto EventQuestMessage

CaveSurveyCheckMarker:
    msgbox_extern 40, 462
    goto EventQuestMessage

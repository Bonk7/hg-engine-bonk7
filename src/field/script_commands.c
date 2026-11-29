#include "config.h"
#include "debug.h"
#include "types.h"

#include "constants/ability.h"
#include "constants/file.h"
#include "constants/game.h"
#include "constants/generated/learnsets.h"
#include "constants/hold_item_effects.h"
#include "constants/item.h"
#include "constants/moves.h"
#include "constants/species.h"
#include "constants/weather_numbers.h"

#include "bag.h"
#include "battle.h"
#include "legendary_trials.h"
#include "message.h"
#include "pokemon.h"
#include "rtc.h"
#include "save.h"
#include "script.h"

void SetupAndStartTotemBattle(TaskManager *taskManager, u16 species, u8 level, u32 *winFlag, BOOL shiny);

enum {
    WILD_BATTLE_TRAIL_REWARD = 0x80,
    SCRIPTED_WILD_CAN_FLEE = 8,
};

/**
 *  @brief script command to give an egg adapted to set the hidden ability
 *
 *  @param ctx script context structure
 *  @return FALSE
 */
BOOL ScrCmd_GiveEgg(SCRIPTCONTEXT *ctx)
{
    FieldSystem *fsys = ctx->fsys;
    void *profile = Sav2_PlayerData_GetProfileAddr(fsys->savedata);

    u16 species = ScriptGetVar(ctx);

    u32 form = (species & 0xF800) >> 11; // extract form from egg
    species = species & 0x7FF;

    u16 offset = ScriptGetVar(ctx);

    struct Party *party = SaveData_GetPlayerPartyPtr(fsys->savedata);
    u8 partyCount = party->count;
    if (partyCount < 6) {
        struct PartyPokemon *pokemon = AllocMonZeroed(11);
        ZeroMonData(pokemon);
        int val = sub_02017FE4(1, offset);

        SetEggStats(pokemon, species, 1, profile, 3, val);

        SetMonData(pokemon, MON_DATA_FORM, &form); // add form capability

        ClearMonMoves(pokemon);
        InitBoxMonMoveset(&pokemon->box);

        if (CheckScriptFlag(HIDDEN_ABILITIES_FLAG) == 1) // add HA capability
        {
            SET_MON_HIDDEN_ABILITY_BIT(pokemon)
            ResetPartyPokemonAbility(pokemon);
            ClearScriptFlag(HIDDEN_ABILITIES_FLAG);
        }

        PokeParty_Add(party, pokemon);
        sys_FreeMemoryEz(pokemon);
    }

    return FALSE;
}

/**
 *  @brief script command to give the togepi egg
 *
 *  @param ctx script context structure
 *  @return FALSE
 */
BOOL ScrCmd_GiveTogepiEgg(SCRIPTCONTEXT *ctx)
{
    s32 i;
    u8 pp;
    u16 moveData;
    struct PartyPokemon *togepi;
    void *profile;
    struct Party *party;
    FieldSystem *fsys = ctx->fsys;

    profile = Sav2_PlayerData_GetProfileAddr(fsys->savedata);
    party = SaveData_GetPlayerPartyPtr(fsys->savedata);

    if (party->count >= 6) {
        return FALSE;
    }

    togepi = AllocMonZeroed(11);
    ZeroMonData(togepi);

    SetEggStats(togepi, SPECIES_TOGEPI, 1, profile, 3, sub_02017FE4(1, 13));

    // SetMonData(togepi, MON_DATA_FORM, &form); // add form capability

    // ClearMonMoves(pokemon);
    // InitBoxMonMoveset(&pokemon->box);

    for (i = 0; i < 4; i++) {
        if (!GetMonData(togepi, MON_DATA_MOVE1 + i, 0)) {
            break;
        }
    }

    if (i == 4) {
        i = 3;
    }

    moveData = MOVE_EXTRASENSORY; // add extrasensory to the togepi
    SetMonData(togepi, MON_DATA_MOVE1 + i, &moveData);

    pp = GetMonData(togepi, MON_DATA_MOVE1MAXPP + i, 0);
    SetMonData(togepi, MON_DATA_MOVE1PP + i, &pp);

    if (CheckScriptFlag(HIDDEN_ABILITIES_FLAG) == 1) // add HA capability
    {
        SET_MON_HIDDEN_ABILITY_BIT(togepi)
        ResetPartyPokemonAbility(togepi);
        ClearScriptFlag(HIDDEN_ABILITIES_FLAG);
    }

    if (PokeParty_Add(party, togepi)) {
        SaveMisc_SetTogepiPersonalityGender(Sav2_Misc_get(fsys->savedata),
                                           GetMonData(togepi, MON_DATA_PERSONALITY, NULL),
                                           GetMonData(togepi, MON_DATA_GENDER, NULL));
    }
    sys_FreeMemoryEz(togepi);

    return FALSE;
}

BOOL ScrCmd_DaycareSanitizeMon(SCRIPTCONTEXT *ctx)
{
    struct PartyPokemon *partyMon;

    FieldSystem *fieldSystem = ctx->fsys;
    u16 party_slot = ScriptGetVar(ctx);
    u16 *ret_ptr = ScriptGetVarPointer(ctx);
    void *party = SaveData_GetPlayerPartyPtr(fieldSystem->savedata);
    partyMon = Party_GetMonByIndex(party, party_slot);

    *ret_ptr = 0;

    if (party_slot == 0xFF) {
        return FALSE;
    }

    u32 held_item = GetMonData(partyMon, MON_DATA_HELD_ITEM, NULL);
    if (held_item == ITEM_GRISEOUS_ORB) {
        BAG_DATA *bag = Sav2_Bag_get(fieldSystem->savedata);
        if (!Bag_AddItem(bag, ITEM_GRISEOUS_ORB, 1, 11)) {
            *ret_ptr = 0xFF;
            return FALSE;
        }

        u32 no_item = ITEM_NONE;
        SetMonData(partyMon, MON_DATA_HELD_ITEM, &no_item);
    }

    s32 form = GetMonData(partyMon, MON_DATA_FORM, NULL);
    if (form > 0) {
        u32 species = GetMonData(partyMon, MON_DATA_SPECIES, NULL);
        switch (species) {
        case SPECIES_GIRATINA:
            PokeParaGiratinaFormChange(partyMon);
            break;
        case SPECIES_ROTOM:
            Mon_UpdateRotomForm(partyMon, 0, 0);
            break;
        case SPECIES_SHAYMIN:
            Mon_UpdateShayminForm(partyMon, 0);
            break;
        }
    }

    // Get the other mon in the Daycare
    Daycare *daycare = Save_Daycare_Get(SaveBlock2_get());
    struct BoxPokemon *daycareMon;

    daycareMon = Daycare_GetBoxMonI(daycare, 0);

    // Only perform custom logic if there is already a deposited mon
    if (GetBoxMonData(daycareMon, MON_DATA_SPECIES, NULL) != SPECIES_NONE) {
        u32 inheriterMoves[4];
        u32 donorMoves[4];
        u16 temp_egg_moves[MAX_EGG_MOVES];
        u16 baby_egg_moves[MAX_EGG_MOVES];
        u8 potentialOverrideMoveSlot;
        u8 numEggMoves;
        u32 newMove;
        u32 pp;
        // u8 buf[64];

        // Begin custom logic for Mirror Herb
        if (GetMonData(partyMon, MON_DATA_HELD_ITEM, NULL) == ITEM_MIRROR_HERB || GetMonData(partyMon, MON_DATA_SPECIES, NULL) == GetBoxMonData(daycareMon, MON_DATA_SPECIES, NULL)) {
            // sprintf(buf, "Party mon logic.\n");
            // debugsyscall(buf);

            // Check if there is an empty moveslot
            for (potentialOverrideMoveSlot = 0; potentialOverrideMoveSlot < 4; potentialOverrideMoveSlot++) {
                if (GetMonData(partyMon, MON_DATA_MOVE1 + potentialOverrideMoveSlot, NULL) == MOVE_NONE) {
                    break;
                }
            }

            // sprintf(buf, "potentialOverrideMoveSlot: %d.\n", potentialOverrideMoveSlot);
            // debugsyscall(buf);

            for (u8 i = 0; i < 4; i++) {
                inheriterMoves[i] = GetMonData(partyMon, MON_DATA_MOVE1 + i, NULL);
                // sprintf(buf, "inheriterMoves %d: %d.\n", i, inheriterMoves[i]);
                // debugsyscall(buf);
            }

            if (potentialOverrideMoveSlot != 4) {
                numEggMoves = LoadEggMoves(partyMon, temp_egg_moves);

                u32 numAvailableToInheritMoves = 0;
                for (u8 i = 0; i < numEggMoves; i++) {
                    if (temp_egg_moves[i] != inheriterMoves[0] && temp_egg_moves[i] != inheriterMoves[1] && temp_egg_moves[i] != inheriterMoves[2] && temp_egg_moves[i] != inheriterMoves[3]) {
                        baby_egg_moves[numAvailableToInheritMoves] = temp_egg_moves[i];

                        // sprintf(buf, "baby_egg_moves %d: %d.\n", numAvailableToInheritMoves, baby_egg_moves[numAvailableToInheritMoves]);
                        // debugsyscall(buf);

                        numAvailableToInheritMoves++;
                    }
                }

                donorMoves[0] = GetBoxMonData(daycareMon, MON_DATA_MOVE1, NULL);
                donorMoves[1] = GetBoxMonData(daycareMon, MON_DATA_MOVE2, NULL);
                donorMoves[2] = GetBoxMonData(daycareMon, MON_DATA_MOVE3, NULL);
                donorMoves[3] = GetBoxMonData(daycareMon, MON_DATA_MOVE4, NULL);

                for (u8 i = 0; i < 4; i++) {
                    for (u8 j = 0; j < numAvailableToInheritMoves; j++) {
                        if (donorMoves[i] == baby_egg_moves[j]) {
                            newMove = baby_egg_moves[j];
                            SetMonData(partyMon, MON_DATA_MOVE1 + potentialOverrideMoveSlot, &newMove);
                            pp = GetMonData(partyMon, MON_DATA_MOVE1MAXPP + potentialOverrideMoveSlot, NULL);
                            SetMonData(partyMon, MON_DATA_MOVE1PP + potentialOverrideMoveSlot, &pp);
                            potentialOverrideMoveSlot++;
                            if (potentialOverrideMoveSlot >= 4) {
                                break;
                            }
                        }
                    }
                    if (potentialOverrideMoveSlot >= 4) {
                        break;
                    }
                }
            }
        }

        if (GetBoxMonData(daycareMon, MON_DATA_HELD_ITEM, NULL) == ITEM_MIRROR_HERB || GetMonData(partyMon, MON_DATA_SPECIES, NULL) == GetBoxMonData(daycareMon, MON_DATA_SPECIES, NULL)) {
            // sprintf(buf, "Party mon logic.\n");
            // debugsyscall(buf);

            // Check if there is an empty moveslot
            for (potentialOverrideMoveSlot = 0; potentialOverrideMoveSlot < 4; potentialOverrideMoveSlot++) {
                if (GetBoxMonData(daycareMon, MON_DATA_MOVE1 + potentialOverrideMoveSlot, NULL) == MOVE_NONE) {
                    break;
                }
            }

            // sprintf(buf, "potentialOverrideMoveSlot: %d.\n", potentialOverrideMoveSlot);
            // debugsyscall(buf);

            for (u8 i = 0; i < 4; i++) {
                inheriterMoves[i] = GetMonData(partyMon, MON_DATA_MOVE1 + i, NULL);
                // sprintf(buf, "inheriterMoves %d: %d.\n", i, inheriterMoves[i]);
                // debugsyscall(buf);
            }

            if (potentialOverrideMoveSlot != 4) {
                numEggMoves = LoadEggMoves((struct PartyPokemon *)daycareMon, baby_egg_moves);

                u32 numAvailableToInheritMoves = 0;
                for (u8 i = 0; i < numEggMoves; i++) {
                    if (temp_egg_moves[i] != inheriterMoves[0] && temp_egg_moves[i] != inheriterMoves[1] && temp_egg_moves[i] != inheriterMoves[2] && temp_egg_moves[i] != inheriterMoves[3]) {
                        baby_egg_moves[numAvailableToInheritMoves] = temp_egg_moves[i];

                        // sprintf(buf, "baby_egg_moves %d: %d.\n", numAvailableToInheritMoves, baby_egg_moves[numAvailableToInheritMoves]);
                        // debugsyscall(buf);

                        numAvailableToInheritMoves++;
                    }
                }

                donorMoves[0] = GetMonData(partyMon, MON_DATA_MOVE1, NULL);
                donorMoves[1] = GetMonData(partyMon, MON_DATA_MOVE2, NULL);
                donorMoves[2] = GetMonData(partyMon, MON_DATA_MOVE3, NULL);
                donorMoves[3] = GetMonData(partyMon, MON_DATA_MOVE4, NULL);

                for (u8 i = 0; i < 4; i++) {
                    for (u8 j = 0; j < numAvailableToInheritMoves; j++) {
                        if (donorMoves[i] == baby_egg_moves[j]) {
                            newMove = baby_egg_moves[j];
                            SetBoxMonData(daycareMon, MON_DATA_MOVE1 + potentialOverrideMoveSlot, &newMove);
                            pp = GetBoxMonData(daycareMon, MON_DATA_MOVE1MAXPP + potentialOverrideMoveSlot, NULL);
                            SetBoxMonData(daycareMon, MON_DATA_MOVE1PP + potentialOverrideMoveSlot, &pp);
                            potentialOverrideMoveSlot++;
                            if (potentialOverrideMoveSlot >= 4) {
                                break;
                            }
                        }
                    }
                    if (potentialOverrideMoveSlot >= 4) {
                        break;
                    }
                }
            }
        }
    }
    return FALSE;
}

static BOOL StartWildTrailBattle(SCRIPTCONTEXT *ctx, u16 species, u8 level, u32 *winFlag)
{
    static const struct {
        u16 species;
        u16 move;
        u8 perfectStats[3];
    } rewards[] = {
        {SPECIES_FARFETCHD, MOVE_LEAF_BLADE, {MON_DATA_ATK_IV, MON_DATA_SPEED_IV, MON_DATA_HP_IV}},
        {SPECIES_GLIGAR, MOVE_NIGHT_SLASH, {MON_DATA_HP_IV, MON_DATA_DEF_IV, MON_DATA_SPEED_IV}},
        {SPECIES_KINGLER, MOVE_LIQUIDATION, {MON_DATA_ATK_IV, MON_DATA_DEF_IV, MON_DATA_HP_IV}},
        {SPECIES_DUNSPARCE, MOVE_HEADBUTT, {MON_DATA_HP_IV, MON_DATA_ATK_IV, MON_DATA_SPDEF_IV}},
    };
    unsigned i = 0;
    while (i < NELEMS(rewards) && rewards[i].species != species) {
        i++;
    }
    if (i == NELEMS(rewards)) {
        return FALSE;
    }

    FieldSystem *field = ctx->fsys;
    BattleSetup *setup = BattleSetup_New(HEAPID_WORLD, BATTLE_TYPE_WILD_MON);
    BattleSetup_InitFromFieldSystem(setup, field);
    ov02_02247F30(field, species, level, FALSE, setup);
    setup->battleSpecial |= SCRIPTED_WILD_CAN_FLEE;

    struct PartyPokemon *mon = Party_GetMonByIndex(setup->party[BATTLER_ENEMY], 0);
    u16 ability = GetMonHiddenAbility(species, GetMonData(mon, MON_DATA_FORM, NULL));
    SET_MON_HIDDEN_ABILITY_BIT(mon);
    SetMonData(mon, MON_DATA_ABILITY, &ability);
    u32 iv = 31;
    for (unsigned stat = 0; stat < NELEMS(rewards[i].perfectStats); stat++) {
        SetMonData(mon, rewards[i].perfectStats[stat], &iv);
    }
    unsigned moveField = MON_DATA_MOVE1;
    while (moveField <= MON_DATA_MOVE4 && GetMonData(mon, moveField, NULL) != rewards[i].move) {
        moveField++;
    }
    if (moveField > MON_DATA_MOVE4) {
        SetPartyPokemonMoveAtPos(mon, rewards[i].move, 0);
    }
    RecalcPartyPokemonStats(mon);
    u32 hp = GetMonData(mon, MON_DATA_MAXHP, NULL);
    SetMonData(mon, MON_DATA_HP, &hp);

    GameStats_Inc(Save_GameStats_Get(field->savedata), GAME_STAT_WILD_ENCOUNTERS);
    CallTask_StartEncounter(ctx->taskman, setup, BattleSetup_GetWildTransitionEffect(setup),
                            BattleSetup_GetWildBattleMusic(setup), winFlag);
    return TRUE;
}

BOOL ScrCmd_WildBattle(SCRIPTCONTEXT *ctx)
{
    u32 *winFlag = FieldSysGetAttrAddr(ctx->fsys, 24); // SCRIPTENV_BATTLE_WIN_FLAG = 24
    u16 species = ScriptGetVar(ctx);
    u16 level = ScriptGetVar(ctx);
    u8 shiny = ScriptReadByte(ctx);
    // This argument mode is emitted only by the wild trail script macro.
    if (shiny == WILD_BATTLE_TRAIL_REWARD) {
        if (!StartWildTrailBattle(ctx, species, level, winFlag)) {
            SetupAndStartWildBattle(ctx->taskman, species, level, winFlag, TRUE, FALSE);
        }
        return TRUE;
    }
    // Set this var to 1 in DSPRE just prior to starting a forced wild battle to turn it into a Totem battle.
    if (GetScriptVar(0x800B)) {
        SetupAndStartTotemBattle(ctx->taskman, species, level, winFlag, shiny);
    } else if (!LegendaryTrial_HandleEncounter(ctx, species, level, shiny)) {
        SetupAndStartWildBattle(ctx->taskman, species, level, winFlag, TRUE, shiny);
    }
    return TRUE;
}

void SetupAndStartTotemBattle(TaskManager *taskManager, u16 species, u8 level, u32 *winFlag, BOOL shiny)
{
    FieldSystem *fieldSystem = taskManager->fieldSystem;
    struct BattleSetup *setup = BattleSetup_New(HEAPID_WORLD, BATTLE_TYPE_TOTEM);
    BattleSetup_InitFromFieldSystem(setup, fieldSystem);
    ov02_02247F30(fieldSystem, species, level, shiny, setup);

    // Uncomment this line if you want to manually adjust specific elements according to Totem Species.
    // struct PartyPokemon *totem = Party_GetMonByIndex(setup->party[BATTLER_ENEMY], 0);

    switch (species) {
        // You can use the case below as a template:
        /*case SPECIES_GYARADOS:
            // Ability:
            u16 data_1 = ABILITY_MOXIE;
            SetMonData(totem, MON_DATA_ABILITY, &data_1);

            // Item:
            data_1 = ITEM_WACAN_BERRY;
            SetMonData(totem, MON_DATA_HELD_ITEM, &data_1);

            // Move slot 1:
            data_1 = MOVE_AQUA_TAIL;
            SetMonData(totem, MON_DATA_MOVE1, &data_1);
            data_1 = GetMoveMaxPP(data_1, 0);
            SetMonData(totem, MON_DATA_MOVE1PP, &data_1);
            data_1 = 0;
            SetMonData(totem, MON_DATA_MOVE1PPUP, &data_1);

            // Move slot 2:
            data_1 = MOVE_ICE_FANG;
            SetMonData(totem, MON_DATA_MOVE2, &data_1);
            data_1 = GetMoveMaxPP(data_1, 0);
            SetMonData(totem, MON_DATA_MOVE2PP, &data_1);
            data_1 = 0;
            SetMonData(totem, MON_DATA_MOVE2PPUP, &data_1);

            // Move slot 3:
            data_1 = MOVE_CRUNCH;
            SetMonData(totem, MON_DATA_MOVE3, &data_1);
            data_1 = GetMoveMaxPP(data_1, 0);
            SetMonData(totem, MON_DATA_MOVE3PP, &data_1);
            data_1 = 0;
            SetMonData(totem, MON_DATA_MOVE3PPUP, &data_1);

            // Move slot 4:
            data_1 = MOVE_DRAGON_DANCE;
            SetMonData(totem, MON_DATA_MOVE4, &data_1);
            data_1 = GetMoveMaxPP(data_1, 0);
            SetMonData(totem, MON_DATA_MOVE4PP, &data_1);
            data_1 = 0;
            SetMonData(totem, MON_DATA_MOVE4PPUP, &data_1);
            break;

            // IVs:
            data_1 = 20;
            SetMonData(totem, MON_DATA_HP_IV, &data_1);
            SetMonData(totem, MON_DATA_ATK_IV, &data_1);
            SetMonData(totem, MON_DATA_DEF_IV, &data_1);
            SetMonData(totem, MON_DATA_SPEED_IV, &data_1);
            SetMonData(totem, MON_DATA_SPATK_IV, &data_1);
            SetMonData(totem, MON_DATA_SPDEF_IV, &data_1);

            // Nature:
            data_1 = NATURE_ADAMANT;
            u32 pid_1 = GetMonData(totem, MON_DATA_PERSONALITY, NULL);
            u8 currentNature_1 = pid_1 % 25;
            pid_1 = pid_1 + data_1 - currentNature_1;
            SetMonData(totem, MON_DATA_PERSONALITY, &pid_1);
            break;*/

    default:
        break;
    }

    GameStats_Inc(Save_GameStats_Get(fieldSystem->savedata), GAME_STAT_WILD_ENCOUNTERS);

    CallTask_StartEncounter(taskManager, setup, BattleSetup_GetWildTransitionEffect(setup), BattleSetup_GetWildBattleMusic(setup), winFlag);
}

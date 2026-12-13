#include "types.h"
#include "constants/file.h"
#include "constants/species.h"
#include "constants/item.h"
#include "pokemon.h"
#include "save.h"

static void ApplyDarkBall(struct PartyPokemon *mon, struct PlayerProfile *profile)
{
    // First battles only. Johto follows story order, Kanto ascending ace level.
    static const u8 levels[] = {
        15, 21, 25, 30, 35, 40, 39, 48,
        58, 59, 60, 61, 62, 62, 65, 69, 100,
    };
    unsigned badges = 0;
    for (int i = 0; i < 16; i++) {
        badges += !!PlayerProfile_TestBadgeFlag(profile, i);
    }

    u8 level = levels[badges];
    u8 iv = 31;
    for (int i = 0; i < 6; i++) {
        SetMonData(mon, MON_DATA_HP_IV + i, &iv);
    }
    int species = GetMonData(mon, MON_DATA_SPECIES, NULL);
    int growth = PokePersonalParaGet(species, PERSONAL_EXP_GROUP);
    u32 experience = GetExpByGrowthRateAndLevel(growth, level);
    SetMonData(mon, MON_DATA_EXPERIENCE, &experience);
    SetMonData(mon, MON_DATA_LEVEL, &level);
}

static u16 CaptureEvolutionTarget(u16 species, u8 form, u32 pid)
{
    struct Evolution entries[MAX_EVOS_PER_POKE];
    u16 choices[MAX_EVOS_PER_POKE];
    unsigned count = 0;
    if (species == SPECIES_PICHU && form == 1) {
        return 0;
    }
    // Both additional Burmy cloaks use the same gender split as Plant Cloak.
    int index = species == SPECIES_BURMY ? species : PokeOtherFormMonsNoGet(species, form);
    if (index <= 0 || index > MAX_SPECIES_INCLUDING_FORMS) {
        return 0;
    }
    // The full archive member also contains a trailing terminator.
    ReadFromNarcMemberByIdPair(entries, ARC_EVOLUTIONS, index, 0, sizeof(entries));
    u32 gender = GrabSexFromSpeciesAndForm(species, pid, form);
    for (unsigned i = 0; i < MAX_EVOS_PER_POKE; i++) {
        u16 method = entries[i].method;
        u16 target = entries[i].target;
        u16 next = target & 0x7FF;
        if (!method || !next || next > SPECIES_MAX_MON_NUM || next == species
            || method == EVO_LEVEL_SHEDINJA) {
            continue;
        }
        if ((method == EVO_LEVEL_MALE || method == EVO_STONE_MALE) && gender != POKEMON_GENDER_MALE) {
            continue;
        }
        if ((method == EVO_LEVEL_FEMALE || method == EVO_STONE_FEMALE) && gender != POKEMON_GENDER_FEMALE) {
            continue;
        }
        if ((method == EVO_LEVEL_PID_LO && (pid >> 16) % 10 >= 5)
            || (method == EVO_LEVEL_PID_HI && (pid >> 16) % 10 < 5)) {
            continue;
        }
        // Do not overweight species that have both a trade and an item path.
        unsigned j = 0;
        while (j < count && choices[j] != target) {
            j++;
        }
        if (j == count) {
            choices[count++] = target;
        }
    }
    return count ? choices[(pid >> 16) % count] : 0;
}

static void BoostFinalStage(struct PartyPokemon *mon, u16 species, u8 form)
{
    u8 scores[6] = {0};
    for (int stat = 0; stat < 6; stat++) {
        if (GetMonData(mon, MON_DATA_HP_IV + stat, NULL) < 31) {
            scores[stat] = PokeFormNoPersonalParaGet(species, form, PERSONAL_BASE_HP + stat);
        }
    }
    for (int n = 0; n < 3; n++) {
        int best = 0;
        for (int stat = 1; stat < 6; stat++) {
            if (scores[stat] > scores[best]) {
                best = stat;
            }
        }
        if (!scores[best]) {
            break;
        }
        u8 iv = 31;
        SetMonData(mon, MON_DATA_HP_IV + best, &iv);
        scores[best] = 0;
    }
}

// Only inherit matching cosmetic variants. A regional form must never turn
// into an unrelated Mega or Gigantamax form with the same index.
static u8 CaptureEvolutionForm(u16 species, u8 previous, u8 target)
{
    if (target) {
        // Some Alcremie patterns have no model or map to a temporary form.
        u16 mapped = 0;
        ReadFromNarcMemberByIdPair(&mapped, ARC_CODE_ADDONS, CODE_ADDON_FORM_DATA,
                                   sizeof(u16) * (32 * species + target - 1), sizeof(mapped));
        return mapped && !(mapped & NEEDS_REVERSION) && mapped <= MAX_SPECIES_INCLUDING_FORMS ? target : 0;
    }
    switch (species) {
    case SPECIES_WORMADAM:
    case SPECIES_GASTRODON:
    case SPECIES_SAWSBUCK:
    case SPECIES_FLOETTE:
    case SPECIES_FLORGES:
    case SPECIES_GOURGEIST:
    case SPECIES_POLTEAGEIST:
    case SPECIES_SINISTCHA:
        return previous;
    default:
        return 0;
    }
}

static void ApplyEvolutionBall(struct PartyPokemon *mon)
{
    u16 original = GetMonData(mon, MON_DATA_SPECIES, NULL);
    u16 species = original;
    u8 form = GetMonData(mon, MON_DATA_FORM, NULL);
    u32 pid = GetMonData(mon, MON_DATA_PERSONALITY, NULL);
    // The longest family has two steps. Bound traversal even for malformed data.
    for (int step = 0; step < 2; step++) {
        u16 target = CaptureEvolutionTarget(species, form, pid);
        if (!target || (target & 0x7FF) == original) {
            break;
        }
        species = target & 0x7FF;
        form = CaptureEvolutionForm(species, form, target >> 11);
        SetMonData(mon, MON_DATA_SPECIES, &species);
        SetMonData(mon, MON_DATA_FORM, &form);
        UpdatePokedexWithReceivedSpecies(sSaveDataPtr, mon);
    }
    if (original == species) {
        BoostFinalStage(mon, species, form);
    } else {
        if (!GetMonData(mon, MON_DATA_HAS_NICKNAME, NULL)) {
            SetMonData(mon, MON_DATA_SPECIES_NAME, NULL);
        }
        ResetPartyPokemonAbility(mon);
        u32 growth = PokeFormNoPersonalParaGet(species, form, PERSONAL_EXP_GROUP);
        if (growth != PokePersonalParaGet(original, PERSONAL_EXP_GROUP)) {
            u32 level = GetMonData(mon, MON_DATA_LEVEL, NULL);
            u32 exp = GetExpByGrowthRateAndLevel(growth, level);
            SetMonData(mon, MON_DATA_EXPERIENCE, &exp);
        }
    }
}

void __attribute__((section(".init"))) CaptureBallEffects(struct PartyPokemon *mon, struct PlayerProfile *profile, int item)
{
    if (item == ITEM_EVOLUTION_BALL) {
        ApplyEvolutionBall(mon);
    } else if (item == ITEM_DARK_BALL) {
        ApplyDarkBall(mon, profile);
    }
    RecalcPartyPokemonStats(mon);
    // Scaling down can leave the old damage greater than the new HP total.
    u32 hp = GetMonData(mon, MON_DATA_HP, NULL);
    if (!hp || hp > GetMonData(mon, MON_DATA_MAXHP, NULL)) {
        hp = 1;
        SetMonData(mon, MON_DATA_HP, &hp);
    }
}

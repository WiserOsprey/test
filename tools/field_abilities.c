#include "global.h"
#include "pokemon.h"
#include "random.h"
#include "field_player_avatar.h"
#include "constants/abilities.h"
#include "fieldmap.h"
#include "constants/map_types.h"
#include "constants/species.h"
#include "constants/weather.h"
#include "field_abilities.h"

static const u8 sFieldDRIZZLE[] = _("Lead: 10% rain on\nentering an outdoor map.");
static const u8 sFieldSPEED_BOOST[] = _("Lead: walk, run and\ntravel about 10% faster.");
static const u8 sFieldSTURDY[] = _("Field poison cannot\nreduce this mon below 1 HP.");
static const u8 sFieldLIMBER[] = _("Lead: 50% to favor wild\nEVs matching its Nature.");
static const u8 sFieldOBLIVIOUS[] = _("Lead: 2 in 3 chance to\nfavor genderless wild mons.");
static const u8 sFieldCLOUD_NINE[] = _("Lead: 10% clear weather\non entering an outdoor map.");
static const u8 sFieldSHADOW_TAG[] = _("Lead: 50% to repeat an\neligible previous encounter.");
static const u8 sFieldROUGH_SKIN[] = _("Lead: Rock Smash has\n25% higher encounter odds.");
static const u8 sFieldNATURAL_CURE[] = _("Lead: every 128 steps,\n50% to cure one ally.");
static const u8 sFieldSERENE_GRACE[] = _("Gains 1 extra friendship\nwhen walking raises it.");
static const u8 sFieldSWIFT_SWIM[] = _("Lead: Surf about 10%\nfaster.");
static const u8 sFieldHUGE_POWER[] = _("Strength user makes\nboulders slide until blocked.");
static const u8 sFieldWATER_VEIL[] = _("Lead: halves natural\nencounter checks in rain.");
static const u8 sFieldSOUNDPROOF[] = _("Lead: doubles the delay\nbetween ambient cries.");
static const u8 sFieldSAND_STREAM[] = _("Lead: 10% sandstorm on\nentering an outdoor map.");
static const u8 sFieldTRUANT[] = _("Lead: 1 in 256 chance for\na wild mon with POKéRUS.");
static const u8 sFieldPLUS[] = _("Lead: 50% to favor wild\nspecies with MINUS.");
static const u8 sFieldMINUS[] = _("Lead: 50% to favor wild\nspecies with PLUS.");
static const u8 sFieldOVERGROW[] = _("Lead: Sweet Scent uses\nthe long grass battle scene.");
static const u8 sFieldBLAZE[] = _("Lead: Sweet Scent can\nstart cave double battles.");
static const u8 sFieldTORRENT[] = _("Lead: Sweet Scent can\nstart Surf double battles.");
static const u8 sFieldDROUGHT[] = _("Lead: 10% sunlight on\nentering an outdoor map.");
static const u8 sFieldPURE_POWER[] = _("Strength user makes\nboulders slide until blocked.");
static const u8 sFieldSTENCH[] = _("Lead: fewer natural\nwild encounters.");
static const u8 sFieldSAND_VEIL[] = _("Lead: fewer wild\nencounters in sandstorms.");
static const u8 sFieldSTATIC[] = _("Lead: favors Electric\nwild species.");
static const u8 sFieldCOMPOUND_EYES[] = _("Lead: wild mons are more\nlikely to hold items.");
static const u8 sFieldSUCTION_CUPS[] = _("Lead: more fishing bites.");
static const u8 sFieldINTIMIDATE[] = _("Lead: may repel much\nweaker wild Pokémon.");
static const u8 sFieldSYNCHRONIZE[] = _("Lead: wild Pokémon may\nshare its Nature.");
static const u8 sFieldLIGHTNING_ROD[] = _("Lead: more Match Calls.");
static const u8 sFieldILLUMINATE[] = _("Lead: more natural\nwild encounters.");
static const u8 sFieldMAGMA_ARMOR[] = _("Party: eggs hatch faster.");
static const u8 sFieldMAGNET_PULL[] = _("Lead: favors Steel\nwild species.");
static const u8 sFieldPRESSURE[] = _("Lead: wild Pokémon may\nbe a higher level.");
static const u8 sFieldFLAME_BODY[] = _("Party: eggs hatch faster.");
static const u8 sFieldKEEN_EYE[] = _("Lead: may repel much\nweaker wild Pokémon.");
static const u8 sFieldHYPER_CUTTER[] = _("Cut user clears a wider\narea of grass.");
static const u8 sFieldPICKUP[] = _("Party: may find items\nafter a battle.");
static const u8 sFieldHUSTLE[] = _("Lead: wild Pokémon may\nbe a higher level.");
static const u8 sFieldCUTE_CHARM[] = _("Lead: favors the opposite\ngender in wild Pokémon.");
static const u8 sFieldSTICKY_HOLD[] = _("Lead: more fishing bites.");
static const u8 sFieldSWARM[] = _("Lead: ambient cries\nplay more often.");
static const u8 sFieldARENA_TRAP[] = _("Lead: more natural\nwild encounters.");
static const u8 sFieldVITAL_SPIRIT[] = _("Lead: wild Pokémon may\nbe a higher level.");
static const u8 sFieldWHITE_SMOKE[] = _("Lead: fewer natural\nwild encounters.");
static const u8 sFieldDAMP[] = _("Lead: 50% roll to favor\nWATER in mixed land tables.");
static const u8 sFieldINSOMNIA[] = _("Lead: 50% roll to favor\nGHOST in mixed land tables.");
static const u8 sFieldFLASH_FIRE[] = _("Lead: 50% roll to favor\nFIRE in mixed land tables.");
static const u8 sFieldLEVITATE[] = _("Lead: 50% roll to favor\nFLYING in mixed land tables.");
static const u8 sFieldEFFECT_SPORE[] = _("Lead: 50% roll to favor\nGRASS in mixed land tables.");
static const u8 sFieldCLEAR_BODY[] = _("Lead: 50% roll to favor\nNORMAL in mixed land tables.");
static const u8 sFieldPOISON_POINT[] = _("Lead: 50% roll to favor\nPOISON in mixed land tables.");
static const u8 sFieldINNER_FOCUS[] = _("Lead: 50% roll to favor\nPSYCHIC in mixed land tables.");
static const u8 sFieldTHICK_FAT[] = _("Lead: 50% roll to favor\nICE in mixed land tables.");
static const u8 sFieldEARLY_BIRD[] = _("Lead: 50% roll to favor\nBUG in mixed land tables.");
static const u8 sFieldRUN_AWAY[] = _("Lead: 50% roll to favor\nDARK in mixed land tables.");
static const u8 sFieldSHED_SKIN[] = _("Lead: 50% roll to favor\nGROUND in mixed land tables.");
static const u8 sFieldGUTS[] = _("Lead: 50% roll to favor\nFIGHTING in mixed land tables.");
static const u8 sFieldROCK_HEAD[] = _("Lead: 50% roll to favor\nROCK in mixed land tables.");
static const u8 sFieldAIR_LOCK[] = _("Lead: 50% roll to favor\nDRAGON in mixed land tables.");
static const u8 *const sFieldDesc[] = {
    [ABILITY_DRIZZLE] = sFieldDRIZZLE,
    [ABILITY_SPEED_BOOST] = sFieldSPEED_BOOST,
    [ABILITY_STURDY] = sFieldSTURDY,
    [ABILITY_LIMBER] = sFieldLIMBER,
    [ABILITY_OBLIVIOUS] = sFieldOBLIVIOUS,
    [ABILITY_CLOUD_NINE] = sFieldCLOUD_NINE,
    [ABILITY_SHADOW_TAG] = sFieldSHADOW_TAG,
    [ABILITY_ROUGH_SKIN] = sFieldROUGH_SKIN,
    [ABILITY_NATURAL_CURE] = sFieldNATURAL_CURE,
    [ABILITY_SERENE_GRACE] = sFieldSERENE_GRACE,
    [ABILITY_SWIFT_SWIM] = sFieldSWIFT_SWIM,
    [ABILITY_HUGE_POWER] = sFieldHUGE_POWER,
    [ABILITY_WATER_VEIL] = sFieldWATER_VEIL,
    [ABILITY_SOUNDPROOF] = sFieldSOUNDPROOF,
    [ABILITY_SAND_STREAM] = sFieldSAND_STREAM,
    [ABILITY_TRUANT] = sFieldTRUANT,
    [ABILITY_PLUS] = sFieldPLUS,
    [ABILITY_MINUS] = sFieldMINUS,
    [ABILITY_OVERGROW] = sFieldOVERGROW,
    [ABILITY_BLAZE] = sFieldBLAZE,
    [ABILITY_TORRENT] = sFieldTORRENT,
    [ABILITY_DROUGHT] = sFieldDROUGHT,
    [ABILITY_PURE_POWER] = sFieldPURE_POWER,
    [ABILITY_STENCH] = sFieldSTENCH,
    [ABILITY_SAND_VEIL] = sFieldSAND_VEIL,
    [ABILITY_STATIC] = sFieldSTATIC,
    [ABILITY_COMPOUND_EYES] = sFieldCOMPOUND_EYES,
    [ABILITY_SUCTION_CUPS] = sFieldSUCTION_CUPS,
    [ABILITY_INTIMIDATE] = sFieldINTIMIDATE,
    [ABILITY_SYNCHRONIZE] = sFieldSYNCHRONIZE,
    [ABILITY_LIGHTNING_ROD] = sFieldLIGHTNING_ROD,
    [ABILITY_ILLUMINATE] = sFieldILLUMINATE,
    [ABILITY_MAGMA_ARMOR] = sFieldMAGMA_ARMOR,
    [ABILITY_MAGNET_PULL] = sFieldMAGNET_PULL,
    [ABILITY_PRESSURE] = sFieldPRESSURE,
    [ABILITY_FLAME_BODY] = sFieldFLAME_BODY,
    [ABILITY_KEEN_EYE] = sFieldKEEN_EYE,
    [ABILITY_HYPER_CUTTER] = sFieldHYPER_CUTTER,
    [ABILITY_PICKUP] = sFieldPICKUP,
    [ABILITY_HUSTLE] = sFieldHUSTLE,
    [ABILITY_CUTE_CHARM] = sFieldCUTE_CHARM,
    [ABILITY_STICKY_HOLD] = sFieldSTICKY_HOLD,
    [ABILITY_SWARM] = sFieldSWARM,
    [ABILITY_ARENA_TRAP] = sFieldARENA_TRAP,
    [ABILITY_VITAL_SPIRIT] = sFieldVITAL_SPIRIT,
    [ABILITY_WHITE_SMOKE] = sFieldWHITE_SMOKE,
    [ABILITY_DAMP] = sFieldDAMP,
    [ABILITY_INSOMNIA] = sFieldINSOMNIA,
    [ABILITY_FLASH_FIRE] = sFieldFLASH_FIRE,
    [ABILITY_LEVITATE] = sFieldLEVITATE,
    [ABILITY_EFFECT_SPORE] = sFieldEFFECT_SPORE,
    [ABILITY_CLEAR_BODY] = sFieldCLEAR_BODY,
    [ABILITY_POISON_POINT] = sFieldPOISON_POINT,
    [ABILITY_INNER_FOCUS] = sFieldINNER_FOCUS,
    [ABILITY_THICK_FAT] = sFieldTHICK_FAT,
    [ABILITY_EARLY_BIRD] = sFieldEARLY_BIRD,
    [ABILITY_RUN_AWAY] = sFieldRUN_AWAY,
    [ABILITY_SHED_SKIN] = sFieldSHED_SKIN,
    [ABILITY_GUTS] = sFieldGUTS,
    [ABILITY_ROCK_HEAD] = sFieldROCK_HEAD,
    [ABILITY_AIR_LOCK] = sFieldAIR_LOCK,
};
static const u8 sNoField[] = _("No overworld effect.");

const u8 *FieldAbilityDescription(u8 ability)
{
    return ability < ARRAY_COUNT(sFieldDesc) && sFieldDesc[ability] ? sFieldDesc[ability] : sNoField;
}

bool8 FieldAbilityHasEffect(u8 ability)
{
    return FieldAbilityDescription(ability) != sNoField;
}

u8 FieldAbilityLead(void)
{
    u16 species = GetMonData(&gPlayerParty[0], MON_DATA_SPECIES_OR_EGG);
    return species == SPECIES_NONE || species == SPECIES_EGG ? ABILITY_NONE : GetMonAbility(&gPlayerParty[0]);
}

void FieldAbilityWeatherOnEntry(void)
{
    u8 weather;
    if (gMapHeader.mapType != MAP_TYPE_ROUTE && gMapHeader.mapType != MAP_TYPE_TOWN
     && gMapHeader.mapType != MAP_TYPE_CITY && gMapHeader.mapType != MAP_TYPE_OCEAN_ROUTE)
        return;
    switch (FieldAbilityLead())
    {
    case ABILITY_DRIZZLE: weather = WEATHER_RAIN; break;
    case ABILITY_CLOUD_NINE: weather = WEATHER_SUNNY; break;
    case ABILITY_SAND_STREAM: weather = WEATHER_SANDSTORM; break;
    case ABILITY_DROUGHT: weather = WEATHER_DROUGHT; break;
    default: return;
    }
    if (Random() % 10 == 0)
        gSaveBlock1Ptr->weather = weather;
}

void FieldAbilityWalkingTick(void)
{
    u8 i, eligible[PARTY_SIZE], count = 0;
    u32 clear = 0;
    if (FieldAbilityLead() != ABILITY_NATURAL_CURE || Random() % 2)
        return;
    for (i = 0; i < PARTY_SIZE; i++)
    {
        u16 species = GetMonData(&gPlayerParty[i], MON_DATA_SPECIES_OR_EGG);
        if (species != SPECIES_NONE && species != SPECIES_EGG
            && GetMonData(&gPlayerParty[i], MON_DATA_HP) && GetMonData(&gPlayerParty[i], MON_DATA_STATUS))
            eligible[count++] = i;
    }
    if (count)
        SetMonData(&gPlayerParty[eligible[Random() % count]], MON_DATA_STATUS, &clear);
}

bool8 FieldAbilityExtraMovement(void)
{
    static EWRAM_DATA u8 counter = 0;
    u8 ability = FieldAbilityLead();
    if (ability != ABILITY_SPEED_BOOST
        && !(ability == ABILITY_SWIFT_SWIM && TestPlayerAvatarFlags(PLAYER_AVATAR_FLAG_SURFING)))
        return FALSE;
    if (++counter < 11)
        return FALSE;
    counter = 0;
    return TRUE;
}

EWRAM_DATA bool8 gFieldStrengthSlides = FALSE;

u8 FieldAbilityIndicators(u8 *abilities)
{
    u8 i, count = 0;
    u8 leadAbility = FieldAbilityLead();

    if (FieldAbilityHasEffect(leadAbility))
        abilities[count++] = leadAbility;

    for (i = 1; i < PARTY_SIZE; i++)
    {
        u8 ability, j;
        u16 species = GetMonData(&gPlayerParty[i], MON_DATA_SPECIES_OR_EGG);

        if (species == SPECIES_NONE || species == SPECIES_EGG)
            continue;

        ability = GetMonAbility(&gPlayerParty[i]);
        if (ability != ABILITY_STURDY && ability != ABILITY_SERENE_GRACE
         && ability != ABILITY_MAGMA_ARMOR && ability != ABILITY_FLAME_BODY && ability != ABILITY_PICKUP)
            continue;

        for (j = 0; j < count; j++)
        {
            if (abilities[j] == ability)
                break;
        }
        if (j == count)
            abilities[count++] = ability;
    }

    return count;
}
static const u8 sNameDRIZZLE[] = _("Drizzle");
static const u8 sNameSPEED_BOOST[] = _("Speed Boost");
static const u8 sNameSTURDY[] = _("Sturdy");
static const u8 sNameLIMBER[] = _("Limber");
static const u8 sNameOBLIVIOUS[] = _("Oblivious");
static const u8 sNameCLOUD_NINE[] = _("Cloud Nine");
static const u8 sNameSHADOW_TAG[] = _("Shadow Tag");
static const u8 sNameROUGH_SKIN[] = _("Rough Skin");
static const u8 sNameNATURAL_CURE[] = _("Natural Cure");
static const u8 sNameSERENE_GRACE[] = _("Serene Grace");
static const u8 sNameSWIFT_SWIM[] = _("Swift Swim");
static const u8 sNameHUGE_POWER[] = _("Huge Power");
static const u8 sNameWATER_VEIL[] = _("Water Veil");
static const u8 sNameSOUNDPROOF[] = _("Soundproof");
static const u8 sNameSAND_STREAM[] = _("Sand Stream");
static const u8 sNameTRUANT[] = _("Truant");
static const u8 sNamePLUS[] = _("Plus");
static const u8 sNameMINUS[] = _("Minus");
static const u8 sNameOVERGROW[] = _("Overgrow");
static const u8 sNameBLAZE[] = _("Blaze");
static const u8 sNameTORRENT[] = _("Torrent");
static const u8 sNameDROUGHT[] = _("Drought");
static const u8 sNamePURE_POWER[] = _("Pure Power");
static const u8 sNameSTENCH[] = _("Stench");
static const u8 sNameSAND_VEIL[] = _("Sand Veil");
static const u8 sNameSTATIC[] = _("Static");
static const u8 sNameCOMPOUND_EYES[] = _("Compound Eyes");
static const u8 sNameSUCTION_CUPS[] = _("Suction Cups");
static const u8 sNameINTIMIDATE[] = _("Intimidate");
static const u8 sNameSYNCHRONIZE[] = _("Synchronize");
static const u8 sNameLIGHTNING_ROD[] = _("Lightning Rod");
static const u8 sNameILLUMINATE[] = _("Illuminate");
static const u8 sNameMAGMA_ARMOR[] = _("Magma Armor");
static const u8 sNameMAGNET_PULL[] = _("Magnet Pull");
static const u8 sNamePRESSURE[] = _("Pressure");
static const u8 sNameFLAME_BODY[] = _("Flame Body");
static const u8 sNameKEEN_EYE[] = _("Keen Eye");
static const u8 sNameHYPER_CUTTER[] = _("Hyper Cutter");
static const u8 sNamePICKUP[] = _("Pickup");
static const u8 sNameHUSTLE[] = _("Hustle");
static const u8 sNameCUTE_CHARM[] = _("Cute Charm");
static const u8 sNameSTICKY_HOLD[] = _("Sticky Hold");
static const u8 sNameSWARM[] = _("Swarm");
static const u8 sNameARENA_TRAP[] = _("Arena Trap");
static const u8 sNameVITAL_SPIRIT[] = _("Vital Spirit");
static const u8 sNameWHITE_SMOKE[] = _("White Smoke");
static const u8 sNameDAMP[] = _("Damp");
static const u8 sNameINSOMNIA[] = _("Insomnia");
static const u8 sNameFLASH_FIRE[] = _("Flash Fire");
static const u8 sNameLEVITATE[] = _("Levitate");
static const u8 sNameEFFECT_SPORE[] = _("Effect Spore");
static const u8 sNameCLEAR_BODY[] = _("Clear Body");
static const u8 sNamePOISON_POINT[] = _("Poison Point");
static const u8 sNameINNER_FOCUS[] = _("Inner Focus");
static const u8 sNameTHICK_FAT[] = _("Thick Fat");
static const u8 sNameEARLY_BIRD[] = _("Early Bird");
static const u8 sNameRUN_AWAY[] = _("Run Away");
static const u8 sNameSHED_SKIN[] = _("Shed Skin");
static const u8 sNameGUTS[] = _("Guts");
static const u8 sNameROCK_HEAD[] = _("Rock Head");
static const u8 sNameAIR_LOCK[] = _("Air Lock");
static const u8 *const sFieldNames[] = {
    [ABILITY_DRIZZLE] = sNameDRIZZLE,
    [ABILITY_SPEED_BOOST] = sNameSPEED_BOOST,
    [ABILITY_STURDY] = sNameSTURDY,
    [ABILITY_LIMBER] = sNameLIMBER,
    [ABILITY_OBLIVIOUS] = sNameOBLIVIOUS,
    [ABILITY_CLOUD_NINE] = sNameCLOUD_NINE,
    [ABILITY_SHADOW_TAG] = sNameSHADOW_TAG,
    [ABILITY_ROUGH_SKIN] = sNameROUGH_SKIN,
    [ABILITY_NATURAL_CURE] = sNameNATURAL_CURE,
    [ABILITY_SERENE_GRACE] = sNameSERENE_GRACE,
    [ABILITY_SWIFT_SWIM] = sNameSWIFT_SWIM,
    [ABILITY_HUGE_POWER] = sNameHUGE_POWER,
    [ABILITY_WATER_VEIL] = sNameWATER_VEIL,
    [ABILITY_SOUNDPROOF] = sNameSOUNDPROOF,
    [ABILITY_SAND_STREAM] = sNameSAND_STREAM,
    [ABILITY_TRUANT] = sNameTRUANT,
    [ABILITY_PLUS] = sNamePLUS,
    [ABILITY_MINUS] = sNameMINUS,
    [ABILITY_OVERGROW] = sNameOVERGROW,
    [ABILITY_BLAZE] = sNameBLAZE,
    [ABILITY_TORRENT] = sNameTORRENT,
    [ABILITY_DROUGHT] = sNameDROUGHT,
    [ABILITY_PURE_POWER] = sNamePURE_POWER,
    [ABILITY_STENCH] = sNameSTENCH,
    [ABILITY_SAND_VEIL] = sNameSAND_VEIL,
    [ABILITY_STATIC] = sNameSTATIC,
    [ABILITY_COMPOUND_EYES] = sNameCOMPOUND_EYES,
    [ABILITY_SUCTION_CUPS] = sNameSUCTION_CUPS,
    [ABILITY_INTIMIDATE] = sNameINTIMIDATE,
    [ABILITY_SYNCHRONIZE] = sNameSYNCHRONIZE,
    [ABILITY_LIGHTNING_ROD] = sNameLIGHTNING_ROD,
    [ABILITY_ILLUMINATE] = sNameILLUMINATE,
    [ABILITY_MAGMA_ARMOR] = sNameMAGMA_ARMOR,
    [ABILITY_MAGNET_PULL] = sNameMAGNET_PULL,
    [ABILITY_PRESSURE] = sNamePRESSURE,
    [ABILITY_FLAME_BODY] = sNameFLAME_BODY,
    [ABILITY_KEEN_EYE] = sNameKEEN_EYE,
    [ABILITY_HYPER_CUTTER] = sNameHYPER_CUTTER,
    [ABILITY_PICKUP] = sNamePICKUP,
    [ABILITY_HUSTLE] = sNameHUSTLE,
    [ABILITY_CUTE_CHARM] = sNameCUTE_CHARM,
    [ABILITY_STICKY_HOLD] = sNameSTICKY_HOLD,
    [ABILITY_SWARM] = sNameSWARM,
    [ABILITY_ARENA_TRAP] = sNameARENA_TRAP,
    [ABILITY_VITAL_SPIRIT] = sNameVITAL_SPIRIT,
    [ABILITY_WHITE_SMOKE] = sNameWHITE_SMOKE,
    [ABILITY_DAMP] = sNameDAMP,
    [ABILITY_INSOMNIA] = sNameINSOMNIA,
    [ABILITY_FLASH_FIRE] = sNameFLASH_FIRE,
    [ABILITY_LEVITATE] = sNameLEVITATE,
    [ABILITY_EFFECT_SPORE] = sNameEFFECT_SPORE,
    [ABILITY_CLEAR_BODY] = sNameCLEAR_BODY,
    [ABILITY_POISON_POINT] = sNamePOISON_POINT,
    [ABILITY_INNER_FOCUS] = sNameINNER_FOCUS,
    [ABILITY_THICK_FAT] = sNameTHICK_FAT,
    [ABILITY_EARLY_BIRD] = sNameEARLY_BIRD,
    [ABILITY_RUN_AWAY] = sNameRUN_AWAY,
    [ABILITY_SHED_SKIN] = sNameSHED_SKIN,
    [ABILITY_GUTS] = sNameGUTS,
    [ABILITY_ROCK_HEAD] = sNameROCK_HEAD,
    [ABILITY_AIR_LOCK] = sNameAIR_LOCK,
};
const u8 *FieldAbilityName(u8 ability)
{
    static const u8 none[] = _("None");
    return FieldAbilityHasEffect(ability) ? sFieldNames[ability] : none;
}

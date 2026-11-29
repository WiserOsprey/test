
static bool8 FieldSpeciesHasAbility(u16 species, u8 ability)
{
    return gSpeciesInfo[species].abilities[0] == ability || gSpeciesInfo[species].abilities[1] == ability;
}

static u8 FieldNatureEV(u16 species, u8 nature)
{
    u8 stat = nature / 5;
    if (stat == nature % 5)
        return 0;
    switch (stat)
    {
    case 0: return gSpeciesInfo[species].evYield_Attack;
    case 1: return gSpeciesInfo[species].evYield_Defense;
    case 2: return gSpeciesInfo[species].evYield_Speed;
    case 3: return gSpeciesInfo[species].evYield_SpAttack;
    case 4: return gSpeciesInfo[species].evYield_SpDefense;
    }
    return 0;
}

static EWRAM_DATA const struct WildPokemonInfo *sLastFieldLandTable = NULL;
static EWRAM_DATA u16 sLastFieldLandSpecies = SPECIES_NONE;

static bool8 PickFieldEncounter(const struct WildPokemonInfo *info, u8 *monIndex)
{
    u8 ability = FieldAbilityLead();
    u8 i, count = 0, type = TYPE_NONE;
    u8 eligible[NUM_LAND_MONS_ENCOUNTER_SLOTS];
    u8 nature = 0;
    switch (ability)
    {
    case ABILITY_DAMP: type = TYPE_WATER; break;
    case ABILITY_INSOMNIA: type = TYPE_GHOST; break;
    case ABILITY_FLASH_FIRE: type = TYPE_FIRE; break;
    case ABILITY_LEVITATE: type = TYPE_FLYING; break;
    case ABILITY_EFFECT_SPORE: type = TYPE_GRASS; break;
    case ABILITY_CLEAR_BODY: type = TYPE_NORMAL; break;
    case ABILITY_POISON_POINT: type = TYPE_POISON; break;
    case ABILITY_INNER_FOCUS: type = TYPE_PSYCHIC; break;
    case ABILITY_THICK_FAT: type = TYPE_ICE; break;
    case ABILITY_EARLY_BIRD: type = TYPE_BUG; break;
    case ABILITY_RUN_AWAY: type = TYPE_DARK; break;
    case ABILITY_SHED_SKIN: type = TYPE_GROUND; break;
    case ABILITY_GUTS: type = TYPE_FIGHTING; break;
    case ABILITY_ROCK_HEAD: type = TYPE_ROCK; break;
    case ABILITY_AIR_LOCK: type = TYPE_DRAGON; break;
    case ABILITY_LIMBER:
        nature = GetNature(&gPlayerParty[0]);
        break;
    case ABILITY_PLUS:
    case ABILITY_MINUS:
    case ABILITY_OBLIVIOUS:
        break;
    case ABILITY_SHADOW_TAG:
        if (sLastFieldLandTable != info)
            return FALSE;
        break;
    default:
        return FALSE;
    }
    for (i = 0; i < NUM_LAND_MONS_ENCOUNTER_SLOTS; i++)
    {
        u16 species = info->wildPokemon[i].species;
        bool8 match;
        if (type != TYPE_NONE)
            match = gSpeciesInfo[species].types[0] == type || gSpeciesInfo[species].types[1] == type;
        else if (ability == ABILITY_LIMBER)
            match = FieldNatureEV(species, nature) != 0;
        else if (ability == ABILITY_OBLIVIOUS)
            match = gSpeciesInfo[species].genderRatio == MON_GENDERLESS;
        else if (ability == ABILITY_SHADOW_TAG)
            match = species == sLastFieldLandSpecies;
        else
            match = FieldSpeciesHasAbility(species, ability == ABILITY_PLUS ? ABILITY_MINUS : ABILITY_PLUS);
        if (match)
            eligible[count++] = i;
    }
    if (!count || count == NUM_LAND_MONS_ENCOUNTER_SLOTS)
        return FALSE;
    if (ability == ABILITY_OBLIVIOUS ? Random() % 3 == 0 : Random() % 2 != 0)
        return FALSE;
    *monIndex = eligible[Random() % count];
    return TRUE;
}

static void StartFieldAbilityScentBattle(const struct WildPokemonInfo *info, bool8 water)
{
    u8 ability = FieldAbilityLead();
    bool8 doubleBattle = !GetSafariZoneFlag()
        && ((water && ability == ABILITY_TORRENT)
         || (!water && ability == ABILITY_BLAZE && gMapHeader.mapType == MAP_TYPE_UNDERGROUND));
    if (doubleBattle)
    {
        u8 i, count = 0;
        for (i = 0; i < PARTY_SIZE; i++)
            if (GetMonData(&gPlayerParty[i], MON_DATA_HP)
                && !GetMonData(&gPlayerParty[i], MON_DATA_SANITY_IS_EGG))
                count++;
        doubleBattle = count >= 2;
    }
    if (doubleBattle)
    {
        u8 slot = water ? ChooseWildMonIndex_WaterRock() : ChooseWildMonIndex_Land();
        CreateMonWithNature(&gEnemyParty[1], info->wildPokemon[slot].species,
                           ChooseWildMonLevel(&info->wildPokemon[slot]), USE_RANDOM_IVS, PickWildMonNature());
    }
    BattleSetup_StartFieldAbilityWildBattle(doubleBattle, !water && ability == ABILITY_OVERGROW);
}

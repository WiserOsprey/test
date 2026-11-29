#!/usr/bin/env python3
"""Install the independent Emerald field-ability patch."""
from pathlib import Path
import sys

root = Path(sys.argv[1])
tools = Path(__file__).parent

def once(text, old, new):
    if text.count(old) != 1:
        raise SystemExit(f"Expected a unique source match for {old[:100]!r}")
    return text.replace(old, new, 1)

def edit(name, replacements, headers=""):
    path = root / "src" / (name + ".c")
    text = path.read_text(encoding="utf-8")
    text = once(text, '#include "global.h"\n', '#include "global.h"\n#include "field_abilities.h"\n' + headers)
    for old, new in replacements:
        text = once(text, old, new)
    path.write_text(text, encoding="utf-8")

(root / "src/field_abilities.c").write_bytes((tools / "field_abilities.c").read_bytes())
(root / "include/field_abilities.h").write_bytes((tools / "field_abilities.h").read_bytes())

wild = (tools / "field_ability_encounters.inc").read_text(encoding="utf-8")
edit("wild_encounter", [
    ("static bool8 TryGenerateWildMon(const struct WildPokemonInfo *wildMonInfo, u8 area, u8 flags)\n{",
     wild + "\nstatic bool8 TryGenerateWildMon(const struct WildPokemonInfo *wildMonInfo, u8 area, u8 flags)\n{"),
    ("    case WILD_AREA_LAND:\n        if (TRY_GET_ABILITY_INFLUENCED",
     "    case WILD_AREA_LAND:\n        if (PickFieldEncounter(wildMonInfo, &wildMonIndex))\n            break;\n        if (TRY_GET_ABILITY_INFLUENCED"),
    ("    CreateWildMon(wildMonInfo->wildPokemon[wildMonIndex].species, level);\n    return TRUE;",
     """    CreateWildMon(wildMonInfo->wildPokemon[wildMonIndex].species, level);
    sLastFieldLandTable = area == WILD_AREA_LAND ? wildMonInfo : NULL;
    sLastFieldLandSpecies = wildMonInfo->wildPokemon[wildMonIndex].species;
    return TRUE;"""),
    ("    CreateMonWithNature(&gEnemyParty[0], species, level, USE_RANDOM_IVS, PickWildMonNature());",
     """    CreateMonWithNature(&gEnemyParty[0], species, level, USE_RANDOM_IVS, PickWildMonNature());
    if (FieldAbilityLead() == ABILITY_TRUANT && Random() % 256 == 0)
    {
        u8 pokerus = 0x11;
        SetMonData(&gEnemyParty[0], MON_DATA_POKERUS, &pokerus);
    }"""),
    ("        else if (ability == ABILITY_SAND_VEIL &&", """        else if (ability == ABILITY_WATER_VEIL
              && (gSaveBlock1Ptr->weather == WEATHER_RAIN || gSaveBlock1Ptr->weather == WEATHER_RAIN_THUNDERSTORM
               || gSaveBlock1Ptr->weather == WEATHER_DOWNPOUR))
            encounterRate /= 2;
        else if (ability == ABILITY_SAND_VEIL &&"""),
    ("WildEncounterCheck(wildPokemonInfo->encounterRate, TRUE)",
     "WildEncounterCheck(wildPokemonInfo->encounterRate * (FieldAbilityLead() == ABILITY_ROUGH_SKIN ? 5 : 4) / 4, TRUE)"),
    ("TryGenerateWildMon(gWildMonHeaders[headerId].landMonsInfo, WILD_AREA_LAND, 0);\n\n            BattleSetup_StartWildBattle();",
     "TryGenerateWildMon(gWildMonHeaders[headerId].landMonsInfo, WILD_AREA_LAND, 0);\n\n            StartFieldAbilityScentBattle(gWildMonHeaders[headerId].landMonsInfo, FALSE);"),
    ("TryGenerateWildMon(gWildMonHeaders[headerId].waterMonsInfo, WILD_AREA_WATER, 0);\n            BattleSetup_StartWildBattle();",
     "TryGenerateWildMon(gWildMonHeaders[headerId].waterMonsInfo, WILD_AREA_WATER, 0);\n            StartFieldAbilityScentBattle(gWildMonHeaders[headerId].waterMonsInfo, TRUE);"),
], '#include "constants/map_types.h"\n')
edit("battle_setup", [
    ("static void DoStandardWildBattle(void);", "static void DoStandardWildBattle(bool8 doubleBattle);\nstatic EWRAM_DATA bool8 sFieldLongGrass = FALSE;"),
    ("        DoStandardWildBattle();", "        DoStandardWildBattle(FALSE);"),
    ("static void DoStandardWildBattle(void)\n{", """void BattleSetup_StartFieldAbilityWildBattle(bool8 doubleBattle, bool8 longGrass)
{
    if (GetSafariZoneFlag())
    {
        BattleSetup_StartWildBattle();
        return;
    }
    sFieldLongGrass = longGrass;
    DoStandardWildBattle(doubleBattle);
}

static void DoStandardWildBattle(bool8 doubleBattle)
{"""),
    ("    gMain.savedCallback = CB2_EndWildBattle;\n    gBattleTypeFlags = 0;\n    if (CurrentBattlePyramidLocation()",
     "    gMain.savedCallback = CB2_EndWildBattle;\n    gBattleTypeFlags = doubleBattle ? BATTLE_TYPE_DOUBLE : 0;\n    if (CurrentBattlePyramidLocation()"),
    ("    if (MetatileBehavior_IsTallGrass(tileBehavior))\n        return BATTLE_ENVIRONMENT_GRASS;",
     "    if (MetatileBehavior_IsTallGrass(tileBehavior))\n        return sFieldLongGrass ? BATTLE_ENVIRONMENT_LONG_GRASS : BATTLE_ENVIRONMENT_GRASS;"),
    ("static void CB2_EndWildBattle(void)\n{", "static void CB2_EndWildBattle(void)\n{\n    sFieldLongGrass = FALSE;"),
])
edit("field_poison", [
    ("            if (hp == 0 || --hp == 0)", """            if (hp == 1 && GetMonAbility(pokemon) == ABILITY_STURDY)
            {
                pokemon++;
                continue;
            }
            if (hp == 0 || --hp == 0)"""),
], '#include "constants/abilities.h"\n')
edit("field_control_avatar", [
    ("            AdjustFriendship(mon, FRIENDSHIP_EVENT_WALKING);\n            mon++;",
     """            u8 old = GetMonData(mon, MON_DATA_FRIENDSHIP);
            u8 now;
            AdjustFriendship(mon, FRIENDSHIP_EVENT_WALKING);
            now = GetMonData(mon, MON_DATA_FRIENDSHIP);
            if (now > old && now < 255 && GetMonAbility(mon) == ABILITY_SERENE_GRACE)
            {
                now++;
                SetMonData(mon, MON_DATA_FRIENDSHIP, &now);
            }
            mon++;"""),
    ("            mon++;\n        }\n    }\n}\n\nvoid ClearPoisonStepCounter", "            mon++;\n        }\n        FieldAbilityWalkingTick();\n    }\n}\n\nvoid ClearPoisonStepCounter"),
], '#include "constants/abilities.h"\n')
edit("event_object_movement", [
    ("    if (NpcTakeStep(sprite))\n    {\n        ShiftStillObjectEventCoords",
     """    bool8 done = NpcTakeStep(sprite);
    if (!done && objectEvent->isPlayer && !gPlayerAvatar.preventStep && FieldAbilityExtraMovement())
        done = NpcTakeStep(sprite);
    if (done)
    {
        ShiftStillObjectEventCoords"""),
])
edit("overworld", [
    ("    SetSavedWeatherFromCurrMapHeader();\n    ChooseAmbientCrySpecies();\n    SetDefaultFlashLevel();",
     "    SetSavedWeatherFromCurrMapHeader();\n    FieldAbilityWeatherOnEntry();\n    ChooseAmbientCrySpecies();\n    SetDefaultFlashLevel();"),
    ("    SetSavedWeatherFromCurrMapHeader();\n    ChooseAmbientCrySpecies();\n    if (isOutdoors)",
     "    SetSavedWeatherFromCurrMapHeader();\n    FieldAbilityWeatherOnEntry();\n    ChooseAmbientCrySpecies();\n    if (isOutdoors)"),
    ("        *delayCounter = (Random() % 2400) + 1200;",
     "        *delayCounter = (Random() % 2400) + 1200;\n        if (FieldAbilityLead() == ABILITY_SOUNDPROOF)\n            *delayCounter *= 2;"),
    ("        *delayCounter = ((Random() % 1200) + 1200) / divBy;",
     "        *delayCounter = ((Random() % 1200) + 1200) / divBy;\n        if (FieldAbilityLead() == ABILITY_SOUNDPROOF)\n            *delayCounter *= 2;"),
])

edit("pokemon_summary_screen", [
    ("static void PrintMonAbilityDescription(void);", "static void PrintMonAbilityDescription(void);\nstatic u8 AddWindowFromTemplateList(const struct WindowTemplate *template, u8 templateId);\nstatic EWRAM_DATA bool8 sShowFieldAbility = FALSE;"),
    ("    sMonSummaryScreen = AllocZeroed(sizeof(*sMonSummaryScreen));\n    sMonSummaryScreen->mode = mode;", "    sShowFieldAbility = FALSE;\n    sMonSummaryScreen = AllocZeroed(sizeof(*sMonSummaryScreen));\n    sMonSummaryScreen->mode = mode;"),
    ("static void Task_HandleInput(u8 taskId)\n{\n    if (MenuHelpers_ShouldWaitForLinkRecv() != TRUE && !gPaletteFade.active)\n    {\n        if (JOY_NEW(DPAD_UP))",
     """static void Task_HandleInput(u8 taskId)
{
    if (MenuHelpers_ShouldWaitForLinkRecv() != TRUE && !gPaletteFade.active)
    {
        if (JOY_NEW(SELECT_BUTTON) && sMonSummaryScreen->currPageIndex == PSS_PAGE_INFO
         && !sMonSummaryScreen->summary.isEgg)
        {
            sShowFieldAbility = !sShowFieldAbility;
            PrintMonAbilityDescription();
            CopyWindowToVram(AddWindowFromTemplateList(sPageInfoTemplate, PSS_DATA_WINDOW_INFO_ABILITY), COPYWIN_GFX);
            PlaySE(SE_SELECT);
        }
        else if (JOY_NEW(DPAD_UP))"""),
    ("    PrintTextOnWindow(AddWindowFromTemplateList(sPageInfoTemplate, PSS_DATA_WINDOW_INFO_ABILITY), gAbilityDescriptionPointers[ability], 0, 17, 0, 0);",
     """    u8 window = AddWindowFromTemplateList(sPageInfoTemplate, PSS_DATA_WINDOW_INFO_ABILITY);
    static const u8 battleHint[] = _("SELECT: Field");
    static const u8 fieldHint[] = _("FIELD");
    const u8 colors[3] = {0, 1, 2};
    FillWindowPixelRect(window, PIXEL_FILL(0), 0, 0, 144, 32);
    PrintTextOnWindow(window, gAbilityNames[ability], 0, 0, 0, 1);
    AddTextPrinterParameterized4(window, FONT_SMALL, 85, 1, 0, 0, colors, 0, sShowFieldAbility ? fieldHint : battleHint);
    AddTextPrinterParameterized4(window, FONT_SMALL, 0, 12, 0, 0, colors, 0,
        sShowFieldAbility ? FieldAbilityDescription(ability) : gAbilityDescriptionPointers[ability]);"""),
])
edit("menu", [
    ("static EWRAM_DATA u8 sStartMenuWindowId = 0;", "static EWRAM_DATA u8 sStartMenuWindowId = 0;\nstatic EWRAM_DATA u8 sFieldAbilityWindow = WINDOW_NONE;"),
    ("    sStartMenuWindowId = WINDOW_NONE;\n    sMapNamePopupWindowId", "    sStartMenuWindowId = WINDOW_NONE;\n    sFieldAbilityWindow = WINDOW_NONE;\n    sMapNamePopupWindowId"),
    ("    return sStartMenuWindowId;\n}\n\nu8 GetStartMenuWindowId", """    if (sFieldAbilityWindow == WINDOW_NONE)
    {
        static const u8 label[] = _("FIELD ABILITIES");
        u8 abilities[PARTY_SIZE];
        u8 rows = FieldAbilityIndicators(abilities);
        u8 i;

        if (rows == 0)
            abilities[rows++] = ABILITY_NONE;

        // Keep the tallest list clear of the overworld frame graphics at 0x200 and 0x214.
        sFieldAbilityWindow = AddWindowParameterized(0, 10, 1, 10, (18 + rows * 11) / 8, 15, 0x240);
        if (sFieldAbilityWindow != WINDOW_NONE)
        {
            DrawStdWindowFrame(sFieldAbilityWindow, FALSE);
            AddTextPrinterParameterized(sFieldAbilityWindow, FONT_SMALL, label, 3, 0, TEXT_SKIP_DRAW, NULL);
            for (i = 0; i < rows; i++)
            {
                AddTextPrinterParameterized(sFieldAbilityWindow, FONT_SMALL, FieldAbilityName(abilities[i]),
                                            3, (i + 1) * 11, TEXT_SKIP_DRAW, NULL);
            }
            CopyWindowToVram(sFieldAbilityWindow, COPYWIN_FULL);
        }
    }
    return sStartMenuWindowId;
}

u8 GetStartMenuWindowId"""),
    ("void RemoveStartMenuWindow(void)\n{", """void RemoveStartMenuWindow(void)
{
    if (sFieldAbilityWindow != WINDOW_NONE)
    {
        ClearStdWindowAndFrame(sFieldAbilityWindow, TRUE);
        RemoveWindow(sFieldAbilityWindow);
        sFieldAbilityWindow = WINDOW_NONE;
    }"""),
], '#include "pokemon.h"\n#include "constants/abilities.h"\n')
edit("fldeff_strength", [
    ("    u8 taskId = CreateFieldMoveTask();",
     """    u8 taskId = CreateFieldMoveTask();
    u8 ability = GetMonAbility(&gPlayerParty[gFieldEffectArguments[0]]);
    gFieldStrengthSlides = ability == ABILITY_HUGE_POWER || ability == ABILITY_PURE_POWER;"""),
], '#include "pokemon.h"\n#include "constants/abilities.h"\n')
edit("field_player_avatar", [
    ("        ObjectEventClearHeldMovementIfFinished(boulder);\n        gPlayerAvatar.preventStep = FALSE;",
     """        ObjectEventClearHeldMovementIfFinished(boulder);
        if (gFieldStrengthSlides)
        {
            s16 x = boulder->currentCoords.x, y = boulder->currentCoords.y;
            MoveCoords(task->tDirection, &x, &y);
            if (GetCollisionAtCoords(boulder, x, y, task->tDirection) == COLLISION_NONE
             && !MetatileBehavior_IsNonAnimDoor(MapGridGetMetatileBehaviorAt(x, y)))
            {
                task->tState--;
                return TRUE;
            }
        }
        gPlayerAvatar.preventStep = FALSE;"""),
])

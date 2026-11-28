/* Optional single-battle timeline. Normal turns never call the scheduler. */
enum { RW_FRONT, RW_UNDER, RW_AIR, RW_BEHIND, RW_KEEP };
enum { RW_ATTACK, RW_DEFEND, RW_DODGE, RW_TAKE_HIT };
enum { RW_FAST_LIMIT = 25, RW_SPEED_UNAVAILABLE = 0xFF };

struct ReedwakeTimeline
{
    u8 queue[2][9], aim[9], targetAim[9], count[2], next[2], boost[2], party[2];
    u16 clock[2], now;
    s16 reactionX, reactionY;
    u8 animationFrame, animationSprite, animationKind, animationBattler, animationPosition;
    u8 closingAction, staggered;
    u8 menuFrame, menuCursor, menuPage;
    bool8 menuVisible;
    u8 positionBonus, moveDestination, attackAim, foeAim, faintMessageDelay;
    bool8 positionDamage, positionMessage;
    u8 requested, active, started, prompt, incoming, percent, guardRecoil, dug[2], fly[2];
};
static EWRAM_DATA struct ReedwakeTimeline sTimeline = {0};
struct ReedwakePositions
{
    u8 position[2], party[2], shownPosition[2], rearMask, positionAnimBattler;
    bool8 tracked, positionAnimRunning, changedPose[2], poseInvisible[2];
    s16 poseX[2], poseY[2];
};
static EWRAM_DATA struct ReedwakePositions sPositions = {0};
static EWRAM_DATA u8 sReedwakeMessage[128] = {0};
static EWRAM_DATA bool8 sReedwakeTinted = FALSE;
static EWRAM_DATA u16 sReedwakeSavedBackground = 0;
static const u16 sReedwakeGrey = RGB(27, 27, 27);
static const u8 sTimelineYour[] = _("Your ");
static const u8 sTimelineFoe[] = _("Foe ");
static const u8 sTimelineLine[] = _("\n");
static const u8 sTimelineClash[] = _(" clashed!");
static const u8 sTimelineGuard[] = _(" guarded!");
static const u8 sTimelineDodge[] = _(" dodged!");
static const u8 *const sTimelineReactionText[] = {sTimelineClash, sTimelineGuard, sTimelineDodge};
static const u8 sTimelinePrompt[] = _("\nIncoming!");
static const u8 sTimelineWeak[] = _(" hits harder!");
static const u8 sTimelineStopped[] = _(" was blocked!");
static const u8 sTimelineDig[] = _("Burrowed underground!");
static const u8 sTimelineFly[] = _("Rose into the air!");
static const u8 sTimelineStrong[] = _(" was overpowered!");
static const u8 sTimelineStagger[] = _("queue was staggered!");

void ReedwakeSetTextboxTint(bool8 tinted)
{
    /* The battle message window uses BG palette 0, color 15 as its paper. */
    if (tinted == sReedwakeTinted)
        return;
    if (tinted)
        sReedwakeSavedBackground = gPlttBufferUnfaded[15];
    LoadPalette(tinted ? &sReedwakeGrey : &sReedwakeSavedBackground, 15, sizeof(u16));
    sReedwakeTinted = tinted;
}

static const u8 sReactionClash[] = _("CLASH");
static const u8 sReactionGuard[] = _("GUARD");
static const u8 sReactionDodge[] = _("DODGE");
static const u8 sReactionTakeHit[] = _("TAKE HIT");
static const u8 sReactionFront[] = _("FRONT");
static const u8 sReactionAir[] = _("AIR");
static const u8 sReactionUnder[] = _("UNDER");
static const u8 sReactionBehind[] = _("BEHIND");
static const u8 sReactionPosition[] = _("Dodge where?");
static const u8 *const sReactionOptions[2][4] = {
    {sReactionClash, sReactionGuard, sReactionDodge, sReactionTakeHit},
    {sReactionFront, sReactionAir, sReactionUnder, sReactionBehind},
};
static const u8 sReactionPositions[] = {RW_FRONT, RW_AIR, RW_UNDER, RW_BEHIND};
static const u8 sReactionSlide[] = {22, 16, 11, 7, 4, 2, 0};

static void ReedwakeDrawReactionMenu(void)
{
    u8 i;
    for (i = 0; i < 4; i++)
        BattlePutTextOnWindow(sReactionOptions[sTimeline.menuPage][i], B_WIN_MOVE_NAME_1 + i);
    ReedwakeReactionCursor(sTimeline.menuCursor);
    BattlePutTextOnWindow(sTimeline.menuPage ? sReactionPosition : sReedwakeMessage, B_WIN_SWITCH_PROMPT);
}

static void ReedwakeOpenReactionMenu(u16 move)
{
    sTimeline.menuFrame = 0;
    sTimeline.menuCursor = 0;
    sTimeline.menuPage = 0;
    sTimeline.menuVisible = TRUE;
    StringCopy(StringCopy(sReedwakeMessage, gMoveNames[move]), sTimelinePrompt);
    gBattle_BG0_Y = 320 - sReactionSlide[0];
    PlaySE(SE_SELECT);
    ReedwakeDrawReactionMenu();
}

static void ReedwakeCloseReactionMenu(void)
{
    if (!sTimeline.menuVisible)
        return;
    gBattle_BG0_Y = 0;
    sTimeline.menuVisible = FALSE;
}

static void ReedwakeStartReactionAnimation(u8 battler, u8 kind)
{
    u8 spriteId = gBattlerSpriteIds[battler];
    if (spriteId >= MAX_SPRITES || !gSprites[spriteId].inUse)
        return;
    sTimeline.animationSprite = spriteId;
    sTimeline.animationKind = kind;
    sTimeline.animationBattler = battler;
    sTimeline.animationPosition = sPositions.position[battler];
    sTimeline.reactionX = gSprites[spriteId].x2;
    sTimeline.reactionY = gSprites[spriteId].y2;
    sTimeline.animationFrame = 1;
}

static bool8 ReedwakeAnimateReaction(void)
{
    struct Sprite *sprite;
    s16 distance, direction, x = 0, y = 0;
    u8 frame = sTimeline.animationFrame;
    if (!frame)
        return FALSE;
    sprite = &gSprites[sTimeline.animationSprite];
    if (!sprite->inUse)
    {
        sTimeline.animationFrame = 0;
        return FALSE;
    }
    if (frame == 17)
    {
        sprite->x2 = sTimeline.reactionX;
        sprite->y2 = sTimeline.reactionY;
        sTimeline.animationFrame = 0;
        return FALSE;
    }
    distance = frame <= 8 ? frame : 17 - frame;
    direction = sTimeline.animationBattler == 0 ? 1 : -1;
    if (sTimeline.animationKind == RW_ATTACK)
    {
        x = distance * 2 * direction;
        y = -(distance / 2);
    }
    else if (sTimeline.animationKind == RW_DEFEND)
    {
        x = (frame % 4 < 2 ? 1 : -1) * direction;
        y = distance / 2;
    }
    else
    {
        x = -distance * 2 * direction;
        y = sTimeline.animationPosition == RW_UNDER ? distance : -distance;
    }
    sprite->x2 = sTimeline.reactionX + x;
    sprite->y2 = sTimeline.reactionY + y;
    sTimeline.animationFrame++;
    return TRUE;
}

static const u8 *ReedwakeSideText(u8 battler)
{
    return battler == 0 ? sTimelineYour : sTimelineFoe;
}

static void ReedwakePrintReaction(u8 incoming, u8 reaction, u16 move, const u8 *outcome, u8 staggered)
{
    u8 defender = incoming ^ 1;
    u8 *text = StringCopy(sReedwakeMessage, ReedwakeSideText(defender));
    text = StringCopy_Nickname(text, gBattleMons[defender].nickname);
    text = StringCopy(text, sTimelineReactionText[reaction]);
    text = StringCopy(text, sTimelineLine);
    if (staggered < 2)
        StringCopy(StringCopy(text, ReedwakeSideText(staggered)), sTimelineStagger);
    else
        StringCopy(StringCopy(StringCopy(text, ReedwakeSideText(incoming)), gMoveNames[move]), outcome);
    BattlePutTextOnWindow(sReedwakeMessage, B_WIN_MSG);
}

static struct Sprite *ReedwakePositionSprite(u8 battler)
{
    u8 sprite = gBattlerSpriteIds[battler];
    if (sprite >= MAX_SPRITES || !gSprites[sprite].inUse
        || gBattlerPartyIndexes[battler] != sPositions.party[battler] || !gBattleMons[battler].hp)
        return NULL;
    return &gSprites[sprite];
}

static void ReedwakeRestorePose(u8 battler)
{
    struct Sprite *sprite = ReedwakePositionSprite(battler);
    if (sprite != NULL && sPositions.changedPose[battler])
    {
        sprite->x2 = sPositions.poseX[battler];
        sprite->y2 = sPositions.poseY[battler];
        sprite->invisible = sPositions.poseInvisible[battler];
        CopyAllBattleSpritesInvisibilities();
    }
    sPositions.changedPose[battler] = FALSE;
}

static void ReedwakeRestorePositions(void)
{
    u8 battler;
    if (!sPositions.tracked)
        return;
    for (battler = 0; battler < 2; battler++)
    {
        ReedwakeRestorePose(battler);
        if ((sPositions.rearMask & (1 << battler)) && ReedwakePositionSprite(battler) != NULL)
            ReedwakeSetFacing(battler, FALSE);
    }
}

/* A switch resets both battlers to Front. */
static void ReedwakeSyncPositionOwners(void)
{
    u8 battler;
    if (!sPositions.tracked || sPositions.party[0] != gBattlerPartyIndexes[0]
                            || sPositions.party[1] != gBattlerPartyIndexes[1])
        sPositions.position[0] = sPositions.position[1] = RW_FRONT;
    for (battler = 0; battler < 2; battler++)
    {
        if (!sPositions.tracked || sPositions.party[battler] != gBattlerPartyIndexes[battler])
        {
            sPositions.party[battler] = gBattlerPartyIndexes[battler];
            sPositions.shownPosition[battler] = RW_FRONT;
            sPositions.changedPose[battler] = FALSE;
            sPositions.rearMask &= ~(1 << battler);
        }
    }
    sPositions.tracked = TRUE;
}

/* Let the regular battle controllers run the original takeoff/burrow setup. */
static bool8 ReedwakeUpdatePositions(void)
{
    struct Sprite *sprite;
    u8 battler, position;
    bool8 reverse;
    u16 move;

    if (!sPositions.tracked || (sTimeline.started && gCurrentActionFuncId != B_ACTION_USE_MOVE))
        return FALSE;
    if (gBattleControllerExecFlags)
        return sPositions.positionAnimRunning;
    if (sPositions.positionAnimRunning)
    {
        battler = sPositions.positionAnimBattler;
        sprite = ReedwakePositionSprite(battler);
        if (sprite != NULL)
        {
            sprite->invisible = TRUE;
            sprite->x2 = sPositions.poseX[battler];
            sprite->y2 = sPositions.poseY[battler];
            CopyAllBattleSpritesInvisibilities();
        }
        sPositions.positionAnimRunning = FALSE;
    }
    if (gBattleOutcome || !gBattleMons[0].hp || !gBattleMons[1].hp)
        return FALSE;
    if (!sTimeline.active)
        ReedwakeSyncPositionOwners();
    for (battler = 0; battler < 2; battler++)
    {
        sprite = ReedwakePositionSprite(battler);
        if (sprite == NULL)
            continue;
        reverse = sPositions.position[battler ^ 1] == RW_BEHIND;
        if (reverse != !!(sPositions.rearMask & (1 << battler)))
        {
            ReedwakeSetFacing(battler, reverse);
            sPositions.rearMask ^= 1 << battler;
        }
        position = sPositions.position[battler];
        if (position == sPositions.shownPosition[battler])
        {
            if (sPositions.changedPose[battler] && !sprite->invisible)
            {
                sprite->invisible = TRUE;
                CopyAllBattleSpritesInvisibilities();
            }
            continue;
        }
        ReedwakeRestorePose(battler);
        sPositions.shownPosition[battler] = position;
        if (position != RW_AIR && position != RW_UNDER)
            continue;
        sPositions.poseX[battler] = sprite->x2;
        sPositions.poseY[battler] = sprite->y2;
        sPositions.poseInvisible[battler] = sprite->invisible;
        sPositions.changedPose[battler] = TRUE;
        move = position == RW_UNDER ? MOVE_DIG : MOVE_FLY;
        sPositions.positionAnimBattler = battler;
        sPositions.positionAnimRunning = TRUE;
        gActiveBattler = gBattlerAttacker = battler;
        gBattlerTarget = battler ^ 1;
        BtlController_EmitMoveAnimation(B_COMM_TO_CONTROLLER, move, 0, 0, 0,
                                       gBattleMons[battler].friendship, &gDisableStructs[battler], 0);
        MarkBattlerForControllerExec(battler);
        return TRUE;
    }
    return FALSE;
}

static void ReedwakeClearRound(void)
{
    ReedwakeCloseReactionMenu();
    ReedwakeSetTextboxTint(FALSE);
    memset(&sTimeline, 0, sizeof(sTimeline));
}

static void ReedwakeReset(void)
{
    ReedwakeRestorePositions();
    memset(&sPositions, 0, sizeof(sPositions));
    ReedwakeClearRound();
}

static void ReedwakeBeginBattle(void)
{
    /* The previous battle's sprites may already have been deallocated. */
    memset(&sPositions, 0, sizeof(sPositions));
    ReedwakeClearRound();
}

static void ReedwakeEndRound(void)
{
    if (gBattleOutcome)
    {
        ReedwakeReset();
        return;
    }
    ReedwakeClearRound();
    ReedwakeUpdatePositions();
}

u8 ReedwakeQueueLimit(void)
{
    u16 flag;
    u8 count = 1;
    if (gBattlersCount != 2
        || gBattleTypeFlags & (BATTLE_TYPE_DOUBLE | BATTLE_TYPE_LINK | BATTLE_TYPE_RECORDED | BATTLE_TYPE_FRONTIER | BATTLE_TYPE_SAFARI | BATTLE_TYPE_WALLY_TUTORIAL))
        return 0;
    for (flag = FLAG_BADGE01_GET; flag <= FLAG_BADGE08_GET; flag++)
        if (FlagGet(flag))
            count++;
    return count;
}

static bool8 ReedwakeCharge(u16 move)
{
    return move == MOVE_DIG || move == MOVE_FLY;
}

static u8 ReedwakeDelay(u16 move)
{
    u8 power = gBattleMoves[move].power;
    if (gBattleMoves[move].priority > 0)
        return 0;
    if (gBattleMoves[move].priority < 0)
        return 100;
    switch (gBattleMoves[move].effect)
    {
    case EFFECT_RAZOR_WIND:
    case EFFECT_SKY_ATTACK:
    case EFFECT_SKULL_BASH:
    case EFFECT_SOLAR_BEAM:
    case EFFECT_RECHARGE:
        return 100;
    }
    if (move == MOVE_TACKLE || move == MOVE_POUND)
        return RW_FAST_LIMIT;
    if (power >= 95)
        return 100;
    if (power >= 85)
        return 75;
    return 50;
}

bool8 ReedwakeCanQueue(u16 move)
{
    return move > MOVE_NONE && move < MOVES_COUNT;
}

u8 ReedwakeTimelineTarget(u8 battler, u16 move)
{
    if (move == MOVE_CURSE)
        return (gBattleMons[battler].types[0] == TYPE_GHOST
             || gBattleMons[battler].types[1] == TYPE_GHOST) ? battler ^ 1 : battler;
    if (gBattleMoves[move].target & (MOVE_TARGET_USER | MOVE_TARGET_USER_OR_SELECTED))
        return battler;
    return battler ^ 1;
}

static bool8 ReedwakeIsAttack(u8 battler, u16 move)
{
    return gBattleMoves[move].power && ReedwakeTimelineTarget(battler, move) != battler;
}

static bool8 ReedwakeNeedsStockTurn(u8 battler)
{
    return (gBattleMons[battler].status2 & (STATUS2_MULTIPLETURNS | STATUS2_RECHARGE)) != 0;
}

u8 ReedwakeMoveSpeed(u16 move)
{
    return ReedwakeCanQueue(move) ? ReedwakeDelay(move) : RW_SPEED_UNAVAILABLE;
}

void ReedwakeCancelQueue(void)
{
    sTimeline.requested = 0;
}

bool8 ReedwakeSetQueue(u8 battler, const u8 *slots, const u8 *positions, u8 count)
{
    u8 i;
    if (!count || count > ReedwakeQueueLimit())
        return FALSE;
    for (i = 0; i < count; i++)
    {
        u16 move;
        if (slots[i] >= 4)
            return FALSE;
        move = gBattleMons[battler].moves[slots[i]];
        if (!ReedwakeCanQueue(move) || (ReedwakeCharge(move) && i + 1 == ReedwakeQueueLimit()))
            return FALSE;
    }
    sTimeline.requested = count;
    for (i = 0; i < count; i++)
    {
        sTimeline.queue[0][i] = slots[i];
        sTimeline.aim[i] = positions[i] & 7;
        sTimeline.targetAim[i] = positions[i] >> 3;
    }
    return TRUE;
}

static bool8 ReedwakeHasType(u8 battler, u8 type)
{
    return gBattleMons[battler].types[0] == type || gBattleMons[battler].types[1] == type;
}

static u32 ReedwakeSpeed(u8 battler)
{
    u32 speed = gBattleMons[battler].speed;
    u8 stage = gBattleMons[battler].statStages[STAT_SPEED];
    speed = speed * gStatStageRatios[stage][0] / gStatStageRatios[stage][1];
    if (gBattleMons[battler].status1 & STATUS1_PARALYSIS)
        speed /= 4;
    if ((sPositions.position[battler] == RW_AIR && ReedwakeHasType(battler, TYPE_FLYING))
     || (sPositions.position[battler] == RW_UNDER && ReedwakeHasType(battler, TYPE_GROUND))
     || (sPositions.position[battler] == RW_BEHIND && (ReedwakeHasType(battler, TYPE_DARK) || ReedwakeHasType(battler, TYPE_GHOST))))
        speed = speed * 5 / 4;
    return max(speed, 1);
}

static bool8 ReedwakeCanReact(u8 defender, u8 attacker)
{
    /* A battler can react at two thirds of the incoming attacker's Speed. */
    return ReedwakeSpeed(defender) * 3 >= ReedwakeSpeed(attacker) * 2;
}

static u16 ReedwakeMove(u8 battler)
{
    return gBattleMons[battler].moves[sTimeline.queue[battler][sTimeline.next[battler]]];
}

static void ReedwakePlanOpponent(u8 count)
{
    u8 preferred = gBattleStruct->chosenMovePositions[1];
    u8 remaining[4];
    u8 pick, slot, i, step;
    u16 move;

    memcpy(remaining, gBattleMons[1].pp, sizeof(remaining));
    sTimeline.count[1] = count;
    for (i = 0; i < count; i++)
    {
        pick = 4;
        for (step = 0; step < 4; step++)
        {
            slot = (preferred + step) % 4;
            move = gBattleMons[1].moves[slot];
            if (!remaining[slot] || !ReedwakeCanQueue(move)
             || (ReedwakeCharge(move) && i + 1 == count))
                continue;
            pick = slot;
            break;
        }
        sTimeline.queue[1][i] = pick;
        if (pick == 4)
            continue;
        remaining[pick]--;
        if (ReedwakeCharge(gBattleMons[1].moves[pick]))
            sTimeline.queue[1][++i] = pick;
    }
}

static void ReedwakeStart(void)
{
    u8 i, count = sTimeline.requested;
    sTimeline.requested = 0;
    if (!count || gChosenActionByBattler[0] != B_ACTION_USE_MOVE
        || gChosenActionByBattler[1] != B_ACTION_USE_MOVE)
    {
        ReedwakeClearRound();
        return;
    }
    for (i = 0; i < 2; i++)
    {
        if (ReedwakeNeedsStockTurn(i)
         || gDisableStructs[i].encoredMove || gProtectStructs[i].noValidMoves)
        {
            ReedwakeClearRound();
            return;
        }
        sTimeline.party[i] = gBattlerPartyIndexes[i];
    }
    ReedwakeSyncPositionOwners();
    sTimeline.active = TRUE;
    ReedwakeSetTextboxTint(TRUE);
    gBattle_BG0_X = 0;
    gBattle_BG0_Y = 0;
    sTimeline.count[0] = count;
    if (ReedwakeCharge(gBattleMons[0].moves[sTimeline.queue[0][count - 1]]))
    {
        sTimeline.queue[0][count] = sTimeline.queue[0][count - 1];
        sTimeline.aim[count] = RW_FRONT;
        sTimeline.targetAim[count] = sTimeline.targetAim[count - 1];
        sTimeline.count[0]++;
    }
    ReedwakePlanOpponent(sTimeline.count[0]);
}

static bool8 ReedwakeReady(u8 battler)
{
    /* The engine resolves mandatory continuation or recharge on ordinary turns. */
    if (ReedwakeNeedsStockTurn(battler))
    {
        sTimeline.next[battler] = sTimeline.count[battler];
        return FALSE;
    }
    while (sTimeline.next[battler] < sTimeline.count[battler])
    {
        u8 slot = sTimeline.queue[battler][sTimeline.next[battler]];
        if (slot < 4 && gBattleMons[battler].pp[slot])
            return TRUE;
        sTimeline.next[battler]++;
    }
    return FALSE;
}

static u16 ReedwakeDue(u8 battler)
{
    return max(sTimeline.now, sTimeline.clock[battler] + ReedwakeDelay(ReedwakeMove(battler)));
}

static u8 ReedwakeTrainerPositionSkill(void)
{
    u32 flags;
    if (!(gBattleTypeFlags & BATTLE_TYPE_TRAINER) || gTrainerBattleOpponent_A >= TRAINERS_COUNT)
        return 0;
    flags = gTrainers[gTrainerBattleOpponent_A].aiFlags;
    if (flags & AI_SCRIPT_CHECK_VIABILITY)
        return 3;
    return flags ? 2 : 1;
}

static u8 ReedwakeTypePosition(u8 type)
{
    switch (type)
    {
    case TYPE_DARK:
    case TYPE_GHOST:
        return RW_BEHIND;
    case TYPE_FLYING:
        return RW_AIR;
    case TYPE_GROUND:
        return RW_UNDER;
    default:
        return RW_FRONT;
    }
}

static u8 ReedwakeOpponentPreference(void)
{
    u8 type = gBattleMons[1].types[0];
    u8 position = ReedwakeTypePosition(type);
    if (position == RW_FRONT && type != TYPE_NORMAL && type != TYPE_FIGHTING)
        position = ReedwakeTypePosition(gBattleMons[1].types[1]);
    return position;
}

static void ReedwakeReposition(u8 battler, u8 position)
{
    if (position == RW_KEEP)
        return;
    sPositions.position[battler] = position;
    /* Turning to face the enemy breaks the enemy's flank. */
    if (position == RW_FRONT && sPositions.position[battler ^ 1] == RW_BEHIND)
        sPositions.position[battler ^ 1] = RW_FRONT;
}

static bool8 ReedwakeFoeNeedsFront(void)
{
    return sPositions.position[1] != RW_FRONT || sPositions.position[0] == RW_BEHIND;
}

static u8 ReedwakeOpponentAim(u16 move)
{
    u8 skill = ReedwakeTrainerPositionSkill();
    u8 preferred;
    if (!(gBattleTypeFlags & BATTLE_TYPE_TRAINER))
        return ReedwakeFoeNeedsFront() ? RW_FRONT : RW_KEEP;
    if (!skill || Random() % 100 >= skill * 25)
        return RW_KEEP;
    if (sPositions.position[0] == RW_BEHIND)
        return RW_FRONT;
    preferred = ReedwakeOpponentPreference();
    if (preferred == RW_AIR && gBattleMoves[move].type != TYPE_FLYING)
        return RW_KEEP;
    if (preferred == RW_UNDER && gBattleMoves[move].type != TYPE_GROUND)
        return RW_KEEP;
    return preferred;
}

static void ReedwakeApplyPosition(u8 battler, u16 move, u8 aim)
{
    if (aim == RW_FRONT || aim == RW_BEHIND
     || (aim == RW_AIR && gBattleMoves[move].type == TYPE_FLYING)
     || (aim == RW_UNDER && gBattleMoves[move].type == TYPE_GROUND))
        ReedwakeReposition(battler, aim);
}

static u8 ReedwakePositionBonus(u8 position, u16 move)
{
    u8 type = gBattleMoves[move].type;
    if (position == RW_BEHIND && (type == TYPE_DARK || type == TYPE_GHOST || ReedwakeDelay(move) <= RW_FAST_LIMIT))
        return RW_BEHIND;
    if (position == RW_UNDER && type == TYPE_GROUND)
        return RW_UNDER;
    if (position == RW_AIR && type == TYPE_FLYING)
        return RW_AIR;
    return RW_FRONT;
}

static const u8 sPositionBehind[] = _(" struck from behind!\nPosition boosted the hit!");
static const u8 sPositionGround[] = _(" struck from underground!\nPosition boosted the hit!");
static const u8 sPositionAir[] = _(" struck from the air!\nPosition boosted the hit!");
static const u8 *const sPositionMessages[] = {NULL, sPositionGround, sPositionAir, sPositionBehind};

bool8 ReedwakeCanAim(u16 move, u8 position)
{
    if (position == RW_FRONT)
        return TRUE;
    if (!ReedwakeCanQueue(move) || !gBattleMoves[move].power)
        return FALSE;
    switch (position)
    {
    case RW_BEHIND:
        return gBattleMoves[move].type == TYPE_DARK || gBattleMoves[move].type == TYPE_GHOST
            || ReedwakeDelay(move) <= RW_FAST_LIMIT;
    case RW_AIR:
        return gBattleMoves[move].type == TYPE_FLYING || move == MOVE_THUNDER
            || move == MOVE_GUST || move == MOVE_TWISTER || move == MOVE_SKY_UPPERCUT;
    case RW_UNDER:
        return move == MOVE_EARTHQUAKE || move == MOVE_MAGNITUDE || move == MOVE_FISSURE;
    }
    return FALSE;
}

bool8 ReedwakePositionMisses(u16 move)
{
    u8 position, aim;
    if (!sPositions.tracked || gBattlerAttacker >= 2 || gBattlerTarget >= 2
        || gBattlerAttacker == gBattlerTarget || !ReedwakeCanQueue(move)
        || !ReedwakeIsAttack(gBattlerAttacker, move))
        return FALSE;
    position = sPositions.position[gBattlerTarget];
    aim = sTimeline.active ? sTimeline.attackAim : RW_FRONT;
    return position != aim || !ReedwakeCanAim(move, position);
}

void ReedwakeBeginAttack(void)
{
    sTimeline.positionDamage = FALSE;
    sTimeline.positionMessage = FALSE;
}

static void ReedwakeAction(u8 battler, u8 multiplier)
{
    u8 index = sTimeline.next[battler]++;
    u8 slot = sTimeline.queue[battler][index];
    u16 move = gBattleMons[battler].moves[slot];
    u8 other = battler ^ 1;
    bool8 attacks = ReedwakeIsAttack(battler, move);
    sTimeline.clock[battler] = sTimeline.now;
    if (ReedwakeCharge(move) && !sTimeline.dug[battler] && !sTimeline.fly[battler])
    {
        sPositions.position[battler] = move == MOVE_DIG ? RW_UNDER : RW_AIR;
        sTimeline.dug[battler] = move == MOVE_DIG;
        sTimeline.fly[battler] = move == MOVE_FLY;
        BattlePutTextOnWindow(move == MOVE_DIG ? sTimelineDig : sTimelineFly, B_WIN_MSG);
        return;
    }
    sTimeline.attackAim = battler == 0 ? sTimeline.targetAim[index] : RW_FRONT;
    if (battler == 1)
        sTimeline.attackAim = sTimeline.foeAim;
    sTimeline.moveDestination = RW_KEEP;
    if (attacks && !sTimeline.dug[battler] && !sTimeline.fly[battler])
        sTimeline.moveDestination = battler == 0 ? sTimeline.aim[index] : ReedwakeOpponentAim(move);
    sTimeline.positionDamage = FALSE;
    sTimeline.positionBonus = attacks ? ReedwakePositionBonus(sPositions.position[battler], move) : RW_FRONT;
    if (sTimeline.positionBonus != RW_FRONT)
        multiplier = multiplier * 5 / 4;
    if (attacks && sTimeline.boost[battler])
    {
        multiplier = multiplier * 5 / 4;
        sTimeline.boost[battler] = FALSE;
    }
    sTimeline.percent = multiplier;
    sTimeline.guardRecoil = FALSE;
    gBattlerByTurnOrder[0] = battler;
    gBattlerByTurnOrder[1] = other;
    gActionsByTurnOrder[0] = B_ACTION_USE_MOVE;
    gActionsByTurnOrder[1] = B_ACTION_FINISHED;
    gBattleStruct->chosenMovePositions[battler] = slot;
    gChosenMoveByBattler[battler] = move;
    gBattleStruct->moveTarget[battler] = ReedwakeTimelineTarget(battler, move);
    gCurrentTurnActionNumber = 0;
    gCurrentActionFuncId = B_ACTION_USE_MOVE;
    sTimeline.started = TRUE;
}

s32 ReedwakeTimelineDamage(s32 damage)
{
    if (!sTimeline.active)
    {
        if (sPositions.tracked && gBattlerAttacker < 2 && damage > 0
            && ReedwakeIsAttack(gBattlerAttacker, gCurrentMove))
        {
            sTimeline.positionBonus = ReedwakePositionBonus(sPositions.position[gBattlerAttacker], gCurrentMove);
            if (sTimeline.positionBonus != RW_FRONT)
            {
                sTimeline.positionDamage = TRUE;
                return damage * 5 / 4;
            }
        }
        return damage;
    }
    if (damage > 0 && sTimeline.positionBonus != RW_FRONT)
        sTimeline.positionDamage = TRUE;
    return max(1, damage * sTimeline.percent / 100);
}


bool8 ReedwakeGuardRecoil(void)
{
    if (!sTimeline.active || !sTimeline.started || !sTimeline.guardRecoil)
        return FALSE;
    /* Recoil is dispatched once even if moveend runs more than once. */
    sTimeline.guardRecoil = FALSE;
    return TRUE;
}

bool8 ReedwakeReleaseCharge(void)
{
    return sTimeline.active && sTimeline.started && (sTimeline.dug[gBattlerAttacker] || sTimeline.fly[gBattlerAttacker]);
}

static bool8 ReedwakePrintPositionBoost(void)
{
    if (sTimeline.positionDamage && !(gMoveResultFlags & MOVE_RESULT_NO_EFFECT)
        && !(gHitMarker & HITMARKER_UNABLE_TO_USE_MOVE))
    {
        u8 *text = StringCopy(sReedwakeMessage, ReedwakeSideText(gBattlerAttacker));
        text = StringCopy_Nickname(text, gBattleMons[gBattlerAttacker].nickname);
        StringCopy(text, sPositionMessages[sTimeline.positionBonus]);
        BattlePutTextOnWindow(sReedwakeMessage, B_WIN_MSG);
        sTimeline.positionMessage = TRUE;
        sTimeline.positionDamage = FALSE;
        return TRUE;
    }
    return FALSE;
}

/* Pause the stock faint command until the boost line has been read. */
bool8 ReedwakeBeforeFaint(void)
{
    if (!sTimeline.active && !sTimeline.positionDamage && !sTimeline.faintMessageDelay)
        return TRUE;
    if (gBattleControllerExecFlags || IsTextPrinterActive(B_WIN_MSG))
        return FALSE;
    if (ReedwakePrintPositionBoost())
    {
        sTimeline.faintMessageDelay = 24;
        return FALSE;
    }
    if (sTimeline.faintMessageDelay)
    {
        sTimeline.faintMessageDelay--;
        return FALSE;
    }
    sTimeline.positionMessage = FALSE;
    ReedwakeSetTextboxTint(FALSE);
    return TRUE;
}

void ReedwakePositionHit(void)
{
    ReedwakePrintPositionBoost();
    if (!sTimeline.active || !sTimeline.started)
        return;
    if (gBattleMons[gBattlerTarget].hp && sTimeline.dug[gBattlerAttacker] && !(gMoveResultFlags & MOVE_RESULT_NO_EFFECT)
        && gBattlerTarget != gBattlerAttacker && gBattleMoves[gCurrentMove].power)
        sPositions.position[gBattlerTarget] = RW_AIR;
    if (!gBattleOutcome && gBattleMons[gBattlerAttacker].hp && gBattleMons[gBattlerTarget].hp
        && gBattlerPartyIndexes[gBattlerTarget] == sTimeline.party[gBattlerTarget]
        && ReedwakeIsAttack(gBattlerAttacker, gCurrentMove) && !(gHitMarker & HITMARKER_UNABLE_TO_USE_MOVE))
        ReedwakeApplyPosition(gBattlerAttacker, gCurrentMove, sTimeline.moveDestination);
    sTimeline.moveDestination = RW_KEEP;
    sTimeline.dug[gBattlerAttacker] = sTimeline.fly[gBattlerAttacker] = FALSE;
}

static void ReedwakeDrop(u8 battler)
{
    sTimeline.clock[battler] = sTimeline.now;
    sTimeline.next[battler]++;
}

static void ReedwakeReact(u8 incoming, u8 reaction, u8 position)
{
    u8 defender = incoming ^ 1;
    u16 move = ReedwakeMove(incoming);
    u32 strength, pressure, score;
    bool8 clash = reaction == RW_ATTACK && ReedwakeReady(defender)
                && ReedwakeIsAttack(defender, ReedwakeMove(defender))
                && !ReedwakeCharge(ReedwakeMove(defender));
    if (reaction == RW_ATTACK && !clash)
        reaction = RW_DEFEND;
    if (reaction == RW_DODGE)
    {
        if (position == RW_FRONT || position == RW_BEHIND
         || (position == RW_AIR && (ReedwakeHasType(defender, TYPE_FLYING) || sTimeline.fly[defender]))
         || (position == RW_UNDER && (ReedwakeHasType(defender, TYPE_GROUND) || sTimeline.dug[defender])))
            ReedwakeReposition(defender, position);
        strength = ReedwakeSpeed(defender) * 100;
        pressure = ReedwakeSpeed(incoming) * (gBattleMoves[move].accuracy ? gBattleMoves[move].accuracy : 100);
        if ((move == MOVE_EARTHQUAKE || move == MOVE_MAGNITUDE) && sPositions.position[defender] == RW_AIR)
            strength = pressure * 2;
    }
    else
    {
        strength = reaction == RW_ATTACK ? gBattleMons[defender].attack : gBattleMons[defender].defense;
        pressure = gBattleMons[incoming].attack;
    }
    score = strength * 100 / max(pressure, 1);
    ReedwakeStartReactionAnimation(defender, reaction);
    if (score < 85)
    {
        if (clash)
            ReedwakeDrop(defender);
        if (Random() % 64 == 0)
        {
            sTimeline.next[defender] = sTimeline.count[defender];
            sTimeline.staggered |= 1 << defender;
            ReedwakePrintReaction(incoming, reaction, move, sTimelineWeak, defender);
        }
        else
            ReedwakePrintReaction(incoming, reaction, move, sTimelineWeak, 2);
        ReedwakeAction(incoming, 125);
    }
    else if (score < 125)
    {
        ReedwakeDrop(incoming);
        if (clash)
            ReedwakeDrop(defender);
        ReedwakePrintReaction(incoming, reaction, move, sTimelineStopped, 2);
    }
    else
    {
        bool8 stagger = Random() % 64 == 0;
        ReedwakePrintReaction(incoming, reaction, move, sTimelineStrong, stagger ? incoming : 2);
        if (reaction == RW_ATTACK)
        {
            ReedwakeDrop(incoming);
            ReedwakeAction(defender, 150);
        }
        else if (reaction == RW_DEFEND)
        {
            ReedwakeAction(incoming, 35);
            sTimeline.guardRecoil = TRUE;
        }
        else
        {
            ReedwakeDrop(incoming);
            sTimeline.boost[defender] = TRUE;
        }
        if (stagger)
        {
            sTimeline.next[incoming] = sTimeline.count[incoming];
            sTimeline.staggered |= 1 << incoming;
        }
    }
}

/* Return TRUE while waiting for input, or when the next action was installed. */
static bool8 ReedwakeAdvance(void)
{
    bool8 ready0, ready1;
    u8 actor, reaction, position = RW_FRONT, skill;
    bool8 wildFacing;
    u16 move;
    if (!sTimeline.active)
        return FALSE;
    if (sTimeline.positionMessage && IsTextPrinterActive(B_WIN_MSG))
        return TRUE;
    sTimeline.positionMessage = FALSE;
    if (gBattleOutcome || !gBattleMons[0].hp || !gBattleMons[1].hp
     || sTimeline.party[0] != gBattlerPartyIndexes[0] || sTimeline.party[1] != gBattlerPartyIndexes[1])
        return FALSE;
    if (gBattleControllerExecFlags)
        return TRUE;
    if (IsTextPrinterActive(B_WIN_MSG))
        return TRUE;
    if (sTimeline.prompt)
    {
        u8 cursor = sTimeline.menuCursor;
        if (sTimeline.menuFrame < ARRAY_COUNT(sReactionSlide) - 1)
        {
            gBattle_BG0_Y = 320 - sReactionSlide[++sTimeline.menuFrame];
            return TRUE;
        }
        if (JOY_NEW(DPAD_LEFT | DPAD_RIGHT))
            cursor ^= 1;
        else if (JOY_NEW(DPAD_UP | DPAD_DOWN))
            cursor ^= 2;
        if (cursor != sTimeline.menuCursor)
        {
            sTimeline.menuCursor = cursor;
            ReedwakeDrawReactionMenu();
            return TRUE;
        }
        if (sTimeline.menuPage && JOY_NEW(B_BUTTON))
        {
            sTimeline.menuPage = 0;
            sTimeline.menuCursor = RW_DODGE;
            ReedwakeDrawReactionMenu();
            return TRUE;
        }
        if (!sTimeline.menuPage && JOY_NEW(R_BUTTON))
            reaction = RW_DODGE;
        else if (!sTimeline.menuPage && JOY_NEW(B_BUTTON))
            reaction = RW_DEFEND;
        else if (!JOY_NEW(A_BUTTON))
            return TRUE;
        else if (sTimeline.menuPage)
        {
            reaction = RW_DODGE;
            position = sReactionPositions[cursor];
        }
        else if (cursor == RW_DODGE)
        {
            sTimeline.menuPage = 1;
            sTimeline.menuCursor = 0;
            ReedwakeDrawReactionMenu();
            return TRUE;
        }
        else
            reaction = cursor;

        sTimeline.prompt = FALSE;
        ReedwakeCloseReactionMenu();
        if (reaction == RW_TAKE_HIT)
            ReedwakeAction(sTimeline.incoming, 100);
        else
            ReedwakeReact(sTimeline.incoming, reaction, position);
        return TRUE;
    }
    ready0 = ReedwakeReady(0);
    ready1 = ReedwakeReady(1);
    if (sTimeline.closingAction || (!ready0 && !ready1))
        return FALSE;
    if (ready0 && ready1)
    {
        u16 playerDue = ReedwakeDue(0);
        u16 opponentDue = ReedwakeDue(1);
        actor = opponentDue < playerDue
             || (opponentDue == playerDue && ReedwakeSpeed(1) > ReedwakeSpeed(0));
    }
    else
    {
        actor = ready1;
        if (!(sTimeline.staggered & (1 << (actor ^ 1))))
            sTimeline.closingAction = TRUE;
    }
    sTimeline.now = ReedwakeDue(actor);
    move = ReedwakeMove(actor);
    skill = ReedwakeTrainerPositionSkill();
    sTimeline.foeAim = skill && ReedwakeCanAim(move, sPositions.position[0])
                      ? sPositions.position[0] : RW_FRONT;
    wildFacing = !(gBattleTypeFlags & BATTLE_TYPE_TRAINER) && ReedwakeFoeNeedsFront();
    if (actor == 0 && ReedwakeIsAttack(actor, move) && !ReedwakeCharge(move)
        && ReedwakeCanReact(1, 0) && Random() % (wildFacing ? 2 : 5 - skill) == 0)
    {
        if (wildFacing)
            ReedwakeReact(actor, RW_DODGE, RW_FRONT);
        else if (skill && ReedwakeHasType(1, TYPE_FLYING) && (move == MOVE_EARTHQUAKE || move == MOVE_MAGNITUDE))
            ReedwakeReact(actor, RW_DODGE, RW_AIR);
        else if (skill && (sPositions.position[0] == RW_BEHIND
                         || sPositions.position[1] != ReedwakeOpponentPreference()))
            ReedwakeReact(actor, RW_DODGE,
                          sPositions.position[0] == RW_BEHIND ? RW_FRONT : ReedwakeOpponentPreference());
        else if (ReedwakeReady(1) && gBattleMons[1].attack > gBattleMons[1].defense)
            ReedwakeReact(actor, RW_ATTACK, RW_FRONT);
        else if (gBattleMons[1].speed > gBattleMons[1].defense)
            ReedwakeReact(actor, RW_DODGE, RW_KEEP);
        else
            ReedwakeReact(actor, RW_DEFEND, RW_FRONT);
        return TRUE;
    }
    if (actor == 1 && ReedwakeIsAttack(actor, move) && (!ReedwakeCharge(move) || sTimeline.dug[1] || sTimeline.fly[1]) && ReedwakeCanReact(0, 1))
    {
        sTimeline.incoming = actor;
        sTimeline.prompt = TRUE;
        ReedwakeOpenReactionMenu(move);
    }
    else
        ReedwakeAction(actor, 100);
    return TRUE;
}

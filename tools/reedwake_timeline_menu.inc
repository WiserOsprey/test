static EWRAM_DATA u8 sReedwakeSlots[9] = {0};
static EWRAM_DATA u8 sReedwakePositions[9] = {0};
static EWRAM_DATA u8 sReedwakeCount = 0;
static EWRAM_DATA u8 sReedwakeAim = 0;
static EWRAM_DATA u8 sReedwakeTarget = 0;
static const u8 sReedwakeQueueText[] = _("Q:");
static const u8 sReedwakeKeep[] = _(" HOLD");
static const u8 sReedwakeFront[] = _(" FRONT");
static const u8 sReedwakeUnder[] = _(" UNDER");
static const u8 sReedwakeAir[] = _(" AIR");
static const u8 sReedwakeBehind[] = _(" BEHIND");
static const u8 *const sReedwakeAimText[] = {sReedwakeKeep, sReedwakeFront, sReedwakeBehind, sReedwakeAir, sReedwakeUnder};
static const u8 sReedwakeAimValue[] = {4, 0, 3, 2, 1};

static void ReedwakeShowQueue(void)
{
    u8 *end = StringCopy(gDisplayedStringBattle, sReedwakeQueueText);
    ReedwakeSetTextboxTint(sReedwakeCount > 0);
    end = ConvertIntToDecimalStringN(end, sReedwakeCount, STR_CONV_MODE_LEFT_ALIGN, 1);
    StringCopy(end, sReedwakeAimText[sReedwakeAim]);
    BattlePutTextOnWindow(gDisplayedStringBattle, B_WIN_MOVE_TYPE);
}

static bool8 ReedwakeMoveInput(const struct ChooseMoveStruct *moveInfo)
{
    u8 slot = gMoveSelectionCursor[gActiveBattler];
    u8 i, used = 0, limit = ReedwakeQueueLimit();
    u16 move = moveInfo->moves[slot];
    if (!limit)
        return FALSE;
    if (JOY_NEW(L_BUTTON))
    {
        if (!ReedwakeCanAim(move, sReedwakeTarget))
            sReedwakeTarget = 0;
        for (i = 0; i < sReedwakeCount; i++)
            used += sReedwakeSlots[i] == slot;
        if (sReedwakeCount < limit && ReedwakeCanQueue(move) && used < moveInfo->currentPP[slot]
            && !((move == MOVE_DIG || move == MOVE_FLY) && sReedwakeCount + 1 == limit))
        {
            sReedwakeSlots[sReedwakeCount] = slot;
            sReedwakePositions[sReedwakeCount++] = sReedwakeAimValue[sReedwakeAim] | (sReedwakeTarget << 3);
            sReedwakeAim = 0;
            sReedwakeTarget = 0;
            PlaySE(SE_SELECT);
        }
        else
            PlaySE(SE_FAILURE);
        ReedwakeShowQueue();
        return TRUE;
    }
    if (JOY_NEW(SELECT_BUTTON))
    {
        static const u8 front[] = _("AIM FRONT");
        static const u8 under[] = _("AIM UNDER");
        static const u8 air[] = _("AIM AIR");
        static const u8 behind[] = _("AIM BACK");
        static const u8 *const labels[] = {front, under, air, behind};
        do
            sReedwakeTarget = (sReedwakeTarget + 1) % ARRAY_COUNT(labels);
        while (!ReedwakeCanAim(move, sReedwakeTarget));
        BattlePutTextOnWindow(labels[sReedwakeTarget], B_WIN_MOVE_TYPE);
        return TRUE;
    }
    if (JOY_NEW(R_BUTTON))
    {
        sReedwakeAim = (sReedwakeAim + 1) % ARRAY_COUNT(sReedwakeAimText);
        ReedwakeShowQueue();
        return TRUE;
    }
    if (sReedwakeCount && JOY_NEW(B_BUTTON))
    {
        sReedwakeCount--;
        ReedwakeShowQueue();
        return TRUE;
    }
    if (sReedwakeCount && JOY_NEW(START_BUTTON))
    {
        if (ReedwakeSetQueue(gActiveBattler, sReedwakeSlots, sReedwakePositions, sReedwakeCount))
        {
            u8 target = ReedwakeTimelineTarget(gActiveBattler, moveInfo->moves[sReedwakeSlots[0]]);
            BtlController_EmitTwoReturnValues(B_COMM_TO_ENGINE, B_ACTION_EXEC_SCRIPT,
                sReedwakeSlots[0] | (target << 8));
            PlayerBufferExecCompleted();
        }
        return TRUE;
    }
    return FALSE;
}

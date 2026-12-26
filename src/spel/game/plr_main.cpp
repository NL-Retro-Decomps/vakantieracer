// What the player has: money, bonuses and the place in the race. Original file:
// RED\Game\prog\plr_main.cpp. Names are ours.

const int MAX_MONEY = 999999;

// GLOBAL: SPEL 0x0054cff8
int g_unk0x0054cff8;

// GLOBAL: SPEL 0x0054d000
int g_money;

// GLOBAL: SPEL 0x0054d004
int g_finishPosition;

// GLOBAL: SPEL 0x0054d008
int g_timeBonus;

// GLOBAL: SPEL 0x0054d00c
int g_unk0x0054d00c;

// GLOBAL: SPEL 0x0054d010
int g_unk0x0054d010;

// This one and the next four lie between plr_car.cpp and plr_main.cpp. They work like the others
// here, so the file is LIKELY.
// A value above the maximum becomes the maximum, one below the minimum becomes the minimum.
// FUNCTION: SPEL 0x0043c070
void Clamp(int* value, int minimum, int maximum)
{
    if (*value < minimum)
        *value = minimum;
    else if (*value > maximum)
        *value = maximum;
}

// FUNCTION: SPEL 0x0043c100
int GetUnk0x0054d00c()
{
    return g_unk0x0054d00c;
}

// FUNCTION: SPEL 0x0043c110
void SetUnk0x0054d00c(int value)
{
    g_unk0x0054d00c = value;
    Clamp(&g_unk0x0054d00c, 0, 100);
}

// FUNCTION: SPEL 0x0043c130
void AddUnk0x0054d00c(int value)
{
    g_unk0x0054d00c += value;
    Clamp(&g_unk0x0054d00c, 0, 100);
}

// FUNCTION: SPEL 0x0043c160
void SubtractUnk0x0054d00c(int value)
{
    g_unk0x0054d00c -= value;
    Clamp(&g_unk0x0054d00c, 0, 100);
}

// FUNCTION: SPEL 0x0043c260
void SetFinishPosition(int value)
{
    g_finishPosition = value;
    Clamp(&g_finishPosition, 0, 30);
}

// FUNCTION: SPEL 0x0043c280
int GetFinishPosition()
{
    return g_finishPosition;
}

// FUNCTION: SPEL 0x0043c290
void SetTimeBonus(int value)
{
    g_timeBonus = value;
    Clamp(&g_timeBonus, 0, MAX_MONEY);
}

// FUNCTION: SPEL 0x0043c2b0
int GetTimeBonus()
{
    return g_timeBonus;
}

// Called at the start of a race.
// FUNCTION: SPEL 0x0043c2c0
void FUN_0043c2c0()
{
}

// FUNCTION: SPEL 0x0043c2d0
int GetMoney()
{
    return g_money;
}

// FUNCTION: SPEL 0x0043c2e0
void SetMoney(int value)
{
    g_money = value;
    Clamp(&g_money, 0, MAX_MONEY);
}

// FUNCTION: SPEL 0x0043c300
void AddMoney(int value)
{
    g_money += value;
    Clamp(&g_money, 0, MAX_MONEY);
}

// FUNCTION: SPEL 0x0043c330
void SubtractMoney(int value)
{
    g_money -= value;
    Clamp(&g_money, 0, MAX_MONEY);
}

// FUNCTION: SPEL 0x0043c360
void ResetUnk0x0054d010()
{
    g_unk0x0054d010 = 100;
}

// FUNCTION: SPEL 0x0043c370
int GetUnk0x0054d010()
{
    return g_unk0x0054d010;
}

// FUNCTION: SPEL 0x0043c380
void SetUnk0x0054d010(int value)
{
    g_unk0x0054d010 = value;
    Clamp(&g_unk0x0054d010, 0, 100);
}

// FUNCTION: SPEL 0x0043c3a0
void AddUnk0x0054d010(int value)
{
    g_unk0x0054d010 += value;
    Clamp(&g_unk0x0054d010, 0, 100);
}

// FUNCTION: SPEL 0x0043c3d0
void SubtractUnk0x0054d010(int value)
{
    g_unk0x0054d010 -= value;
    Clamp(&g_unk0x0054d010, 0, 100);
}

// Called at the start of a race.
// FUNCTION: SPEL 0x0043c400
void FUN_0043c400()
{
}

// FUNCTION: SPEL 0x0043c410
int GetUnk0x0054cff8()
{
    return g_unk0x0054cff8;
}

// FUNCTION: SPEL 0x0043c420
void SetUnk0x0054cff8(int value)
{
    g_unk0x0054cff8 = value;
    Clamp(&g_unk0x0054cff8, 0, 100);
}

void Test()
{
    __asm nop
}

// Ten functions that nothing calls. They look like what a bonus gives, and what ends it. The file has no
// known name, so this one is ours, like the other names.
#include <string> // the original has its start-up function here (0x0043d0f0)

#include "gm_clock.h"
#include "plr_main.h"

// FUNCTION: SPEL 0x0043d040
void GiveMoney()
{
    AddMoney(1000);
}

// FUNCTION: SPEL 0x0043d050
void EndMoney()
{
}

// FUNCTION: SPEL 0x0043d060
void GiveRepair()
{
    SubtractPlayerDamage(30);
}

// FUNCTION: SPEL 0x0043d070
void EndRepair()
{
}

// FUNCTION: SPEL 0x0043d080
void GiveTurbo()
{
    AddTurboAmount(10);
}

// FUNCTION: SPEL 0x0043d090
void EndTurbo()
{
}

// FUNCTION: SPEL 0x0043d0a0
void GiveTime()
{
    SetTimerLimit(0, GetTimer(0) + 10000);
}

// FUNCTION: SPEL 0x0043d0c0
void EndTime()
{
}

// FUNCTION: SPEL 0x0043d0d0
void GiveUnk0x0054d010()
{
    AddUnk0x0054d010(10);
}

// FUNCTION: SPEL 0x0043d0e0
void EndUnk0x0054d010()
{
}

// SYNTHETIC: SPEL 0x0043d0f0
// $CRT_CPP_Initializer

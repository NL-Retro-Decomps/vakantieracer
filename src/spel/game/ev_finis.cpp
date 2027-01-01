// The finish of the player. The file has no known name, so this one is ours, like the other names.
#include "../dxdraw/inifile.h"
#include "../engine/camera.h"
#include "../engine/object.h"
#include "../engine/rd_main.h"
#include "../engine/waypoint.h"
#include "cm_main.h"
#include "events.h"
#include "gfx_flag.h"
#include "overlay.h"
#include "plr_car.h"
#include "plr_main.h"
#include "settings.h"
#include "tob_main.h"

// GLOBAL: SPEL 0x004f6840
int g_finishStart = -1;

// GLOBAL: SPEL 0x00519d00
int g_isFinishTextShown = 0;

// The camera waits further along the road and looks at the player.
// FUNCTION: SPEL 0x00428920
void InitFinish()
{
    int camera = g_raceCameras.m_numbers[FINISH_CAMERA];
    g_cameras[camera].LockTarget(g_objects[g_playerObject].m_type, Vector3(0.0f, 20.0f, 0.0f));
    Vector3 position = g_chunks[g_chunkOrder[g_objects[g_playerObject].m_chunk + 3]].m_position;
    position.y += 40.0f;
    g_cameras[camera].SetPosition(position);
    g_cameras[camera].Update();
    SetCameraKind(FINISH_CAMERA);
    PlaySample("FINISH_JUICHEN", 0);
}

// Waits 1.5 seconds and then for Escape, Enter or the space bar.
// FUNCTION: SPEL 0x00428a30
int UpdateFinish()
{
    if (g_finishStart == -1)
        g_finishStart = GetTickCount();
    if (GetTickCount() - g_finishStart < 1500)
        return 0;
    if (!g_isFinishTextShown)
    {
        if (g_isHighColor)
            ShowFlag(1);
        g_isFinishTextShown = 1;
        g_overlay.m_state = OVERLAY_FINISH;
    }
    if (!IsKeyDown(VK_ESCAPE) && !IsKeyDown(VK_RETURN) && !IsKeyDown(VK_SPACE))
        return 0;
    while (IsKeyDown(VK_ESCAPE) || IsKeyDown(VK_RETURN) || IsKeyDown(VK_SPACE))
        ;
    return 1;
}

// FUNCTION: SPEL 0x00428af0
void EndFinish()
{
    SetFinishPosition(g_camerasKnockedDown);
    g_isFinished = 1;
    SetGameState(4);
}

// SYNTHETIC: SPEL 0x00428b10
// $CRT_CPP_Initializer

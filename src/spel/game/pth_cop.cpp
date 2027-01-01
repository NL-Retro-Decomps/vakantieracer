// The police cars that wait at a path of type 2 or 8. Original file: RED\Game\prog\pth_cop.cpp. The
// last function lies between it and pth_heli.cpp, so for that one the file is a guess. The names are
// ours. A message of the original calls StartCopPath init_cop_path_type.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <iostream>

// GLOBAL: SPEL 0x0055af11
// _Ios_init

// GLOBAL: SPEL 0x0055af10
// _Wios_init

#include "../dxdraw/initlib.h"
#include "../engine/animsys.h"
#include "../engine/ifc_main.h"
#include "../engine/obj_main.h"
#include "../engine/object.h"
#include "ai.h"
#include "paths.h"
#include "plr_car.h"
#include "snd_main.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\pth_cop.cpp"

// FUNCTION: SPEL 0x0044c4b0
void InitCopPath(int path)
{
    int list = g_animSystem.Find("MPOLIZEI");
    int object = CreateObjectFromList(Vector3(0.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, 0.0f), list, 0, 0,
                                      mesh_damage_collision_func, 0, 0);
    SetObjectSound(object, "POLITIE_SIRENE");
    SetObjectBody(object, Vector3(0.0f, 0.0f, 0.0f), 0.0f, 1200.0f, 0.2f, 4.0f, 1.0f);
    AddMovingObject(object);
    g_objects[object].m_isOnTrack = 1;
    g_objects[object].m_isOn = 0;
    g_objects[object].m_handler = DropOnGround;
    if (path < 0 || path >= g_pathCount)
        FatalError("%s (%d) Path does not exist! \nPath: %d, paths available: %d", SOURCE, 73, path, g_pathCount);
    g_paths[path].m_object = object;
}

// FUNCTION: SPEL 0x0044c620
void FreeCopPath(int path)
{
    if (g_paths[path].m_object != -1)
        DeleteObject(g_paths[path].m_object);
}

// The police car stands at the first point until its record in g_aiRecords lets it drive.
// FUNCTION: SPEL 0x0044c640
int StartCopPath(int path)
{
    Log("Handling init_cop_path_type\n");
    if (!IsPathInUse(path))
    {
        int object = g_paths[path].m_object;
        Vector3 position;
        position.x = g_paths[FindPath(path)].m_points[0].m_x;
        position.y = g_paths[FindPath(path)].m_points[0].m_y;
        position.z = g_paths[FindPath(path)].m_points[0].m_z;
        g_objectTypes[g_objects[object].m_type].m_position = position;
        g_objects[object].m_handler = DropOnGround;
        g_objects[object].m_isOn = 1;
        SetSiren(object, 1);
        AddWaitingCop(object, path);
    }
    return 1;
}

// SYNTHETIC: SPEL 0x0044c750
// $CRT_CPP_Initializer

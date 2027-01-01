// The sky as a mesh around the camera. The functions lie between gfx_asci.cpp and Gfx_dasb.cpp,
// after the start-up functions of the first, so this was a file of its own. Its name and the other
// names are ours.
#include <stdlib.h>

#include "../dxdraw/inifile.h"
#include "../engine/animsys.h"
#include "../engine/camera.h"
#include "../engine/d3dev.h"
#include "../engine/d3dutils.h"
#include "../engine/math3d.h"
#include "../engine/mesh.h"
#include "../engine/mesh_list.h"
#include "../engine/object3d.h"
#include "cm_main.h"
#include "events.h"
#include "gfx_dome.h"
#include "gm_config.h"
#include "settings.h"

// GLOBAL: SPEL 0x0051a7a0
Vector3 g_skyScale;

// Written here, never read.
// GLOBAL: SPEL 0x0051a7b0
Vector3 g_skyCorner;

// GLOBAL: SPEL 0x0051a7bc
int g_skyType = 0;

// GLOBAL: SPEL 0x0051a7c4
int g_isSkyMade = 0;

// SYNTHETIC: SPEL 0x0042a910
// $CRT_CPP_Initializer

// SYNTHETIC: SPEL 0x0042a920
// $CRT_CPP_Initializer

// SYNTHETIC: SPEL 0x0042a930
// $CRT_CPP_Initializer

// SYNTHETIC: SPEL 0x0042a940
// $CRT_CPP_Initializer

// SYNTHETIC: SPEL 0x0042ae20
// $CRT_CPP_Initializer

// FUNCTION: SPEL 0x0042a950
void MakeSky(int mesh, int texture)
{
    g_skyType = CreateMeshType(Vector3(0.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, 0.0f), mesh, texture, DoNothing);
    g_objectTypes[g_skyType].m_unk0xa1 = 2;
    g_objectTypes[g_skyType].m_isVisible = 1;
    g_skyScale = Vector3(10.0f, 4.0f, 10.0f);
    g_objectTypes[g_skyType].m_scale = g_skyScale;
    g_objectTypes[g_skyType].UpdateMatrix();
    g_skyCorner = g_meshes[mesh].m_bounds.m_corners[6];
}

// FUNCTION: SPEL 0x0042aad0
void InitSkyMesh()
{
    if (g_unk0x0054cbc2)
    {
        MeshList& meshes = g_meshLists[g_animSystem.Find("SKY")];
        int mesh = g_meshItems[meshes.m_items[0]].m_mesh;
        MeshList& textures = g_meshLists[g_animSystem.Find("SKY")];
        int texture = g_meshItems[textures.m_items[0]].m_texture;
        MakeSky(mesh, texture);
        if (g_fog && (rand() & 1))
        {
            if (g_fog != 2)
            {
                g_d3dDevice.SetTextureBlend(D3DTBLEND_COPY);
                set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
                if (read_ini_value_setting("options", "FILTER") == 2)
                    g_d3dDevice.SetTextureFilter(2);
            }
            StartFog();
        }
        g_isSkyMade = 1;
    }
}

// FUNCTION: SPEL 0x0042ac70
void DrawSkyMesh()
{
    if (g_unk0x0054cbc2 && g_isSkyMade)
    {
        g_objectTypes[g_skyType].m_scale = g_skyScale;
        g_objectTypes[g_skyType].m_position = g_cameras[g_raceCameras.m_numbers[g_cameraKind]].m_position;
        g_objectTypes[g_skyType].m_matrix = g_identityMatrix;
        g_objectTypes[g_skyType].m_matrix._41 = g_objectTypes[g_skyType].m_position.x;
        g_objectTypes[g_skyType].m_matrix._42 = g_objectTypes[g_skyType].m_position.y;
        g_objectTypes[g_skyType].m_matrix._43 = g_objectTypes[g_skyType].m_position.z;
        ScaleMatrix(g_objectTypes[g_skyType].m_matrix, g_objectTypes[g_skyType].m_scale);
        g_objectTypes[g_skyType].Draw();
    }
}

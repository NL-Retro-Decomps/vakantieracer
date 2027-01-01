// The objects whose mesh changes all the time. Original file: RED\Game\prog\anm_type.cpp. The
// names are ours.
#include "anm_type.h"

#include <stdio.h>
#include <string.h>

#include "../dxdraw/inifile.h"
#include "../dxdraw/initlib.h"
#include "../engine/animsys.h"
#include "../engine/ifc_main.h"
#include "../engine/object.h"
#include "gm_config.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\anm_type.cpp"

// SYNTHETIC: SPEL 0x00451280
// $CRT_CPP_Initializer

// The functions before ReadNames lie between anm_main.cpp and anm_type.cpp, so for these the file is
// a guess.
// FUNCTION: SPEL 0x004509a0
AnimObject::AnimObject()
{
    m_object = 0;
    m_time = 0;
    m_type = -1;
    m_frame = 0;
}

// FUNCTION: SPEL 0x004509c0
AnimObject::~AnimObject()
{
}

// FUNCTION: SPEL 0x004509d0
AnimType::AnimType()
{
    m_names = 0;
    m_nameCount = 0;
    m_frames = 0;
    m_frameCount = 0;
}

// FUNCTION: SPEL 0x004509e0
AnimType::~AnimType()
{
    DeleteFrames();
    DeleteNames();
}

// FUNCTION: SPEL 0x00450a00
void AnimType::DeleteNames()
{
    if (m_names)
    {
        for (int i = 0; i < m_nameCount; i++)
            delete m_names[i];
        delete m_names;
    }
}

// FUNCTION: SPEL 0x00450a40
void AnimType::ReadNames(const char* line)
{
    char name[64];
    int count = get_ini_arguments_online(line, 0);
    if (m_names)
        DeleteNames();
    m_names = new char*[count];
    ShowError(m_names != 0, "%s (%d) Could not allocate nuber of names!Trying to allocate %d names.",
        SOURCE, 145, count);
    for (int i = 0; i < count; i++)
    {
        get_ini_argument_string(i, name, 63);
        int size = strlen(name) + 1;
        m_names[i] = new char[size];
        ShowError(m_names[i] != 0,
            "%s (%d) Could not allocate name!\nTrying to allocate %d bytes. Arg=%d", SOURCE, 156,
            size, i);
        strcpy(m_names[i], name);
    }
    m_nameCount = count;
}

// FUNCTION: SPEL 0x00450b40
bool AnimType::IsTypeOf(int object)
{
    int list = g_objectTypes[g_objects[object].m_type].m_list;
    for (int i = 0; i < m_nameCount; i++)
        if (g_animSystem.IsLoaded(m_names[i]) && list == g_animSystem.Find(m_names[i]))
            return true;
    return false;
}

// FUNCTION: SPEL 0x00450bc0
void AnimType::SetFrame(int index, int mesh, int duration)
{
    ShowError(index >= 0 && index < m_frameCount, "%s (%d) Illegal index frame! Frame:%d", SOURCE,
        223, index);
    m_frames[index].m_mesh = mesh;
    m_frames[index].m_duration = duration;
}

// FUNCTION: SPEL 0x00450c10
AnimFrame AnimType::GetFrame(int index)
{
    ShowError(index >= 0 && index < m_frameCount, "%s (%d) Illegal index frame! Frame:%d", SOURCE,
        244, index);
    return m_frames[index];
}

// FUNCTION: SPEL 0x00450c60
void AnimType::AllocateFrames(int count)
{
    if (count)
    {
        if (m_frames)
            DeleteFrames();
        m_frames = new AnimFrame[count];
        // The text has no place for the file and the line.
        ShowError(m_frames != 0, "Could not allocate %d frame types!", SOURCE, 273, count);
    }
    m_frameCount = count;
}

// FUNCTION: SPEL 0x00450cb0
void AnimType::DeleteFrames()
{
    if (m_frames)
        delete m_frames;
    m_frameCount = 0;
}

// FUNCTION: SPEL 0x00450cd0
AnimTypes::AnimTypes()
{
    m_typeCount = 0;
    m_types = 0;
    m_objectCount = 0;
}

// FUNCTION: SPEL 0x00450d00
AnimTypes::~AnimTypes()
{
    DeleteTypes();
}

// FUNCTION: SPEL 0x00450d60
void AnimTypes::AllocateTypes(int count)
{
    if (count)
    {
        if (m_types)
            DeleteTypes();
        m_types = new AnimType[count];
        ShowError(m_types != 0, "%s (%d) Could not allocate %d anim types!", SOURCE, 367, count);
    }
    m_typeCount = count;
}

// FUNCTION: SPEL 0x00450e10
void AnimTypes::DeleteTypes()
{
    if (m_types)
        delete[] m_types;
    m_typeCount = 0;
}

// FUNCTION: SPEL 0x00450e50
void AnimTypes::Load(const char* config)
{
    char section[64];
    char key[64];
    char value[64];
    set_ini_filename(g_configFiles.Find(config)->c_str());
    int count = read_ini_value_setting("General", "NrAnims");
    AllocateTypes(count);
    for (int i = 0; i < count; i++)
    {
        sprintf(section, "%s%d", "Type", i);
        read_ini_string_setting(section, "AnimNames", value, 63);
        ShowError(strlen(value) != 0, "%s (%d) AnimName not found for animtype %d", SOURCE, 429, i);
        m_types[i].ReadNames(value);
        int frameCount = read_ini_value_setting(section, "NrFrames");
        m_types[i].AllocateFrames(frameCount);
        for (int j = 0; j < frameCount; j++)
        {
            sprintf(key, "%s%d", "Frame", j);
            read_ini_string_setting(section, key, value, 63);
            ShowError(strlen(value) != 0, "%s (%d) Value not found for animtype %d, frame %d",
                SOURCE, 444, i, j);
            int argumentCount = get_ini_arguments_online(value, 0);
            // The comma after the text was forgotten.
            ShowError(argumentCount == 2,
                "%s (%d) Incorrect number of arguments for animtype %d, frame %d" SOURCE, 449, i, j);
            int mesh = get_ini_argument_value(0);
            int duration = get_ini_argument_value(1);
            m_types[i].SetFrame(j, mesh, duration);
        }
    }
}

// FUNCTION: SPEL 0x00451030
int AnimTypes::FindObject(int object)
{
    for (int i = 0; i < m_objectCount; i++)
        if (m_objects[i].m_object == object)
            return i;
    return -1;
}

// Shows the next frame when it is time; returns whether the last frame is shown.
// FUNCTION: SPEL 0x00451060
bool AnimTypes::Update(int object)
{
    int type = g_objects[object].m_type;
    int index = FindObject(object);
    ShowError(index != -1, "Could not find static animation object!", SOURCE, 510);
    int animType = m_objects[index].m_type;
    int frameIndex = m_objects[index].m_frame;
    AnimFrame frame = m_types[animType].GetFrame(frameIndex);
    if (m_objects[index].m_time >= frame.m_duration)
    {
        m_objects[index].m_frame++;
        if (m_objects[index].m_frame >= m_types[animType].GetFrameCount())
            m_objects[index].m_frame = 0;
        frame = m_types[animType].GetFrame(m_objects[index].m_frame);
        g_objectTypes[type].m_index = frame.m_mesh;
        m_objects[index].m_time = 0;
    }
    else
    {
        m_objects[index].m_time += (int)(g_timing.GetElapsed() * 1000.0f);
    }
    if (m_objects[index].m_frame >= m_types[animType].GetFrameCount() - 1)
        return true;
    return false;
}

// FUNCTION: SPEL 0x00451170
int AnimTypes::FindType(int object)
{
    for (int i = 0; i < m_typeCount; i++)
        if (m_types[i].IsTypeOf(object))
            return i;
    return -1;
}

// FUNCTION: SPEL 0x004511c0
void AnimTypes::AddObject(int object)
{
    Log("Adding animation type object %d\n", object);
    ShowError(m_objectCount >= 0 && m_objectCount < ANIM_OBJECT_COUNT,
        "%s (%d) Illegal index number of object anims!\nm_NrAnimTypeObjects:%d", SOURCE, 606,
        m_objectCount);
    int type = FindType(object);
    ShowError(type != -1, "%s (%d) Can't find animation type for object %d", SOURCE, 611, object);
    m_objects[m_objectCount].m_object = object;
    m_objects[m_objectCount].m_type = type;
    m_objects[m_objectCount].m_time = 0;
    m_objectCount++;
}

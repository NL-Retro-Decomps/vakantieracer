// Objects that are connected to a car, such as a trailer. Original file:
// RED\Game\prog\Car_Parts.cpp. The names are ours; the text of the message calls the class a
// connected object type manager. The functions before 0x0041a2b0 lie between Car_main.cpp and
// Car_Parts.cpp, so for these the file is a guess.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <iostream>

// GLOBAL: SPEL 0x00519699
// _Ios_init

// GLOBAL: SPEL 0x00519698
// _Wios_init

#include <stdio.h>
#include <string.h>

#include "../dxdraw/inifile.h"
#include "../dxdraw/initlib.h"
#include "../engine/animsys.h"
#include "../engine/d3dutils.h"
#include "../engine/ifc_main.h"
#include "../engine/obj_main.h"
#include "../engine/object.h"
#include "../engine/rd_main.h"
#include "../engine/timing.h"
#include "../engine/triangle.h"
#include "../engine/waypoint.h"
#include "ai.h"
#include "car_parts.h"
#include "car_whl.h"
#include "gm_config.h"
#include "plr_main.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\Car_Parts.cpp"
#define TOO_MANY "(%s):%d Maximum connected object types (%d) exceeded"

// How a part moves when it has come off its car.
// GLOBAL: SPEL 0x004e04e0
extern const float LOOSE_FALL = -100.0f;

// GLOBAL: SPEL 0x004e04e4
extern const float LOOSE_BOUNCE = 0.5f;

// GLOBAL: SPEL 0x004e04e8
extern const float LOOSE_FRICTION = 0.7f;

// GLOBAL: SPEL 0x004e04ec
extern const float LOOSE_SPIN_HEIGHT = 5.0f;

// GLOBAL: SPEL 0x004e04f0
extern const float LOOSE_MASS = 5.0f;

// GLOBAL: SPEL 0x004e04f4
extern const float LOOSE_SPIN = 1.0f;

// GLOBAL: SPEL 0x004e04f8
extern const float LOOSE_SPEED = 0.5f;

// GLOBAL: SPEL 0x004e04fc
extern const float LOOSE_SIDE_SPEED = 5.0f;

// GLOBAL: SPEL 0x004f38a8
const char* g_noName = "NOT USED";

// Where the types are in the INI file "Car Configurations".
// GLOBAL: SPEL 0x004f38b0
const char* g_typesSection = "Connected Object Types";

// GLOBAL: SPEL 0x004f38b4
const char* g_typesCountKey = "Count";

// The parts of each car, in the same file: the name of the car and the numbers of the types.
// GLOBAL: SPEL 0x004f38b8
const char* g_partsSection = "Connected Object Assignments";

// GLOBAL: SPEL 0x004f38bc
const char* g_partsCountKey = "Count";

// GLOBAL: SPEL 0x0051969c
ConnectedTypes* g_connectedTypes = 0;

// SYNTHETIC: SPEL 0x0041afd0
// $CRT_CPP_Initializer

// Keeps an object at its place on the object it is connected to.
// FUNCTION: SPEL 0x00419de0
int FollowConnected(int object)
{
    int parent = g_objects[object].m_parent;
    int first = g_objects[parent].m_type;
    int type = g_objects[object].m_type;
    g_objectTypes[g_objects[object].m_type].m_angle = g_objectTypes[first].m_angle;
    g_objects[object].m_chunk = g_objects[parent].m_chunk;
    int parentType = g_objects[parent].m_type;
    g_objectTypes[type].m_matrix = g_objectTypes[parentType].m_matrix;
    Vector3 offset =
        RotateVector(g_objectTypes[g_objects[object].m_type].m_position, g_objectTypes[parentType].m_matrix);
    g_objectTypes[type].m_matrix._41 += offset.x;
    g_objectTypes[type].m_matrix._42 += offset.y;
    g_objectTypes[type].m_matrix._43 += offset.z;
    return 1;
}

// FUNCTION: SPEL 0x00419ef0
ConnectedType::ConnectedType()
{
    m_type = -1;
    m_name = g_noName;
}

// FUNCTION: SPEL 0x0041a010
ConnectedType::~ConnectedType()
{
}

// FUNCTION: SPEL 0x0041a050
void ConnectedType::SetName(const std::string& name)
{
    m_name = name;
    m_type = g_animSystem.Find(name.c_str());
}

// FUNCTION: SPEL 0x0041a190
bool ConnectedType::SetType(int type)
{
    if (type < 0)
        return false;
    m_type = type;
    return true;
}

// FUNCTION: SPEL 0x0041a1b0
void ConnectedType::SetOffset(const Vector3& offset)
{
    m_offset = offset;
}

// FUNCTION: SPEL 0x0041a1d0
void ConnectedType::SetDamageLimit(int value)
{
    m_damageLimit = value;
}

// FUNCTION: SPEL 0x0041a1e0
std::string* ConnectedType::GetName()
{
    if (m_type != -1)
        return &m_name;
    return 0;
}

// FUNCTION: SPEL 0x0041a1f0
int ConnectedType::GetType()
{
    return m_type;
}

// FUNCTION: SPEL 0x0041a200
Vector3 ConnectedType::GetOffset()
{
    Vector3 zero;
    zero.x = 0.0f;
    zero.y = 0.0f;
    zero.z = 0.0f;
    if (m_type != -1)
        return m_offset;
    return zero;
}

// FUNCTION: SPEL 0x0041a270
int ConnectedType::GetDamageLimit()
{
    return m_damageLimit;
}

// FUNCTION: SPEL 0x0041a280
ConnectedTypes::ConnectedTypes()
{
}

// FUNCTION: SPEL 0x0041a2a0
ConnectedTypes::~ConnectedTypes()
{
}

// FUNCTION: SPEL 0x0041a2b0
ConnectedTypes* GetConnectedTypes()
{
    if (!g_connectedTypes)
    {
        g_connectedTypes = new ConnectedTypes;
        if (!g_connectedTypes)
            FatalError("(%s):%d Could not create a connected object type manager", SOURCE, 374);
    }
    return g_connectedTypes;
}

// FUNCTION: SPEL 0x0041a340
void DeleteConnectedTypes()
{
    if (g_connectedTypes)
    {
        delete g_connectedTypes;
        g_connectedTypes = 0;
    }
}

// FUNCTION: SPEL 0x0041a370
void ConnectedTypes::SetName(int index, const std::string& name)
{
    if (index < 0 || index >= CONNECTED_TYPE_COUNT)
        FatalError(TOO_MANY, SOURCE, 422, CONNECTED_TYPE_COUNT);
    m_types[index].SetName(name);
}

// FUNCTION: SPEL 0x0041a3b0
void ConnectedTypes::SetOffset(int index, const Vector3& offset)
{
    if (index < 0 || index >= CONNECTED_TYPE_COUNT)
        FatalError(TOO_MANY, SOURCE, 449, CONNECTED_TYPE_COUNT);
    m_types[index].SetOffset(offset);
}

// FUNCTION: SPEL 0x0041a3f0
void ConnectedTypes::SetDamageLimit(int index, int value)
{
    if (index < 0 || index >= CONNECTED_TYPE_COUNT)
        FatalError(TOO_MANY, SOURCE, 475, CONNECTED_TYPE_COUNT);
    m_types[index].SetDamageLimit(value);
}

// FUNCTION: SPEL 0x0041a430
std::string* ConnectedTypes::GetName(int index)
{
    if (index < 0 || index >= CONNECTED_TYPE_COUNT)
        FatalError(TOO_MANY, SOURCE, 504, CONNECTED_TYPE_COUNT);
    return m_types[index].GetName();
}

// FUNCTION: SPEL 0x0041a470
int ConnectedTypes::GetType(int index)
{
    if (index < 0 || index >= CONNECTED_TYPE_COUNT)
        FatalError(TOO_MANY, SOURCE, 533, CONNECTED_TYPE_COUNT);
    return m_types[index].GetType();
}

// FUNCTION: SPEL 0x0041a4b0
Vector3 ConnectedTypes::GetOffset(int index)
{
    if (index < 0 || index >= CONNECTED_TYPE_COUNT)
        FatalError(TOO_MANY, SOURCE, 562, CONNECTED_TYPE_COUNT);
    return m_types[index].GetOffset();
}

// FUNCTION: SPEL 0x0041a510
int ConnectedTypes::GetDamageLimit(int index)
{
    if (index < 0 || index >= CONNECTED_TYPE_COUNT)
        FatalError(TOO_MANY, SOURCE, 591, CONNECTED_TYPE_COUNT);
    return m_types[index].GetDamageLimit();
}

// The check lets one index too many through.
// FUNCTION: SPEL 0x0041a550
bool ConnectedTypes::IsUsed(int index)
{
    if (index < 0 || index > CONNECTED_TYPE_COUNT)
        FatalError("(%s):%d Illegal type entry (%d) checked for its existence", SOURCE, 620, index);
    if (m_types[index].GetType() == -1)
        return false;
    return true;
}

// FUNCTION: SPEL 0x0041a590
bool ConnectedTypes::ReadTypes()
{
    set_ini_filename(g_configFiles.Find("Car Configurations")->c_str());
    int count = read_ini_value_setting(g_typesSection, g_typesCountKey);
    if (count > CONNECTED_TYPE_COUNT)
        FatalError("(%s):%d Too many (%d) connected object types specified, max is %d", SOURCE, 662, count,
                   CONNECTED_TYPE_COUNT);
    for (int i = 0; i < count; i++)
    {
        char key[4];
        char line[256];
        sprintf(key, "%d", i);
        read_ini_string_setting(g_typesSection, key, line, 255);
        if (get_ini_arguments_online(line, 0) != 5)
            FatalError("(%s):%d Illegal description of connected object types in %s", SOURCE, 679,
                       g_configFiles.Find("Car Configurations")->c_str());
        char name[64];
        get_ini_argument_string(0, name, 63);
        m_types[i].SetName(name);
        Vector3 offset;
        ReadFloatArgument(1, &offset.x);
        ReadFloatArgument(2, &offset.y);
        ReadFloatArgument(3, &offset.z);
        m_types[i].SetOffset(offset);
        m_types[i].SetDamageLimit(get_ini_argument_value(4));
    }
    return true;
}

// Makes an object of a type and hangs it on another one, behind what already follows that one. When
// nothing does, the other object does not know the new one. The parentheses around the turn speed give the
// order of the original.
// FUNCTION: SPEL 0x0041a7e0
void ConnectedTypes::AddPart(int object, int index, int (*handler)(int))
{
    Vector3 angle(0.0f, 0.0f, 0.0f);
    ConnectedTypes* types = GetConnectedTypes();
    if (types->IsUsed(index))
    {
        Vector3 position = types->GetOffset(index);
        int type = types->GetType(index);
        int part;
        if (handler)
            part = CreateObjectFromList(position, angle, type, 0, handler, 0, 0, 0);
        else
            part = CreateObjectFromList(position, angle, type, 0, FollowConnected, 0, 0, 0);
        g_objects[part].m_chunk = g_objects[object].m_chunk;
        g_objects[part].m_isAlwaysHandled = 1;
        int last = object;
        while (g_objects[last].m_trailer != -1)
            last = g_objects[last].m_trailer;
        if (last != object)
            g_objects[last].m_trailer = part;
        g_objects[part].m_parent = object;
        Object& connected = g_objects[part];
        connected.m_gravity = (float)types->GetDamageLimit(index); // here: how much damage it can take
        SetObjectBody(part, g_objects[part].GetVelocity(), (g_objects[part].m_turnSpeed), LOOSE_MASS, 0.2f, 5.0f,
                      5.0f);
        AddMovingObject(part);
        g_objects[part].m_flags |= 8;
    }
}

// Adds the parts that the INI file gives a car. Of each line only 63 characters are read.
// FUNCTION: SPEL 0x0041a990
void ConnectedTypes::AddParts(int object, std::string name, int (*handler)(int))
{
    char key[4];
    char word[64];
    char line[256];
    set_ini_filename(g_configFiles.Find("Car Configurations")->c_str());
    int count = read_ini_value_setting(g_partsSection, g_partsCountKey);
    if (count == 0)
        return;
    int i = 0;
    sprintf(key, "%d", i);
    read_ini_string_setting(g_partsSection, key, line, sizeof(word) - 1);
    int arguments = get_ini_arguments_online(line, 0);
    get_ini_argument_string(0, word, sizeof(word) - 1);
    while (_strcmpi(name.c_str(), word) != 0 && i < count)
    {
        i++;
        sprintf(key, "%d", i);
        read_ini_string_setting(g_partsSection, key, line, sizeof(word) - 1);
        arguments = get_ini_arguments_online(line, 0);
        get_ini_argument_string(0, word, sizeof(word) - 1);
    }
    if (i == count)
        return;
    int parts = arguments - 1;
    for (int j = 0; j < parts; j++)
    {
        int index = get_ini_argument_value(j + 1);
        AddPart(object, index, handler);
    }
}

// FUNCTION: SPEL 0x0041ab60
void ConnectedTypes::Close()
{
    DeleteConnectedTypes();
}

// The constructor of the vector gives other code.
inline Vector3 MakeVector(float value)
{
    Vector3 result;
    result.z = value;
    result.y = value;
    result.x = value;
    return result;
}

// Moves a part of a car. It hangs on the car until that is hit and has more damage than the part can take. Then
// it falls off, bounces on the road and spins while it is high enough. The extra parentheses, the cast and the
// references give the code of the original.
// FUNCTION: SPEL 0x0041ab70
int HandlePart(int object)
{
    Triangle unused; // also in the original
    int parent = g_objects[object].m_parent;
    int record = FindAiRecord(parent);
    int damage, chunk;
    if (record == -1)
        damage = g_playerDamage;
    else
        damage = g_aiRecords[record].m_damage;
    if (g_objects[object].m_parent == -1)
    {
        g_objects[object].GetVelocity().y += ((g_timing.GetElapsed()) * LOOSE_FALL);
        float& y = g_objectTypes[g_objects[object].m_type].m_position.y;
        y += g_timing.GetElapsed() * g_objects[object].m_upSpeed;
        int& place = g_objects[object].m_chunk;
        place = g_road.FindChunk(g_objects[object].m_chunk, g_objectTypes[g_objects[object].m_type].m_position);
        chunk = g_objects[object].m_chunk;
        int index, kind, triangle;
        FindGroundTriangle(&chunk, 1, g_objectTypes[g_objects[object].m_type].m_position, &index, &kind, &triangle);
        float height = (g_chunks[chunk].GetTriangleHeight(g_objectTypes[g_objects[object].m_type].m_position, kind,
                                                          triangle));
        if (LOOSE_SPIN_HEIGHT + height < g_objectTypes[g_objects[object].m_type].m_position.y)
            g_objects[object].GetTurnSpeed() = MakeVector(LOOSE_SPIN);
        else
            g_objects[object].GetTurnSpeed() -= g_objects[object].GetTurnSpeed() * g_timing.GetElapsed();
        if (height > g_objectTypes[g_objects[object].m_type].m_position.y)
        {
            g_objectTypes[g_objects[object].m_type].m_position.y = height;
            g_objects[object].m_upSpeed = -(LOOSE_BOUNCE * g_objects[object].m_upSpeed);
            g_objects[object].m_sideSpeed = LOOSE_FRICTION * g_objects[object].m_sideSpeed;
            g_objects[object].m_speed = LOOSE_FRICTION * g_objects[object].m_speed;
        }
    }
    else if (g_objects[parent].m_isHit != 0 && (double)damage > g_objects[object].m_gravity)
    {
        int parentType = g_objects[parent].m_type;
        int type = g_objects[object].m_type;
        ObjectType& objectType = g_objectTypes[type];
        objectType.m_position = RotateVector(g_objectTypes[g_objects[object].m_type].m_position,
                                             g_objectTypes[parentType].m_matrix);
        g_objectTypes[g_objects[object].m_type].m_position += g_objectTypes[g_objects[parent].m_type].m_position;
        g_objects[object].m_speed = LOOSE_SPEED * g_objects[parent].m_speed;
        g_objects[object].m_sideSpeed = LOOSE_SIDE_SPEED * g_objects[parent].m_sideSpeed;
        g_objects[object].m_upSpeed = 0.0f;
        g_objects[object].m_parent = -1;
        return 1;
    }
    else
        FollowConnected(object);
    return 1;
}

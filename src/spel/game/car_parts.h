// Objects that are connected to a car. Defined in car_parts.cpp; the names are ours.
#ifndef CAR_PARTS_H
#define CAR_PARTS_H

#include <string>

#include "../engine/vector.h"

const int CONNECTED_TYPE_COUNT = 100;

class ConnectedType
{
public:
    ConnectedType();
    ~ConnectedType();

    void SetName(const std::string& name);
    bool SetType(int type);
    void SetOffset(const Vector3& offset);
    void SetDamageLimit(int value);
    std::string* GetName();
    int GetType();
    Vector3 GetOffset();
    int GetDamageLimit();

    int m_type; // -1 when the entry is free
    std::string m_name;
    Vector3 m_offset;
    int m_damageLimit;
};

class ConnectedTypes
{
public:
    ConnectedTypes();
    ~ConnectedTypes();

    void SetName(int index, const std::string& name);
    void SetOffset(int index, const Vector3& offset);
    void SetDamageLimit(int index, int value);
    std::string* GetName(int index);
    int GetType(int index);
    Vector3 GetOffset(int index);
    int GetDamageLimit(int index);
    bool IsUsed(int index);
    bool ReadTypes();
    void AddPart(int object, int index, int (*handler)(int));         // 0x0041a7e0
    void AddParts(int object, std::string name, int (*handler)(int)); // 0x0041a990
    void Close();

    ConnectedType m_types[CONNECTED_TYPE_COUNT];
};

ConnectedTypes* GetConnectedTypes();
int HandlePart(int object);       // 0x0041ab70
int UpdateSuspension(int object); // 0x0041ba00

#endif

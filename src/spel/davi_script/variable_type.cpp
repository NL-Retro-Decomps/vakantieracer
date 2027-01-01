// The types of the variables and functions of a script.
// The original has no path of this file; its name and all the names in it are ours.
#include "stream.h"
#include "symbol.h"

// FUNCTION: SPEL 0x004a8950
bool operator==(const ScriptVariableType& left, const ScriptVariableType& right)
{
    return left.m_base == right.m_base && left.m_class == right.m_class;
}

// The value that a variable of this type starts with. The original makes an object of the text "",
// which was probably meant to be a string.
// FUNCTION: SPEL 0x004a8980
ScriptValue ScriptVariableType::GetDefault() const
{
    switch (m_base)
    {
    case SCRIPT_STRING:
        return ScriptValue("");
    case SCRIPT_DOUBLE:
        return ScriptValue(0.0);
    case SCRIPT_OBJECT:
        return ScriptValue((const void*)0);
    case SCRIPT_VOID:
        return ScriptValue();
    default:
        return ScriptValue(0);
    }
}

// FUNCTION: SPEL 0x004a8a20
std::string GetTypeName(ScriptType type)
{
    switch (type)
    {
    case SCRIPT_STRING:
        return "String";
    case SCRIPT_DOUBLE:
        return "Double";
    case SCRIPT_INT:
        return "Int";
    case SCRIPT_VOID:
        return "Void";
    default:
        return "";
    }
}

// That this file has the next two is a guess: Read and Write below have a copy of their code, and every other file calls
// them. The linker kept WriteOperator and ReadOperator (binary_instruction.cpp), which are the same.
void WriteType(std::ostream& out, ScriptType type)
{
    out.put(type);
}

void ReadType(std::istream& in, ScriptType& type)
{
    type = (ScriptType)in.get();
}

// FUNCTION: SPEL 0x004a8b90
std::string ScriptVariableType::GetName() const
{
    switch (m_base)
    {
    case SCRIPT_DOUBLE:
    case SCRIPT_INT:
    case SCRIPT_STRING:
    case SCRIPT_VOID:
        return GetTypeName(m_base);
    case SCRIPT_OBJECT:
        return m_class == 0 ? "NIL" : m_class->GetName();
    default:
        return "";
    }
}

// FUNCTION: SPEL 0x004a8d30
void ScriptVariableType::Read(std::istream& in, ScriptLinks& links)
{
    ReadType(in, m_base);
    ReadLink(in, &m_class, links);
}

// FUNCTION: SPEL 0x004a8d60
void ScriptVariableType::Write(std::ostream& out) const
{
    WriteType(out, m_base);
    WriteLink(out, m_class);
}

// FUNCTION: SPEL 0x004a8d90
ScriptVariableType::ScriptVariableType() : m_class(0), m_base(SCRIPT_VOID)
{
}

// FUNCTION: SPEL 0x004a8da0
ScriptVariableType::ScriptVariableType(ScriptType base) : m_class(0), m_base(base)
{
}

// FUNCTION: SPEL 0x004a8dc0
std::ostream& operator<<(std::ostream& out, const ScriptVariableType& type)
{
    return out << type.GetName();
}

// SYNTHETIC: SPEL 0x004a8e50
// $CRT_CPP_Initializer

// Reads, writes and prints the values of a script.
// The original has no path of this file; its name and all the names in it are ours.
#include "stream.h"
#include "value.h"

// FUNCTION: SPEL 0x004a9ee0
std::ostream& operator<<(std::ostream& out, const ScriptValue& value)
{
    switch (value.m_type)
    {
    case SCRIPT_INT:
        return out << value.m_int;
    case SCRIPT_STRING:
        return out << "\"" << *value.m_string << "\"";
    case SCRIPT_DOUBLE:
        return out << value.m_double;
    case SCRIPT_OBJECT:
        return out << "(Obj " << value.m_object << ")";
    case SCRIPT_VOID:
        return out << "<void>";
    default:
        return out;
    }
}

// The address of an object means nothing in a file, so a 0 takes its place.
// FUNCTION: SPEL 0x004a9fb0
void ScriptValue::Write(std::ostream& out) const
{
    WriteType(out, m_type);
    switch (m_type)
    {
    case SCRIPT_INT:
        WriteInt(out, m_int);
        break;
    case SCRIPT_STRING:
        WriteString(out, *m_string);
        break;
    case SCRIPT_DOUBLE:
        WriteDouble(out, m_double);
        break;
    case SCRIPT_OBJECT:
        WriteInt(out, 0);
        break;
    }
}

// FUNCTION: SPEL 0x004aa030
void ScriptValue::Read(std::istream& in)
{
    std::string text;
    ReadType(in, m_type);
    switch (m_type)
    {
    case SCRIPT_INT:
        ReadInt(in, m_int);
        break;
    case SCRIPT_STRING:
        ReadString(in, text);
        m_string = new std::string(text);
        break;
    case SCRIPT_DOUBLE:
        ReadDouble(in, m_double);
        break;
    case SCRIPT_OBJECT:
        ReadObject(in, m_object);
        break;
    }
}

// FUNCTION: SPEL 0x004aa160
std::string ScriptValue::ToString() const
{
    switch (m_type)
    {
    case SCRIPT_INT:
        return FormatScriptText("%d", m_int);
    case SCRIPT_STRING:
        return *m_string;
    case SCRIPT_DOUBLE:
        return FormatScriptText("%lf", m_double);
    case SCRIPT_OBJECT:
        return FormatScriptText("OBJ %p", m_object);
    case SCRIPT_VOID:
        return FormatScriptText("<void>");
    default:
        return "";
    }
}

// SYNTHETIC: SPEL 0x004aa7a0
// $CRT_CPP_Initializer

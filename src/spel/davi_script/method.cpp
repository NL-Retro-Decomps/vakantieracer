// The methods of the classes of a script.
// The original has no path of this file; its name and all the names in it are ours.
#include "function.h"
#include "stream.h"

// The original has the code of the first two cases twice as well.
// FUNCTION: SPEL 0x004a8e70
std::string ScriptMethod::GetFullName() const
{
    switch (m_parent->m_tag)
    {
    case TAG_NATIVE_VARIABLE:
        return m_parent->GetName() + "." + m_name;
    case TAG_CLASS:
        return m_parent->GetName() + "." + m_name;
    default:
        return m_name;
    }
}

// FUNCTION: SPEL 0x004a9010
std::ostream& ScriptMethod::Print(std::ostream& out) const
{
    return out << GetFullName() << "(" << m_parameters << ")\n" << m_variables << m_code;
}

// FUNCTION: SPEL 0x004a90f0
ScriptMethod::ScriptMethod(std::istream& in, ScriptLinks& links, ScriptSymbol* parent, short index)
    : CodeFunction(TAG_METHOD)
{
    CodeFunction::Read(in, links, parent, index);
}

// SYNTHETIC: SPEL 0x004a9690
// $CRT_CPP_Initializer

// The constants of a script.
// The original has no path of this file; its name and all the names in it are ours.
#include "stream.h"
#include "variable.h"
#include "warning.h"

// FUNCTION: SPEL 0x004ad210
void ScriptConstant::Write(std::ostream& out) const
{
    ScriptSymbol::Write(out);
    m_value.Write(out);
}

// It is inline because the constructor has this code in it and not a call.
// FUNCTION: SPEL 0x004ad230
inline void ScriptConstant::Read(std::istream& in, ScriptLinks& links, ScriptSymbol* parent, short index)
{
    ScriptSymbol::Read(in, links, parent, index);
    m_value.Read(in);
}

// FUNCTION: SPEL 0x004ad260
std::ostream& ScriptConstant::Print(std::ostream& out) const
{
    return out << "Const " << GetType() << " " << GetName() << "=" << m_value << std::endl;
}

// FUNCTION: SPEL 0x004ad390
std::string ScriptConstant::Check() const
{
    return m_used ? "" : GetWarning(1, "%sconst %s not used", GetPath().c_str(), m_name.c_str());
}

// FUNCTION: SPEL 0x004ad560
ScriptConstant::ScriptConstant(std::istream& in, ScriptLinks& links, ScriptSymbol* parent, short index)
    : ScriptVariable(TAG_CONSTANT)
{
    Read(in, links, parent, index);
}

// FUNCTION: SPEL 0x004ad690
void ScriptConstant::Push(ScriptFrame& frame)
{
    frame.m_stack->Push(m_value);
}

// Nothing changes a constant, so the next three are empty. The original has these two at 0x0049e040 and
// 0x004aac10, where the linker kept one empty function for everything with as many arguments.
void ScriptConstant::Pop(ScriptFrame&)
{
}

void ScriptConstant::Set(ScriptFrame&, const ScriptValue&)
{
}

// FUNCTION: SPEL 0x004ad6b0
void ScriptConstant::Update(int, ScriptFrame&, const ScriptValue&)
{
}

// SYNTHETIC: SPEL 0x004ad6c0
// $CRT_CPP_Initializer

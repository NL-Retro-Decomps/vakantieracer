// The instruction that takes a value off the stack.
// The original has no path of this file; its name and all the names in it are ours.
#include "instruction.h"
#include "stream.h"

// FUNCTION: SPEL 0x004afaf0
void PopInstruction::Write(std::ostream& out) const
{
    ScriptInstruction::Write(out);
    WriteType(out, m_type);
}

// FUNCTION: SPEL 0x004afb10
void PopInstruction::Read(std::istream& in, ScriptLinks& links)
{
    ScriptInstruction::Read(in, links);
    ReadType(in, m_type);
}

// FUNCTION: SPEL 0x004afb40
void PopInstruction::Execute(ScriptFrame& frame)
{
    frame.m_stack->Pop();
}

// FUNCTION: SPEL 0x004afb70
void PopInstruction::Describe(std::string& operation, std::string& operands) const
{
    operation = "POP";
    operands = GetTypeName(m_type);
}

// SYNTHETIC: SPEL 0x004afcf0
// $CRT_CPP_Initializer

// The instruction that puts the value of a variable on the stack.
// The original has no path of this file; its name and all the names in it are ours.
#include "instruction.h"

// FUNCTION: SPEL 0x004b0400
void PushVariableInstruction::Execute(ScriptFrame& frame)
{
    m_variable->Push(frame);
}

// FUNCTION: SPEL 0x004b0410
void PushVariableInstruction::Describe(std::string& operation, std::string& operands) const
{
    operation = "PUSHVAR";
    operands = m_variable->GetName();
}

// FUNCTION: SPEL 0x004b0590
PushVariableInstruction::PushVariableInstruction(std::istream& in, ScriptLinks& links)
    : ScriptInstruction(OPCODE_PUSH_VARIABLE)
{
    ScriptInstruction::Read(in, links);
    ReadLink(in, (ScriptSymbol**)&m_variable, links);
}

// The original has this at 0x004af4d0, as CallInstruction::Read.
void PushVariableInstruction::Read(std::istream& in, ScriptLinks& links)
{
    ScriptInstruction::Read(in, links);
    ReadLink(in, (ScriptSymbol**)&m_variable, links);
}

// FUNCTION: SPEL 0x004b0600
void PushVariableInstruction::Write(std::ostream& out) const
{
    ScriptInstruction::Write(out);
    WriteLink(out, m_variable);
}

// SYNTHETIC: SPEL 0x004b0620
// $CRT_CPP_Initializer

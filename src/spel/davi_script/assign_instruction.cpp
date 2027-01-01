// The instruction that changes a variable.
// The original has no path of this file; its name and all the names in it are ours.
#include "instruction.h"
#include "stream.h"

// FUNCTION: SPEL 0x004aed20
void AssignInstruction::Execute(ScriptFrame& frame)
{
    if (m_operator != OPERATOR_ASSIGN)
        m_variable->Update(m_operator, frame, m_value);
    else if (m_value.IsVoid())
        m_variable->Pop(frame);
    else
        m_variable->Set(frame, m_value);
}

// FUNCTION: SPEL 0x004aed80
void AssignInstruction::Describe(std::string& operation, std::string& operands) const
{
    if (m_operator == OPERATOR_ASSIGN)
        operation = "ASSIGN";
    else
        operation = "UPDATE " + GetOperatorName(m_operator);
    operands = m_variable->GetName() + ", " + (m_value.IsVoid() ? "(POP)" : m_value.ToString());
}

// FUNCTION: SPEL 0x004af010
void AssignInstruction::Write(std::ostream& out) const
{
    ScriptInstruction::Write(out);
    WriteOperator(out, m_operator);
    m_value.Write(out);
    WriteLink(out, m_variable);
}

// FUNCTION: SPEL 0x004af050
void AssignInstruction::Read(std::istream& in, ScriptLinks& links)
{
    ScriptInstruction::Read(in, links);
    ReadOperator(in, m_operator);
    m_value.Read(in);
    ReadLink(in, (ScriptSymbol**)&m_variable, links);
}

// FUNCTION: SPEL 0x004af090
AssignInstruction::AssignInstruction(std::istream& in, ScriptLinks& links) : ScriptInstruction(OPCODE_ASSIGN)
{
    ScriptInstruction::Read(in, links);
    ReadOperator(in, m_operator);
    m_value.Read(in);
    ReadLink(in, (ScriptSymbol**)&m_variable, links);
}

// SYNTHETIC: SPEL 0x004af130
// $CRT_CPP_Initializer

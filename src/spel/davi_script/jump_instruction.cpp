// The instruction that jumps to another one or ends the function.
// The original has no path of this file; its name and all the names in it are ours.
#include "instruction.h"
#include "stream.h"

enum JumpCondition
{
    JUMP_ALWAYS,
    JUMP_IF_FALSE,
    JUMP_IF_TRUE
};

// Describe calls it, but only gets the code of the original when this is inline.
// FUNCTION: SPEL 0x004ae3f0
inline std::string GetConditionName(int condition)
{
    switch (condition)
    {
    case JUMP_ALWAYS:
        return "";
    case JUMP_IF_FALSE:
        return " Z";
    case JUMP_IF_TRUE:
        return " NZ";
    default:
        return "";
    }
}

// A guess: Write only gets the code of the original with a function for this, as the other two enums have.
inline void WriteCondition(std::ostream& out, int condition)
{
    out.put(condition);
}

// FUNCTION: SPEL 0x004ae520
void JumpInstruction::Write(std::ostream& out) const
{
    ScriptInstruction::Write(out);
    WriteCondition(out, m_condition);
    WriteOperator(out, m_operator);
    WriteType(out, m_type);
    WriteInt(out, m_target);
}

// FUNCTION: SPEL 0x004ae560
void JumpInstruction::Read(std::istream& in, ScriptLinks& links)
{
    ScriptInstruction::Read(in, links);
    m_condition = in.get();
    ReadOperator(in, m_operator);
    ReadType(in, m_type);
    ReadInt(in, m_target);
}

// The condition is a comparison of two values on the stack or, without a type, a number on it.
inline bool JumpInstruction::Test(ScriptFrame& frame) const
{
    if (m_type != SCRIPT_VOID)
        return frame.m_stack->Compare(m_type, m_operator);
    else
        return frame.m_stack->PopInt() != 0;
}

// FUNCTION: SPEL 0x004ae5b0
void JumpInstruction::Execute(ScriptFrame& frame)
{
    switch (m_condition)
    {
    case JUMP_IF_TRUE:
        if (Test(frame))
            frame.m_next = m_target;
        break;
    case JUMP_IF_FALSE:
        if (!Test(frame))
            frame.m_next = m_target;
        break;
    case JUMP_ALWAYS:
        frame.m_next = m_target;
        break;
    }
}

// FUNCTION: SPEL 0x004ae650
void JumpInstruction::Describe(std::string& operation, std::string& operands) const
{
    if (m_target == JUMP_RETURN)
    {
        if (m_type != SCRIPT_VOID)
            operation = "RET" + GetConditionName(m_condition) + " " + GetOperatorName(m_operator) + ", " +
                        GetTypeName(m_type);
        else
            operation = "RET " + GetConditionName(m_condition);
        operands = "";
    }
    else
    {
        if (m_type != SCRIPT_VOID)
            operation = "JP " + GetConditionName(m_condition) + " " + GetOperatorName(m_operator) + ", " +
                        GetTypeName(m_type);
        else
            operation = "JP " + GetConditionName(m_condition);
        operands = FormatInt(m_target);
    }
}

// SYNTHETIC: SPEL 0x004aeaf0
// $CRT_CPP_Initializer

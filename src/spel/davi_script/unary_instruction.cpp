// The instruction that works on the one value on top of the stack.
// The original has no path of this file; its name and all the names in it are ours.
#include "instruction.h"
#include "stream.h"

enum UnaryOperator
{
    UNARY_NEGATE,
    UNARY_NOT,
    UNARY_INT_TO_DOUBLE
};

// Describe calls it, but only gets the code of the original when this is inline.
// FUNCTION: SPEL 0x004af6c0
inline std::string GetUnaryOperatorName(int operation)
{
    switch (operation)
    {
    case UNARY_NEGATE:
        return "NEG";
    case UNARY_NOT:
        return "NOT";
    case UNARY_INT_TO_DOUBLE:
        return "CAST I->D";
    default:
        return "";
    }
}

// A guess: Write only gets the code of the original with a function for this, as the other two enums have.
inline void WriteUnaryOperator(std::ostream& out, int operation)
{
    out.put(operation);
}

// BinaryInstruction has the same Write and Read. The linker kept these for both classes, so the other
// two are only declared.
// FUNCTION: SPEL 0x004af7f0
void UnaryInstruction::Write(std::ostream& out) const
{
    ScriptInstruction::Write(out);
    WriteUnaryOperator(out, m_operator);
    WriteType(out, m_type);
}

// FUNCTION: SPEL 0x004af820
void UnaryInstruction::Read(std::istream& in, ScriptLinks& links)
{
    ScriptInstruction::Read(in, links);
    m_operator = in.get();
    ReadType(in, m_type);
}

// FUNCTION: SPEL 0x004af850
void UnaryInstruction::Execute(ScriptFrame& frame)
{
    switch (m_operator)
    {
    case UNARY_NEGATE:
        if (m_type == SCRIPT_INT)
            frame.m_stack->Push(ScriptStackValue(-frame.m_stack->PopInt()));
        else
            frame.m_stack->Push(ScriptStackValue(-frame.m_stack->PopDouble()));
        break;
    case UNARY_NOT:
        frame.m_stack->Push(ScriptStackValue(!frame.m_stack->PopInt()));
        break;
    case UNARY_INT_TO_DOUBLE:
        frame.m_stack->Push(ScriptStackValue((double)frame.m_stack->PopInt()));
        break;
    }
}

// FUNCTION: SPEL 0x004af9a0
void UnaryInstruction::Describe(std::string& operation, std::string& operands) const
{
    operation = "UNOP " + GetUnaryOperatorName(m_operator);
    operands = GetTypeName(m_type);
}

// SYNTHETIC: SPEL 0x004afad0
// $CRT_CPP_Initializer

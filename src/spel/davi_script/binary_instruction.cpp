// The instruction that works on the two values on top of the stack.
// The original has no path of this file; its name and all the names in it are ours.
#include "instruction.h"
#include "stream.h"

// FUNCTION: SPEL 0x004afd10
BinaryInstruction::BinaryInstruction(std::istream& in, ScriptLinks& links) : ScriptInstruction(OPCODE_BINARY)
{
    ScriptInstruction::Read(in, links);
    ReadOperator(in, m_operator);
    ReadType(in, m_type);
}

// With /Ob2 the constructor gets a copy of ReadOperator. For the type it calls a function with the same code, so that one
// is in another file (ReadType), and the linker kept only one of the two. WriteOperator and WriteType are the same.
// FUNCTION: SPEL 0x004afd80
void WriteOperator(std::ostream& out, int operation)
{
    out.put(operation);
}

// FUNCTION: SPEL 0x004afd90
void ReadOperator(std::istream& in, int& operation)
{
    operation = in.get();
}

// The original has these two at 0x004af7f0 and 0x004af820, as those of UnaryInstruction.
void BinaryInstruction::Write(std::ostream& out) const
{
    ScriptInstruction::Write(out);
    WriteOperator(out, m_operator);
    WriteType(out, m_type);
}

void BinaryInstruction::Read(std::istream& in, ScriptLinks& links)
{
    ScriptInstruction::Read(in, links);
    ReadOperator(in, m_operator);
    ReadType(in, m_type);
}

// The function only matches with the cast to the enum and with the default that does nothing.
// FUNCTION: SPEL 0x004afda0
std::string GetOperatorName(int operation)
{
    switch ((ScriptOperator)operation)
    {
    case OPERATOR_ADD:
        return "+";
    case OPERATOR_MULTIPLY:
        return "*";
    case OPERATOR_SUBTRACT:
        return "-";
    case OPERATOR_DIVIDE:
        return "/";
    case OPERATOR_GREATER_EQUAL:
        return ">=";
    case OPERATOR_LESS_EQUAL:
        return "<=";
    case OPERATOR_GREATER:
        return ">";
    case OPERATOR_LESS:
        return "<";
    case OPERATOR_EQUAL:
        return "==";
    case OPERATOR_NOT_EQUAL:
        return "<>";
    case OPERATOR_OR:
        return "OR";
    case OPERATOR_AND:
        return "AND";
    case OPERATOR_MOD:
        return "MOD";
    case OPERATOR_DIV:
        return "DIV";
    case OPERATOR_POWER:
        return "^";
    case OPERATOR_NONE:
        return "<No op>";
    default:
        break;
    }
    return "";
}

// FUNCTION: SPEL 0x004b01f0
void BinaryInstruction::Describe(std::string& operation, std::string& operands) const
{
    operation = "BINOP " + GetOperatorName(m_operator);
    operands = GetTypeName(m_type);
}

// FUNCTION: SPEL 0x004b03c0
void BinaryInstruction::Execute(ScriptFrame& frame)
{
    frame.m_stack->Calculate(m_type, m_operator);
}

// SYNTHETIC: SPEL 0x004b03e0
// $CRT_CPP_Initializer

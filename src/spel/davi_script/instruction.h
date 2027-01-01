// The instructions of a compiled script. The names are ours.
#ifndef DAVI_SCRIPT_INSTRUCTION_H
#define DAVI_SCRIPT_INSTRUCTION_H

#include "links.h"
#include "stack.h"
#include "symbol.h"
#include "variable.h"

class ScriptFunction;

enum ScriptOpcode
{
    OPCODE_JUMP,
    OPCODE_CALL,
    OPCODE_PUSH_CONSTANT,
    OPCODE_POP,
    OPCODE_PUSH_VARIABLE,
    OPCODE_ASSIGN,
    OPCODE_BINARY,
    OPCODE_UNARY
};

// The operators of a script. They also say how an assignment changes a variable: OPERATOR_ADD is
// +=, OPERATOR_ASSIGN a plain =.
enum ScriptOperator
{
    OPERATOR_NONE,
    OPERATOR_ADD,
    OPERATOR_MULTIPLY,
    OPERATOR_SUBTRACT,
    OPERATOR_DIVIDE,
    OPERATOR_GREATER_EQUAL,
    OPERATOR_LESS_EQUAL,
    OPERATOR_GREATER,
    OPERATOR_LESS,
    OPERATOR_EQUAL,
    OPERATOR_NOT_EQUAL,
    OPERATOR_OR,
    OPERATOR_AND,
    OPERATOR_ASSIGN = 14,
    OPERATOR_MOD,
    OPERATOR_DIV,
    OPERATOR_POWER
};

// VTABLE: SPEL 0x004e1260
class ScriptInstruction
{
public:
    ScriptInstruction(int opcode) { m_opcode = opcode; }
    // FUNCTION: SPEL 0x004ab260
    ~ScriptInstruction() {}

    virtual void Execute(ScriptFrame& frame) = 0;
    virtual void Describe(std::string& operation, std::string& operands) const = 0;
    virtual void Write(std::ostream& out) const;             // 0x004ae3a0
    virtual void Read(std::istream& in, ScriptLinks& links); // 0x004ae3b0
    std::ostream& Print(std::ostream& out) const;            // 0x004ae250

private:
    int m_opcode;
};

// The target of a jump that ends the function.
const int JUMP_RETURN = -2;

// VTABLE: SPEL 0x004e13c4
class JumpInstruction : public ScriptInstruction
{
public:
    JumpInstruction(std::istream& in, ScriptLinks& links) : ScriptInstruction(OPCODE_JUMP) { Read(in, links); }

    virtual void Execute(ScriptFrame& frame);                                   // 0x004ae5b0
    virtual void Describe(std::string& operation, std::string& operands) const; // 0x004ae650
    virtual void Write(std::ostream& out) const;                                // 0x004ae520
    virtual void Read(std::istream& in, ScriptLinks& links);                    // 0x004ae560

private:
    bool Test(ScriptFrame& frame) const;

    int m_condition;
    int m_operator;
    ScriptType m_type; // void: a number on the stack is the condition
    int m_target;
};

// VTABLE: SPEL 0x004e1270
class PushConstantInstruction : public ScriptInstruction
{
public:
    PushConstantInstruction(std::istream& in, ScriptLinks& links) : ScriptInstruction(OPCODE_PUSH_CONSTANT)
    {
        Read(in, links);
    }

    virtual void Execute(ScriptFrame& frame);                                   // 0x004aeb60
    virtual void Describe(std::string& operation, std::string& operands) const; // 0x004aeb80
    virtual void Write(std::ostream& out) const;                                // 0x004aeb10
    virtual void Read(std::istream& in, ScriptLinks& links);                    // 0x004aeb30

private:
    ScriptValue m_value;
};

// VTABLE: SPEL 0x004e13d8
class AssignInstruction : public ScriptInstruction
{
public:
    AssignInstruction(std::istream& in, ScriptLinks& links);                    // 0x004af090
    virtual void Execute(ScriptFrame& frame);                                   // 0x004aed20
    virtual void Describe(std::string& operation, std::string& operands) const; // 0x004aed80
    virtual void Write(std::ostream& out) const;                                // 0x004af010
    virtual void Read(std::istream& in, ScriptLinks& links);                    // 0x004af050

private:
    int m_operator;
    ScriptValue m_value; // void: the value on the stack
    ScriptVariable* m_variable;
};

// VTABLE: SPEL 0x004e13b4
class CallInstruction : public ScriptInstruction
{
public:
    CallInstruction(std::istream& in, ScriptLinks& links) : ScriptInstruction(OPCODE_CALL) { Read(in, links); }

    virtual void Execute(ScriptFrame& frame);                                   // 0x004af500
    virtual void Describe(std::string& operation, std::string& operands) const; // 0x004af520
    virtual void Write(std::ostream& out) const;                                // 0x004b0600, shared
    virtual void Read(std::istream& in, ScriptLinks& links);                    // 0x004af4d0

private:
    ScriptFunction* m_function;
};

// VTABLE: SPEL 0x004e1394
class UnaryInstruction : public ScriptInstruction
{
public:
    UnaryInstruction(std::istream& in, ScriptLinks& links) : ScriptInstruction(OPCODE_UNARY) { Read(in, links); }

    virtual void Execute(ScriptFrame& frame);                                   // 0x004af850
    virtual void Describe(std::string& operation, std::string& operands) const; // 0x004af9a0
    virtual void Write(std::ostream& out) const;                                // 0x004af7f0
    virtual void Read(std::istream& in, ScriptLinks& links);                    // 0x004af820

private:
    int m_operator;
    ScriptType m_type;
};

// VTABLE: SPEL 0x004e13a4
class PopInstruction : public ScriptInstruction
{
public:
    PopInstruction(std::istream& in, ScriptLinks& links) : ScriptInstruction(OPCODE_POP) { Read(in, links); }

    virtual void Execute(ScriptFrame& frame);                                   // 0x004afb40
    virtual void Describe(std::string& operation, std::string& operands) const; // 0x004afb70
    virtual void Write(std::ostream& out) const;                                // 0x004afaf0
    virtual void Read(std::istream& in, ScriptLinks& links);                    // 0x004afb10

private:
    ScriptType m_type;
};

// VTABLE: SPEL 0x004e13ec
class BinaryInstruction : public ScriptInstruction
{
public:
    BinaryInstruction(std::istream& in, ScriptLinks& links);                    // 0x004afd10
    virtual void Execute(ScriptFrame& frame);                                   // 0x004b03c0
    virtual void Describe(std::string& operation, std::string& operands) const; // 0x004b01f0
    virtual void Write(std::ostream& out) const;                                // 0x004af7f0, shared
    virtual void Read(std::istream& in, ScriptLinks& links);                    // 0x004af820, shared

private:
    int m_operator;
    ScriptType m_type;
};

// VTABLE: SPEL 0x004e13fc
class PushVariableInstruction : public ScriptInstruction
{
public:
    PushVariableInstruction(std::istream& in, ScriptLinks& links);              // 0x004b0590
    virtual void Execute(ScriptFrame& frame);                                   // 0x004b0400
    virtual void Describe(std::string& operation, std::string& operands) const; // 0x004b0410
    virtual void Write(std::ostream& out) const;                                // 0x004b0600
    virtual void Read(std::istream& in, ScriptLinks& links);                    // 0x004af4d0, shared

private:
    ScriptVariable* m_variable;
};

class ScriptInstructionList : public std::vector<ScriptInstruction*>
{
public:
    ~ScriptInstructionList();                        // 0x004aaba0
    void Write(std::ostream& out) const;             // 0x004aa800
    void Read(std::istream& in, ScriptLinks& links); // 0x004aa850
    std::ostream& Print(std::ostream& out) const;    // 0x004aaa90
};

std::ostream& operator<<(std::ostream& out, const ScriptInstructionList& list); // 0x004aac00
ScriptInstruction* ReadInstruction(std::istream& in, ScriptLinks& links); // 0x004adf90
void WriteOperator(std::ostream& out, int operation);                     // 0x004afd80
void ReadOperator(std::istream& in, int& operation);                      // 0x004afd90
std::string GetOperatorName(int operation);                               // 0x004afda0

#endif

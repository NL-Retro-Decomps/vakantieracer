// The nodes of the tree that a script is parsed into. The names are ours.
#ifndef DAVI_SCRIPT_NODE_H
#define DAVI_SCRIPT_NODE_H

#include <ostream>
#include <string>

enum ScriptNodeType
{
    NODE_STATEMENT_LIST,
    NODE_EMPTY,
    NODE_FOR,
    NODE_DO,
    NODE_RETURN,
    NODE_IF,
    NODE_WHILE,
    NODE_ASSIGN,
    NODE_CALL_STATEMENT,
    NODE_UNARY,
    NODE_BINARY,
    NODE_CAST,
    NODE_CONSTANT,
    NODE_CALL_EXPRESSION,
    NODE_LVALUE,
    NODE_VARIABLE,
    NODE_DOT,
    NODE_EXPRESSION_LIST,
    NODE_CLASS_POINTER
};

// VTABLE: SPEL 0x004e122c
class ScriptNode
{
public:
    ~ScriptNode() {}

    virtual std::ostream& Print(std::ostream& out, int unknown) const; // 0x004a9a80

private:
    int m_type;
};

std::string GetNodeName(int type); // 0x004abc20

#endif

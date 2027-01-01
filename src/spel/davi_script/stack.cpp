// The stack of a running script. The original has no path of this file; its name and all the names
// in it are ours.
#include <math.h>
#include <stdlib.h>

#include "instruction.h"
#include "log.h"
#include "stack.h"

// The cast in this function and in Set avoids a temporary object, which the original does not make.
// FUNCTION: SPEL 0x004a5350
void ScriptStack::Push(const ScriptValue& value)
{
    m_values.push_back((const ScriptStackValue&)value);
}

// FUNCTION: SPEL 0x004a5560
ScriptStackValue ScriptStack::Pop()
{
    ScriptStackValue value = GetTop();
    m_values.pop_back();
    return value;
}

// FUNCTION: SPEL 0x004a5630
int ScriptStack::PopInt()
{
    ScriptStackValue value = Pop();
    return value.GetInt();
}

// FUNCTION: SPEL 0x004a5690
double ScriptStack::PopDouble()
{
    ScriptStackValue value = Pop();
    return value.GetDouble();
}

// FUNCTION: SPEL 0x004a56f0
const void* ScriptStack::PopObject()
{
    ScriptStackValue value = Pop();
    return value.GetObject();
}

// FUNCTION: SPEL 0x004a5750
std::string ScriptStack::PopString()
{
    ScriptStackValue value = Pop();
    return value.GetString();
}

// FUNCTION: SPEL 0x004a57c0
void ScriptStack::Clear()
{
    while (!m_values.empty())
        m_values.pop_back();
}

// FUNCTION: SPEL 0x004a5830
void ScriptStack::Shrink(unsigned int size)
{
    while (m_values.size() > size)
        m_values.pop_back();
}

// FUNCTION: SPEL 0x004a58b0
void ScriptStack::Set(int index, const ScriptValue& value)
{
    m_values.at(index) = (const ScriptStackValue&)value;
}

// FUNCTION: SPEL 0x004a5900
ScriptStackValue ScriptStack::Get(int index) const
{
    return m_values.at(index);
}

// FUNCTION: SPEL 0x004a59c0
ScriptStackValue ScriptStack::GetTop() const
{
    return m_values.at(m_values.size() - 1);
}

// FUNCTION: SPEL 0x004a5a90
void ScriptStack::PushArguments(const ScriptArgs& args)
{
    for (ScriptArgs::const_iterator arg = args.begin(); arg != args.end(); ++arg)
        m_values.push_back(*arg);
}

// FUNCTION: SPEL 0x004a5b10
void ScriptStack::Log(int count) const
{
    LogScript("Stack: size = %d\n", m_values.size());
    for (int i = 0; i < __min((unsigned int)count, m_values.size()); i++)
        LogScript("Stack [%d]: %s\n", m_values.size() - i, m_values.at(m_values.size() - i - 1).ToString().c_str());
}

// FUNCTION: SPEL 0x004a5df0
ScriptArgs ScriptStack::PopArguments(int count)
{
    ScriptArgs args;
    while (count--)
        args.AddFront(Pop());
    return args;
}

// Puts the outcome of an operator on the two values on the top of the stack in their place. An
// operator that the type does not have only takes the values off.
// FUNCTION: SPEL 0x004a5f00
void ScriptStack::Calculate(ScriptType type, int operation)
{
    std::string leftText;
    std::string rightText;
    switch (type)
    {
    case SCRIPT_STRING:
        rightText = PopString();
        leftText = PopString();
        switch (operation)
        {
        case OPERATOR_ADD:
            Push(ScriptStackValue(leftText + rightText));
            break;
        case OPERATOR_GREATER_EQUAL:
            Push(ScriptStackValue(leftText >= rightText));
            break;
        case OPERATOR_LESS_EQUAL:
            Push(ScriptStackValue(leftText <= rightText));
            break;
        case OPERATOR_GREATER:
            Push(ScriptStackValue(leftText > rightText));
            break;
        case OPERATOR_LESS:
            Push(ScriptStackValue(leftText < rightText));
            break;
        case OPERATOR_EQUAL:
            Push(ScriptStackValue(leftText == rightText));
            break;
        case OPERATOR_NOT_EQUAL:
            Push(ScriptStackValue(leftText != rightText));
            break;
        }
        break;
    case SCRIPT_DOUBLE:
    {
        double right = PopDouble();
        double left = PopDouble();
        switch (operation)
        {
        case OPERATOR_ADD:
            Push(ScriptStackValue(left + right));
            break;
        case OPERATOR_MULTIPLY:
            Push(ScriptStackValue(left * right));
            break;
        case OPERATOR_SUBTRACT:
            Push(ScriptStackValue(left - right));
            break;
        case OPERATOR_DIVIDE:
            Push(ScriptStackValue(left / right));
            break;
        case OPERATOR_GREATER_EQUAL:
            Push(ScriptStackValue(left >= right));
            break;
        case OPERATOR_LESS_EQUAL:
            Push(ScriptStackValue(left <= right));
            break;
        case OPERATOR_GREATER:
            Push(ScriptStackValue(left > right));
            break;
        case OPERATOR_LESS:
            Push(ScriptStackValue(left < right));
            break;
        case OPERATOR_EQUAL:
            Push(ScriptStackValue(left == right));
            break;
        case OPERATOR_NOT_EQUAL:
            Push(ScriptStackValue(left != right));
            break;
        case OPERATOR_POWER:
            Push(ScriptStackValue(pow(left, right)));
            break;
        case OPERATOR_MOD:
            Push(ScriptStackValue(left - (int)(left / right) * right));
            break;
        case OPERATOR_DIV:
            Push(ScriptStackValue((int)(left / right)));
            break;
        }
        break;
    }
    case SCRIPT_INT:
    {
        int right = PopInt();
        int left = PopInt();
        switch (operation)
        {
        case OPERATOR_ADD:
            Push(ScriptStackValue(left + right));
            break;
        case OPERATOR_MULTIPLY:
            Push(ScriptStackValue(left * right));
            break;
        case OPERATOR_SUBTRACT:
            Push(ScriptStackValue(left - right));
            break;
        case OPERATOR_DIVIDE:
            Push(ScriptStackValue(left / right));
            break;
        case OPERATOR_GREATER_EQUAL:
            Push(ScriptStackValue(left >= right));
            break;
        case OPERATOR_LESS_EQUAL:
            Push(ScriptStackValue(left <= right));
            break;
        case OPERATOR_GREATER:
            Push(ScriptStackValue(left > right));
            break;
        case OPERATOR_LESS:
            Push(ScriptStackValue(left < right));
            break;
        case OPERATOR_EQUAL:
            Push(ScriptStackValue(left == right));
            break;
        case OPERATOR_NOT_EQUAL:
            Push(ScriptStackValue(left != right));
            break;
        case OPERATOR_AND:
            Push(ScriptStackValue(left && right));
            break;
        case OPERATOR_OR:
            Push(ScriptStackValue(left || right));
            break;
        case OPERATOR_POWER:
            Push(ScriptStackValue((int)pow((double)left, (double)right)));
            break;
        case OPERATOR_MOD:
            Push(ScriptStackValue(left % right));
            break;
        case OPERATOR_DIV:
            Push(ScriptStackValue(left / right));
            break;
        }
        break;
    }
    }
}

// Compares the two values on the top of the stack and takes them off.
// FUNCTION: SPEL 0x004a6ca0
bool ScriptStack::Compare(ScriptType type, int operation)
{
    std::string leftText;
    std::string rightText;
    switch (type)
    {
    case SCRIPT_STRING:
        rightText = PopString();
        leftText = PopString();
        switch (operation)
        {
        case OPERATOR_GREATER_EQUAL:
            return leftText >= rightText;
        case OPERATOR_LESS_EQUAL:
            return leftText <= rightText;
        case OPERATOR_GREATER:
            return leftText > rightText;
        case OPERATOR_LESS:
            return leftText < rightText;
        case OPERATOR_EQUAL:
            return leftText == rightText;
        case OPERATOR_NOT_EQUAL:
            return leftText != rightText;
        }
        break;
    case SCRIPT_DOUBLE:
    {
        double right = PopDouble();
        double left = PopDouble();
        switch (operation)
        {
        case OPERATOR_ADD:
            return (left + right) != 0;
        case OPERATOR_MULTIPLY:
            return (left * right) != 0;
        case OPERATOR_SUBTRACT:
            return (left - right) != 0;
        case OPERATOR_DIVIDE:
            return (left / right) != 0;
        case OPERATOR_GREATER_EQUAL:
            return left >= right;
        case OPERATOR_LESS_EQUAL:
            return left <= right;
        case OPERATOR_GREATER:
            return left > right;
        case OPERATOR_LESS:
            return left < right;
        case OPERATOR_EQUAL:
            return left == right;
        case OPERATOR_NOT_EQUAL:
            return left != right;
        case OPERATOR_POWER:
            return pow(left, right) != 0;
        case OPERATOR_MOD:
            return (left - (int)(left / right) * right) != 0;
        case OPERATOR_DIV:
            return (int)(left / right) != 0;
        }
        break;
    }
    case SCRIPT_INT:
    {
        int right = PopInt();
        int left = PopInt();
        switch (operation)
        {
        case OPERATOR_ADD:
            return (left + right) != 0;
        case OPERATOR_MULTIPLY:
            return (left * right) != 0;
        case OPERATOR_SUBTRACT:
            return (left - right) != 0;
        case OPERATOR_DIVIDE:
            return (left / right) != 0;
        case OPERATOR_GREATER_EQUAL:
            return left >= right;
        case OPERATOR_LESS_EQUAL:
            return left <= right;
        case OPERATOR_GREATER:
            return left > right;
        case OPERATOR_LESS:
            return left < right;
        case OPERATOR_EQUAL:
            return left == right;
        case OPERATOR_NOT_EQUAL:
            return left != right;
        case OPERATOR_AND:
            return left && right;
        case OPERATOR_OR:
            return left || right;
        case OPERATOR_POWER:
            return (int)pow((double)left, (double)right) != 0;
        case OPERATOR_MOD:
            return (left % right) != 0;
        case OPERATOR_DIV:
            return (left / right) != 0;
        }
        break;
    }
    }
    return false;
}

// Template code of <vector> for the stack.
// TEMPLATE: SPEL 0x004a14e0
// ??1?$vector@VScriptStackValue@@V?$allocator@VScriptStackValue@@@std@@@std@@QAE@XZ

// TEMPLATE: SPEL 0x004a1520
// ?reserve@?$vector@VScriptStackValue@@V?$allocator@VScriptStackValue@@@std@@@std@@QAEXI@Z

// TEMPLATE: SPEL 0x004a15f0
// ?_Construct@std@@YAXPAVScriptStackValue@@ABV2@@Z

// TEMPLATE: SPEL 0x004a82e0
// ?insert@?$vector@VScriptStackValue@@V?$allocator@VScriptStackValue@@@std@@@std@@QAEPAVScriptStackValue@@PAV3@ABV3@@Z

// TEMPLATE: SPEL 0x004a84d0
// ?size@?$vector@VScriptStackValue@@V?$allocator@VScriptStackValue@@@std@@@std@@QBEIXZ

// TEMPLATE: SPEL 0x004a84f0
// ?_Destroy@?$vector@VScriptStackValue@@V?$allocator@VScriptStackValue@@@std@@@std@@IAEXPAVScriptStackValue@@0@Z

// TEMPLATE: SPEL 0x004a8520
// ?_Ucopy@?$vector@VScriptStackValue@@V?$allocator@VScriptStackValue@@@std@@@std@@IAEPAVScriptStackValue@@PBV3@0PAV3@@Z

// TEMPLATE: SPEL 0x004a8560
// ?_Xran@?$vector@VScriptStackValue@@V?$allocator@VScriptStackValue@@@std@@@std@@IBEXXZ

// TEMPLATE: SPEL 0x004a8640
// ?insert@?$vector@VScriptStackValue@@V?$allocator@VScriptStackValue@@@std@@@std@@QAEXPAVScriptStackValue@@IABV3@@Z

// TEMPLATE: SPEL 0x004a8900
// ?_Ufill@?$vector@VScriptStackValue@@V?$allocator@VScriptStackValue@@@std@@@std@@IAEXPAVScriptStackValue@@IABV3@@Z

// SYNTHETIC: SPEL 0x004a8930
// $CRT_CPP_Initializer

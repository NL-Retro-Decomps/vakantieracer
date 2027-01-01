// The stack of a running script. The names are ours.
#ifndef DAVI_SCRIPT_STACK_H
#define DAVI_SCRIPT_STACK_H

#include "args.h"

// A value on the stack. The program has the code of std::vector twice, for the stack and for ScriptArgs,
// so the two hold different classes. That one is derived from the other is a guess.
// SYNTHETIC: SPEL 0x004a1090
// ScriptStackValue::~ScriptStackValue
class ScriptStackValue : public ScriptValue
{
public:
    ScriptStackValue() {}
    ScriptStackValue(double value) : ScriptValue(value) {}
    ScriptStackValue(int value) : ScriptValue(value) {}
    ScriptStackValue(const std::string& value) : ScriptValue(value) {}
    ScriptStackValue(const ScriptValue& value) : ScriptValue(value) {}
};

class ScriptStack
{
public:
    ScriptStack() { m_values.reserve(250); }

    // FUNCTION: SPEL 0x004a10a0
    ~ScriptStack() { Clear(); }

    void Push(const ScriptValue& value);            // 0x004a5350
    ScriptStackValue Pop();                         // 0x004a5560
    int PopInt();                                   // 0x004a5630
    double PopDouble();                             // 0x004a5690
    const void* PopObject();                        // 0x004a56f0
    std::string PopString();                        // 0x004a5750
    void Clear();                                   // 0x004a57c0
    void Shrink(unsigned int size);                 // 0x004a5830
    void Set(int index, const ScriptValue& value);  // 0x004a58b0
    ScriptStackValue Get(int index) const;          // 0x004a5900
    ScriptStackValue GetTop() const;                // 0x004a59c0
    void PushArguments(const ScriptArgs& args);     // 0x004a5a90
    ScriptArgs PopArguments(int count);             // 0x004a5df0
    int GetCount() const { return m_values.size(); }
    void Log(int count) const;                      // 0x004a5b10
    bool Compare(ScriptType type, int operation);   // 0x004a6ca0
    void Calculate(ScriptType type, int operation); // 0x004a5f00

private:
    std::vector<ScriptStackValue> m_values;
};

#endif

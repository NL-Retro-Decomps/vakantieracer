// The variables of a script. The names are ours.
#ifndef DAVI_SCRIPT_VARIABLE_H
#define DAVI_SCRIPT_VARIABLE_H

#include "node.h"
#include "symbol.h"

// VTABLE: SPEL 0x004e123c
class ScriptVariable : public ScriptSymbol
{
public:
    ScriptVariable(int tag) : ScriptSymbol(tag)
    {
        m_unk0x28 = 0;
        m_assigned = false;
        m_used = false;
    }

    // FUNCTION: SPEL 0x004a9a20
    ~ScriptVariable() { delete m_unk0x28; }

    virtual std::ostream& Print(std::ostream& out) const; // 0x004a9b20
    virtual void Pop(ScriptFrame& frame) = 0;
    virtual void Set(ScriptFrame& frame, const ScriptValue& value) = 0;
    virtual void Push(ScriptFrame& frame) = 0;
    virtual void Update(int operation, ScriptFrame& frame, const ScriptValue& value) = 0;

protected:
    ScriptNode* m_unk0x28; // nothing found so far sets it
    bool m_used;
    bool m_assigned;
};

// A variable of the program itself.
// VTABLE: SPEL 0x004e12e0
class NativeVariable : public ScriptVariable
{
public:
    NativeVariable(std::istream& in, ScriptLinks& links, ScriptSymbol* parent, short index);    // 0x004ac280
    virtual int Bind(ScriptItems& items);                                                       // 0x004ac5d0
    virtual void Write(std::ostream& out) const;                                                // 0x004ac170
    virtual void Read(std::istream& in, ScriptLinks& links, ScriptSymbol* parent, short index); // 0x004ac180
    virtual std::ostream& Print(std::ostream& out) const;                                       // 0x004ac1a0
    virtual void Pop(ScriptFrame& frame);                                                       // 0x004ac490
    virtual void Set(ScriptFrame& frame, const ScriptValue& value);                             // 0x004ac5c0
    virtual void Push(ScriptFrame& frame);                                                      // 0x004ac390
    virtual void Update(int operation, ScriptFrame& frame, const ScriptValue& value);           // 0x004ac4f0

private:
    ScriptStackValue (*m_get)();
    void (*m_set)(const ScriptValue& value);
};

// A variable of a function or of the whole script.
// VTABLE: SPEL 0x004e1304
class LocalVariable : public ScriptVariable
{
public:
    LocalVariable(std::istream& in, ScriptLinks& links, ScriptSymbol* parent, short index); // 0x004ac8d0
    virtual std::string Check() const;                                                      // 0x004ac700
    virtual std::ostream& Print(std::ostream& out) const;                                   // 0x004ac620
    virtual void Pop(ScriptFrame& frame);                                                   // 0x004acab0
    virtual void Set(ScriptFrame& frame, const ScriptValue& value);                         // 0x004acb30
    virtual void Push(ScriptFrame& frame);                                                  // 0x004aca30
    virtual void Update(int operation, ScriptFrame& frame, const ScriptValue& value);       // 0x004acb60

private:
    int GetPlace(const ScriptFrame& frame) const
    {
        return m_parent->IsFunction() ? m_index + frame.m_base : m_index;
    }
};

// A parameter of a function.
// VTABLE: SPEL 0x004e1328
class ScriptParameter : public ScriptVariable
{
public:
    ScriptParameter(std::istream& in, ScriptLinks& links, ScriptSymbol* parent, short index); // 0x004ace40
    virtual std::string Check() const;                                                        // 0x004acd10
    virtual std::ostream& Print(std::ostream& out) const;                                     // 0x004acc90
    virtual void Pop(ScriptFrame& frame);                                                     // 0x004ad020
    virtual void Set(ScriptFrame& frame, const ScriptValue& value);                           // 0x004ad1b0
    virtual void Push(ScriptFrame& frame);                                                    // 0x004acfa0
    virtual void Update(int operation, ScriptFrame& frame, const ScriptValue& value);         // 0x004ad090

private:
    int GetPlace(const ScriptFrame& frame) const;
};

// A constant, which nothing can change.
// VTABLE: SPEL 0x004e134c
class ScriptConstant : public ScriptVariable
{
public:
    ScriptConstant(std::istream& in, ScriptLinks& links, ScriptSymbol* parent, short index);    // 0x004ad560
    virtual std::string Check() const;                                                          // 0x004ad390
    virtual void Write(std::ostream& out) const;                                                // 0x004ad210
    virtual void Read(std::istream& in, ScriptLinks& links, ScriptSymbol* parent, short index); // 0x004ad230
    virtual std::ostream& Print(std::ostream& out) const;                                       // 0x004ad260
    virtual void Pop(ScriptFrame& frame);                                                       // 0x0049e040
    virtual void Set(ScriptFrame& frame, const ScriptValue& value);                             // 0x004aac10
    virtual void Push(ScriptFrame& frame);                                                      // 0x004ad690
    virtual void Update(int operation, ScriptFrame& frame, const ScriptValue& value);           // 0x004ad6b0

private:
    ScriptStackValue m_value;
};

// A member of an object of the program.
// VTABLE: SPEL 0x004e1370
class ScriptMember : public ScriptVariable
{
public:
    ScriptMember(std::istream& in, ScriptLinks& links, ScriptSymbol* parent, short index); // 0x004ad7c0
    virtual int Bind(ScriptItems& items);                                                  // 0x004adab0
    virtual std::ostream& Print(std::ostream& out) const;                                  // 0x004ad6e0
    virtual void Pop(ScriptFrame& frame);                                                  // 0x004ada20
    virtual void Set(ScriptFrame& frame, const ScriptValue& value);                        // 0x004ada90
    virtual void Push(ScriptFrame& frame);                                                 // 0x004ad920
    virtual void Update(int operation, ScriptFrame& frame, const ScriptValue& value);      // 0x004adb50

private:
    ScriptStackValue (*m_get)(const void* object);
    void (*m_set)(const void* object, const ScriptValue& value);
};

#endif

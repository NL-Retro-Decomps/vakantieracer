// A value of a script. The names are ours.
#ifndef DAVI_SCRIPT_VALUE_H
#define DAVI_SCRIPT_VALUE_H

#include <istream>
#include <ostream>
#include <string>

enum ScriptType
{
    SCRIPT_DOUBLE,
    SCRIPT_INT,
    SCRIPT_STRING,
    SCRIPT_OBJECT,
    SCRIPT_VOID
};

// variable_type.cpp has these. The code is that of WriteOperator and ReadOperator, and the linker kept only those.
void WriteType(std::ostream& out, ScriptType type);
void ReadType(std::istream& in, ScriptType& type);

class ScriptValue
{
public:
    ScriptValue(double value);             // 0x0049c710
    ScriptValue(int value);                // 0x0049c730
    ScriptValue(const void* object);       // 0x0049c750
    ScriptValue(const std::string& value); // 0x0049c770
    ScriptValue();                         // 0x0049c920
    ~ScriptValue();                        // 0x0049c930
    ScriptValue(const ScriptValue& other); // 0x0049c990

    ScriptType GetType() const;          // 0x0049cb50
    double GetDouble() const;            // 0x0049cb60
    int GetInt() const;                  // 0x0049cb70
    const void* GetObject() const;       // the same code as GetInt
    std::string GetString() const;       // 0x0049cb80
    bool IsVoid() const;                 // 0x0049ccb0
    void Write(std::ostream& out) const; // 0x004a9fb0
    void Read(std::istream& in);         // 0x004aa030
    std::string ToString() const;        // 0x004aa160

    // 0x004a7bf0
    static ScriptValue Calculate(ScriptType type, int operation, const ScriptValue& left, const ScriptValue& right);

    friend std::ostream& operator<<(std::ostream& out, const ScriptValue& value); // 0x004a9ee0

private:
    ScriptType m_type;
    union
    {
        double m_double;
        int m_int;
        std::string* m_string;
        const void* m_object;
    };
};

#endif

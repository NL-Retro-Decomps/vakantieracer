// An action of the game and the commands that start it. Original file: CBindedAction.cpp. The names
// of the functions and members are ours.
#ifndef CBINDEDACTION_H
#define CBINDEDACTION_H

#include <string>

#include "../davisupportlib/container.h"
#include "cinputcommand.h"

const int MAX_COMBINATIONS = 5;

class CBindedAction
{
public:
    CBindedAction& operator=(const CBindedAction& other);             // 0x004b4fc0
    Container<InputCommandRef*>& GetCombination(int index);           // 0x004b4fd0
    void Init();                                                      // 0x004b4d50

    Container<InputCommandRef*> m_combinations[MAX_COMBINATIONS];
    std::string m_name;
    int m_combinationCount;
};

#endif

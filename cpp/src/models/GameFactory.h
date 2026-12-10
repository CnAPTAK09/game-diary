#pragma once
// Фабрика записів: єдине місце, яке знає про всі конкретні класи.
// Решта програми працює лише з GameEntry / GamePtr.
#include <string>
#include <vector>

#include "models/GameEntry.h"

class GameFactory {
public:
    static GamePtr create(GameKind kind);
    static GamePtr create(const std::string& typeKey);  // кидає для невідомого типу
    static GamePtr fromJson(const JsonValue& json);      // створює потрібний тип + loadFrom()

    static const std::vector<GameKind>& allKinds();
    static std::string kindLabel(GameKind kind);         // «Main Story», «100% / Platinum», «Dropped»
};

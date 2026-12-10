#pragma once
// Підрахунок статистики. Не знає про конкретні класи — спирається лише на
// віртуальні методи GameEntry (countsAsCompleted, completionPoints, statusLabel…).
#include <map>
#include <string>
#include <vector>

#include "models/GameEntry.h"

struct StatsReport {
    int totalEntries = 0;        // усього записів
    int completed = 0;           // реально пройдених (Story + Completionist)
    int dropped = 0;             // покинутих
    int platinums = 0;           // закритих на 100%
    double averageRating = 0;    // середня оцінка по всіх записах
    double averageCompletedRating = 0; // середня лише по пройдених
    double totalHours = 0;
    double progressPoints = 0;   // сума completionPoints()
    double averageProgress = 0;  // середній progressPercent()
    std::string bestTitle;       // гра з найвищою оцінкою
    std::map<std::string, int> byPlatform;  // назва платформи → кількість
    std::map<std::string, int> byStatus;    // statusLabel() → кількість
    std::map<int, int> byYear;              // рік → кількість пройдених
};

class Statistics {
public:
    static StatsReport compute(const std::vector<const GameEntry*>& games);
};

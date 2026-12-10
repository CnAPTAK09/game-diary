#pragma once
// Консольний інтерфейс щоденника (шар UI). Працює з бібліотекою через
// базовий клас GameEntry, а специфічні поля типів редагує через Visitor.
#include <memory>
#include <string>
#include <vector>

#include "services/GameLibrary.h"
#include "services/IStorage.h"

class ConsoleApp {
public:
    explicit ConsoleApp(std::unique_ptr<IStorage> storage);
    int run();

private:
    // дії меню
    void showList();
    void showDetails();
    void addGame();
    void editGame();
    void deleteGame();
    void configureView();
    void resetView();
    void showStatistics();

    // допоміжне
    void load();
    void save();
    void printMenu() const;
    void printTable(const std::vector<const GameEntry*>& games) const;
    const GameEntry* pickGame(const std::string& action);
    void fillCommonFields(GameEntry& game, bool isNew);
    std::string describeView() const;

    GameLibrary library_;
    std::unique_ptr<IStorage> storage_;
    GameQuery view_;                               // поточні пошук/фільтри/сортування
    std::vector<const GameEntry*> lastShown_;      // що зараз на екрані (для вибору за номером)
};

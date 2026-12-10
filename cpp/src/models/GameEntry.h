#pragma once
// Абстрактний базовий клас запису щоденника.
//
// Поліморфізм:
//   * statusLabel(), summary(), countsAsCompleted(), progressPercent(),
//     completionPoints(), details() — кожен тип запису рахує/форматує по-своєму;
//   * clone() — «віртуальний конструктор копіювання» (безпечне редагування копії);
//   * accept() — патерн Visitor для форм редагування в UI без dynamic_cast;
//   * toJson()/fromJson() — шаблонний метод (NVI): спільні поля пише база,
//     специфічні — віртуальні writeExtra()/readExtra() у похідних класах.
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "core/Date.h"
#include "core/Json.h"
#include "models/Platform.h"

class GameVisitor;

// Тип запису (він же — статус проходження).
enum class GameKind { Story, Completionist, Dropped };

// Помилка валідації — окремий тип, щоб UI міг відрізнити її від інших винятків.
class ValidationError : public std::invalid_argument {
public:
    using std::invalid_argument::invalid_argument;
};

class GameEntry {
public:
    static constexpr int kMinRating = 1;
    static constexpr int kMaxRating = 10;
    static constexpr std::size_t kMaxNotes = 500;

    virtual ~GameEntry() = default;

    // ---- спільні поля (інкапсуляція: лише через геттери/сеттери з валідацією)
    const std::string& id() const { return id_; }
    const std::string& title() const { return title_; }
    Platform platform() const { return platform_; }
    int rating() const { return rating_; }
    const Date& finishedOn() const { return finishedOn_; }
    double hours() const { return hours_; }
    const std::string& notes() const { return notes_; }

    void setTitle(const std::string& title);
    void setPlatform(Platform p) { platform_ = p; }
    void setRating(int rating);
    void setFinishedOn(const Date& d) { finishedOn_ = d; }
    void setHours(double hours);
    void setNotes(const std::string& notes);

    // Копіює спільні поля (використовується, коли змінюють тип запису).
    void copyCommonFrom(const GameEntry& other);

    // ---- поліморфний інтерфейс
    virtual GameKind kind() const = 0;
    virtual std::string typeKey() const = 0;          // "story" / "completionist" / "dropped"
    virtual std::string statusLabel() const = 0;      // коротко: «Сюжет», «Платина», «Покинуто»
    virtual std::string summary() const = 0;          // рядок-підсумок для списку
    virtual bool countsAsCompleted() const = 0;       // чи вважається гра пройденою
    virtual double progressPercent() const = 0;       // 0..100
    virtual double completionPoints() const;          // внесок у «очки прогресу»
    virtual std::vector<std::pair<std::string, std::string>> details() const; // для картки
    virtual void validate() const;                    // перехресна валідація полів

    virtual std::unique_ptr<GameEntry> clone() const = 0;
    virtual void accept(GameVisitor& visitor) = 0;

    // ---- серіалізація (NVI: невіртуальна обгортка + віртуальні «гачки»)
    JsonValue toJson() const;
    void loadFrom(const JsonValue& json);

protected:
    GameEntry();                                       // створюють лише похідні класи
    GameEntry(const GameEntry&) = default;             // для clone()
    GameEntry& operator=(const GameEntry&) = default;

    virtual void writeExtra(JsonValue& json) const = 0;
    virtual void readExtra(const JsonValue& json) = 0;

    static std::string formatHours(double h);

private:
    static std::string generateId();

    std::string id_;
    std::string title_ = "Без назви";
    Platform platform_ = Platform::PC;
    int rating_ = 7;
    Date finishedOn_;
    double hours_ = 0;
    std::string notes_;
};

// Зручний псевдонім для власницького вказівника.
using GamePtr = std::unique_ptr<GameEntry>;

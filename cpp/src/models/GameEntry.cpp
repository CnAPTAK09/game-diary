#include "models/GameEntry.h"

#include <cmath>
#include <cstdio>
#include <random>

#include "core/TextUtil.h"

GameEntry::GameEntry() : id_(generateId()), finishedOn_(Date::today()) {}

std::string GameEntry::generateId() {
    // 16 hex-символів — достатньо унікально для персонального щоденника.
    static std::mt19937_64 rng{std::random_device{}()};
    char buf[17];
    std::snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(rng()));
    return buf;
}

// ------------------------------------------------------------- сеттери ---

void GameEntry::setTitle(const std::string& title) {
    std::string t = text::trim(title);
    if (t.empty()) throw ValidationError("Назва гри не може бути порожньою");
    if (text::displayWidth(t) > 100) throw ValidationError("Назва задовга (максимум 100 символів)");
    title_ = t;
}

void GameEntry::setRating(int rating) {
    if (rating < kMinRating || rating > kMaxRating)
        throw ValidationError("Оцінка має бути від 1 до 10");
    rating_ = rating;
}

void GameEntry::setHours(double hours) {
    if (!(hours >= 0) || hours > 10000)
        throw ValidationError("Кількість годин має бути в межах 0–10000");
    hours_ = hours;
}

void GameEntry::setNotes(const std::string& notes) {
    std::string n = text::trim(notes);
    if (text::displayWidth(n) > kMaxNotes)
        throw ValidationError("Відгук задовгий (максимум 500 символів)");
    notes_ = n;
}

void GameEntry::copyCommonFrom(const GameEntry& o) {
    id_ = o.id_;
    title_ = o.title_;
    platform_ = o.platform_;
    rating_ = o.rating_;
    finishedOn_ = o.finishedOn_;
    hours_ = o.hours_;
    notes_ = o.notes_;
}

// ------------------------------------------------- поведінка за замовчуванням ---

double GameEntry::completionPoints() const {
    return countsAsCompleted() ? 1.0 : 0.0;
}

std::vector<std::pair<std::string, std::string>> GameEntry::details() const {
    return {
        {"Назва", title_},
        {"Платформа", platforms::displayName(platform_)},
        {"Статус", statusLabel()},
        {"Оцінка", std::to_string(rating_) + "/10"},
        {"Дата", finishedOn_.toDisplay()},
        {"Час у грі", formatHours(hours_)},
    };
}

void GameEntry::validate() const {
    if (title_.empty()) throw ValidationError("Назва гри не може бути порожньою");
    if (rating_ < kMinRating || rating_ > kMaxRating) throw ValidationError("Оцінка поза межами 1–10");
    if (Date::today() < finishedOn_) throw ValidationError("Дата проходження не може бути в майбутньому");
}

std::string GameEntry::formatHours(double h) {
    char buf[32];
    if (std::floor(h) == h) std::snprintf(buf, sizeof(buf), "%.0f год", h);
    else std::snprintf(buf, sizeof(buf), "%.1f год", h);
    return buf;
}

// ---------------------------------------------------------- серіалізація ---

JsonValue GameEntry::toJson() const {
    JsonValue j = JsonValue::object();
    j.set("type", typeKey());          // дискримінатор типу — ЗАВЖДИ першим (вимога C#)
    j.set("id", id_);
    j.set("title", title_);
    j.set("platform", platforms::toKey(platform_));
    j.set("rating", rating_);
    j.set("finishedOn", finishedOn_.toIso());
    j.set("hours", hours_);
    j.set("notes", notes_);
    writeExtra(j);                     // віртуальний «гачок» похідного класу
    return j;
}

void GameEntry::loadFrom(const JsonValue& j) {
    if (j.has("id")) id_ = j.at("id").asString();
    setTitle(j.at("title").asString());
    setPlatform(platforms::fromKey(j.getString("platform", "Other")));
    setRating(j.at("rating").asInt());
    setFinishedOn(Date::parse(j.at("finishedOn").asString()));
    setHours(j.getNumber("hours", 0));
    setNotes(j.getString("notes"));
    readExtra(j);                      // віртуальний «гачок» похідного класу
    validate();                        // поліморфна перехресна перевірка
}

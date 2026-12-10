#pragma once
// Допоміжні функції для роботи з UTF-8 текстом (кирилиця в консолі, пошук без
// урахування регістру, вирівнювання таблиць).
#include <string>

namespace text {

// Обрізає пробіли/табуляції з обох боків.
std::string trim(const std::string& s);

// Переводить рядок у нижній регістр (латиниця + українська/російська кирилиця).
std::string toLower(const std::string& s);

// Чи містить haystack підрядок needle без урахування регістру.
bool containsIgnoreCase(const std::string& haystack, const std::string& needle);

// Кількість символів (code points), а не байтів — для вирівнювання колонок.
std::size_t displayWidth(const std::string& s);

// Доповнює пробілами до потрібної ширини або обрізає з "…".
std::string fit(const std::string& s, std::size_t width);

// Кодує один code point у UTF-8.
void appendUtf8(std::string& out, char32_t cp);

} // namespace text

#pragma once
// Ввід/вивід у консоль: UTF-8 (кирилиця працює і на Windows), ANSI-кольори,
// безпечні запити чисел/дат/варіантів з повторним вводом при помилці.
#include <optional>
#include <string>
#include <vector>

#include "core/Date.h"

// Кидається, коли потік вводу закрито (Ctrl+Z / кінець файлу) — програма виходить коректно.
struct InputClosed {};

namespace ui {

// Кольори (порожні рядки, якщо термінал не підтримує ANSI).
struct Palette {
    std::string reset, bold, dim, accent, success, warning, error, title;
};
const Palette& colors();

class ConsoleIO {
public:
    static void init();                       // викликати першим рядком main()

    static std::string readLine();
    static std::string askString(const std::string& prompt,
                                 const std::optional<std::string>& current = std::nullopt);
    static int askInt(const std::string& prompt, int min, int max,
                      std::optional<int> current = std::nullopt);
    static double askDouble(const std::string& prompt, double min, double max,
                            std::optional<double> current = std::nullopt);
    static Date askDate(const std::string& prompt, std::optional<Date> current = std::nullopt);
    static bool askYesNo(const std::string& prompt, bool defaultValue);
    // Показує нумерований список (з 1) і повертає індекс з 0.
    static std::size_t askChoice(const std::string& prompt, const std::vector<std::string>& options,
                                 std::optional<std::size_t> current = std::nullopt);

    static void header(const std::string& text);
    static void success(const std::string& text);
    static void warning(const std::string& text);
    static void error(const std::string& text);
    static void pause();
};

} // namespace ui

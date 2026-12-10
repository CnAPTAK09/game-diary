#include "ui/ConsoleIO.h"

#include <cstdlib>
#include <iostream>
#include <stdexcept>

#include "core/TextUtil.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace ui {

namespace {

bool g_ansi = true;

#ifdef _WIN32
// Справжнє читання Unicode з консолі Windows: ReadConsoleW → UTF-8.
// Звичайний std::getline при кодовій сторінці 65001 «з'їдає» кирилицю.
bool readConsoleUtf8(std::string& out) {
    HANDLE hIn = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode = 0;
    if (!GetConsoleMode(hIn, &mode)) return false;      // ввід перенаправлено з файлу

    std::wstring wide;
    wchar_t buf[512];
    while (true) {
        DWORD read = 0;
        if (!ReadConsoleW(hIn, buf, 512, &read, nullptr)) throw InputClosed{};
        if (read == 0) throw InputClosed{};
        wide.append(buf, read);
        if (!wide.empty() && wide.back() == L'\n') break;
        if (wide.size() == 1 && wide[0] == 0x1A) throw InputClosed{}; // Ctrl+Z
    }
    while (!wide.empty() && (wide.back() == L'\n' || wide.back() == L'\r')) wide.pop_back();

    int len = WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), static_cast<int>(wide.size()),
                                  nullptr, 0, nullptr, nullptr);
    out.assign(static_cast<std::size_t>(len), '\0');
    if (len > 0)
        WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), static_cast<int>(wide.size()),
                            &out[0], len, nullptr, nullptr);
    return true;
}
#endif

} // namespace

const Palette& colors() {
    static Palette ansi{"\x1b[0m", "\x1b[1m", "\x1b[90m", "\x1b[38;5;141m",
                        "\x1b[38;5;114m", "\x1b[38;5;221m", "\x1b[38;5;203m", "\x1b[1;38;5;147m"};
    static Palette plain{};
    return g_ansi ? ansi : plain;
}

void ConsoleIO::init() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(hOut, &mode)) {
        g_ansi = SetConsoleMode(hOut, mode | 0x0004 /* ENABLE_VIRTUAL_TERMINAL_PROCESSING */) != 0;
    } else {
        g_ansi = false;  // вивід у файл — без кольорів
    }
#endif
    if (std::getenv("NO_COLOR")) g_ansi = false;
}

std::string ConsoleIO::readLine() {
    std::cout.flush();
    std::string line;
#ifdef _WIN32
    if (readConsoleUtf8(line)) return line;
#endif
    if (!std::getline(std::cin, line)) throw InputClosed{};
    if (!line.empty() && line.back() == '\r') line.pop_back();
    return line;
}

std::string ConsoleIO::askString(const std::string& prompt, const std::optional<std::string>& current) {
    const auto& c = colors();
    std::cout << c.accent << "› " << c.reset << prompt;
    if (current) std::cout << c.dim << " [" << (current->empty() ? "порожньо" : *current) << "]" << c.reset;
    std::cout << ": ";
    std::string s = text::trim(readLine());
    if (s.empty() && current) return *current;   // Enter — залишити як є
    return s;
}

int ConsoleIO::askInt(const std::string& prompt, int min, int max, std::optional<int> current) {
    while (true) {
        std::string s = askString(prompt + " (" + std::to_string(min) + "–" + std::to_string(max) + ")",
                                  current ? std::optional<std::string>(std::to_string(*current)) : std::nullopt);
        try {
            std::size_t pos = 0;
            int v = std::stoi(s, &pos);
            if (pos == s.size() && v >= min && v <= max) return v;
        } catch (const std::exception&) {
        }
        error("Введіть ціле число від " + std::to_string(min) + " до " + std::to_string(max));
    }
}

double ConsoleIO::askDouble(const std::string& prompt, double min, double max, std::optional<double> current) {
    while (true) {
        std::optional<std::string> cur;
        if (current) {
            std::string t = std::to_string(*current);
            t.erase(t.find_last_not_of('0') + 1);
            if (!t.empty() && t.back() == '.') t.pop_back();
            cur = t;
        }
        std::string s = askString(prompt, cur);
        for (auto& ch : s)
            if (ch == ',') ch = '.';   // дозволяємо і «12,5», і «12.5»
        try {
            std::size_t pos = 0;
            double v = std::stod(s, &pos);
            if (pos == s.size() && v >= min && v <= max) return v;
        } catch (const std::exception&) {
        }
        error("Введіть число в межах " + std::to_string(static_cast<int>(min)) + "–" +
              std::to_string(static_cast<int>(max)));
    }
}

Date ConsoleIO::askDate(const std::string& prompt, std::optional<Date> current) {
    Date def = current ? *current : Date::today();
    while (true) {
        std::string s = askString(prompt + " (РРРР-ММ-ДД або ДД.ММ.РРРР)", def.toIso());
        try {
            Date d = Date::parse(s);
            if (Date::today() < d) {
                error("Дата проходження не може бути в майбутньому");
                continue;
            }
            return d;
        } catch (const std::exception& e) {
            error(e.what());
        }
    }
}

bool ConsoleIO::askYesNo(const std::string& prompt, bool defaultValue) {
    while (true) {
        const auto& c = colors();
        std::cout << c.accent << "› " << c.reset << prompt << c.dim << (defaultValue ? " [Т/н]" : " [т/Н]")
                  << c.reset << ": ";
        std::string s = text::toLower(text::trim(readLine()));
        if (s.empty()) return defaultValue;
        if (s == "т" || s == "так" || s == "y" || s == "yes" || s == "1") return true;
        if (s == "н" || s == "ні" || s == "n" || s == "no" || s == "0") return false;
        error("Відповідь «т» або «н»");
    }
}

std::size_t ConsoleIO::askChoice(const std::string& prompt, const std::vector<std::string>& options,
                                 std::optional<std::size_t> current) {
    const auto& c = colors();
    for (std::size_t i = 0; i < options.size(); ++i) {
        bool isCurrent = current && *current == i;
        std::cout << "   " << c.accent << (i + 1) << c.reset << ". " << options[i]
                  << (isCurrent ? c.dim + std::string("  ← поточне") + c.reset : "") << "\n";
    }
    int v = askInt(prompt, 1, static_cast<int>(options.size()),
                   current ? std::optional<int>(static_cast<int>(*current) + 1) : std::nullopt);
    return static_cast<std::size_t>(v - 1);
}

void ConsoleIO::header(const std::string& text) {
    const auto& c = colors();
    std::cout << "\n" << c.title << "  " << text << c.reset << "\n" << c.dim;
    for (std::size_t i = 0; i < text::displayWidth(text) + 4; ++i) std::cout << "─";
    std::cout << c.reset << "\n";
}

void ConsoleIO::success(const std::string& text) {
    std::cout << colors().success << "✔ " << text << colors().reset << "\n";
}

void ConsoleIO::warning(const std::string& text) {
    std::cout << colors().warning << "! " << text << colors().reset << "\n";
}

void ConsoleIO::error(const std::string& text) {
    std::cout << colors().error << "✖ " << text << colors().reset << "\n";
}

void ConsoleIO::pause() {
    std::cout << colors().dim << "\nНатисніть Enter, щоб продовжити…" << colors().reset;
    readLine();
}

} // namespace ui

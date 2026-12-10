#include "ui/ConsoleApp.h"

#include <cmath>
#include <cstdio>
#include <functional>
#include <iostream>

#include "core/TextUtil.h"
#include "models/CompletionistGame.h"
#include "models/DroppedGame.h"
#include "models/GameFactory.h"
#include "models/GameVisitor.h"
#include "models/StoryGame.h"
#include "services/Statistics.h"
#include "ui/ConsoleIO.h"

using ui::ConsoleIO;

namespace {

// Повторює дію, доки сеттер не перестане кидати ValidationError.
void untilValid(const std::function<void()>& action) {
    while (true) {
        try {
            action();
            return;
        } catch (const ValidationError& e) {
            ConsoleIO::error(e.what());
        }
    }
}

std::string ratingBar(int rating) {
    std::string bar;
    for (int i = 1; i <= 10; ++i) bar += (i <= rating) ? "█" : "░";
    return bar;
}

std::string fmt1(double v) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.1f", v);
    return buf;
}

// Форма редагування полів, специфічних для типу. Visitor сам «знає», який
// перед ним клас, тож UI не потребує dynamic_cast чи switch.
class ExtraFieldsForm final : public GameVisitor {
public:
    void visit(StoryGame& g) override {
        g.setDlcCompleted(ConsoleIO::askYesNo("Чи пройдено DLC/доповнення?", g.dlcCompleted()));
    }

    void visit(CompletionistGame& g) override {
        untilValid([&] {
            int total = ConsoleIO::askInt("Усього досягнень/трофеїв", 1, 5000, g.achievementsTotal());
            int unlocked = ConsoleIO::askInt("Відкрито досягнень", 0, total,
                                             std::min(g.achievementsUnlocked() == 0 ? total : g.achievementsUnlocked(), total));
            g.setAchievements(unlocked, total);
        });
    }

    void visit(DroppedGame& g) override {
        untilValid([&] { g.setStoppedAtPercent(ConsoleIO::askInt("На скількох % покинуто", 0, 99, g.stoppedAtPercent())); });
        untilValid([&] { g.setDropReason(ConsoleIO::askString("Причина (можна порожньо)", g.dropReason())); });
    }
};

std::vector<std::string> platformOptions() {
    std::vector<std::string> v;
    for (Platform p : platforms::all()) v.push_back(platforms::displayName(p));
    return v;
}

std::vector<std::string> kindOptions() {
    std::vector<std::string> v;
    for (GameKind k : GameFactory::allKinds()) v.push_back(GameFactory::kindLabel(k));
    return v;
}

std::size_t indexOfPlatform(Platform p) {
    const auto& all = platforms::all();
    for (std::size_t i = 0; i < all.size(); ++i)
        if (all[i] == p) return i;
    return 0;
}

std::size_t indexOfKind(GameKind k) {
    const auto& all = GameFactory::allKinds();
    for (std::size_t i = 0; i < all.size(); ++i)
        if (all[i] == k) return i;
    return 0;
}

const char* sortLabel(SortOrder s) {
    switch (s) {
        case SortOrder::DateDesc:   return "дата ↓ (нові спочатку)";
        case SortOrder::DateAsc:    return "дата ↑ (старі спочатку)";
        case SortOrder::RatingDesc: return "оцінка ↓";
        case SortOrder::RatingAsc:  return "оцінка ↑";
        case SortOrder::TitleAsc:   return "назва А→Я";
    }
    return "";
}

} // namespace

// =================================================================== запуск ===

ConsoleApp::ConsoleApp(std::unique_ptr<IStorage> storage) : storage_(std::move(storage)) {}

int ConsoleApp::run() {
    const auto& c = ui::colors();
    std::cout << c.title << "\n  ◆ ЩОДЕННИК ПРОЙДЕНИХ ІГОР" << c.reset << c.dim
              << "   (C++ · консольна версія)\n" << c.reset;
    load();

    try {
        while (true) {
            printMenu();
            int choice = ConsoleIO::askInt("Ваш вибір", 0, 8);
            switch (choice) {
                case 1: showList(); break;
                case 2: addGame(); break;
                case 3: showDetails(); break;
                case 4: editGame(); break;
                case 5: deleteGame(); break;
                case 6: configureView(); break;
                case 7: resetView(); break;
                case 8: showStatistics(); break;
                case 0:
                    std::cout << c.dim << "До зустрічі! Гарних проходжень.\n" << c.reset;
                    return 0;
            }
        }
    } catch (const InputClosed&) {
        std::cout << "\n";
        return 0;
    }
}

void ConsoleApp::load() {
    try {
        LoadResult r = storage_->load();
        library_.setEntries(std::move(r.games));
        for (const auto& w : r.warnings) ConsoleIO::warning(w);
        ConsoleIO::success("Завантажено записів: " + std::to_string(library_.size()) + "  (" +
                           storage_->location() + ")");
    } catch (const std::exception& e) {
        ConsoleIO::error(std::string("Не вдалося прочитати файл: ") + e.what());
        ConsoleIO::warning("Починаємо з порожнього щоденника. Копію пошкодженого файлу збережено як *.broken.bak");
    }
}

void ConsoleApp::save() {
    try {
        storage_->save(library_.entries());
    } catch (const std::exception& e) {
        ConsoleIO::error(std::string("Помилка збереження: ") + e.what());
    }
}

void ConsoleApp::printMenu() const {
    const auto& c = ui::colors();
    ConsoleIO::header("Головне меню");
    std::cout << c.dim << "  Вигляд: " << describeView() << c.reset << "\n";
    const char* items[] = {"Показати щоденник", "Додати гру", "Деталі запису", "Редагувати запис",
                           "Видалити запис", "Пошук / фільтри / сортування", "Скинути фільтри",
                           "Статистика"};
    for (int i = 0; i < 8; ++i)
        std::cout << "   " << c.accent << (i + 1) << c.reset << ". " << items[i] << "\n";
    std::cout << "   " << c.accent << "0" << c.reset << ". Вихід " << c.dim << "(зміни зберігаються автоматично)" << c.reset << "\n";
}

std::string ConsoleApp::describeView() const {
    std::string s;
    if (!view_.search.empty()) s += "пошук «" + view_.search + "» · ";
    if (view_.platform) s += platforms::displayName(*view_.platform) + " · ";
    if (view_.kind) s += GameFactory::kindLabel(*view_.kind) + " · ";
    if (s.empty()) s = "усі записи · ";
    return s + "сортування: " + sortLabel(view_.sort);
}

// =================================================================== список ===

void ConsoleApp::printTable(const std::vector<const GameEntry*>& games) const {
    const auto& c = ui::colors();
    if (games.empty()) {
        ConsoleIO::warning("Нічого не знайдено. Додайте гру або змініть фільтри.");
        return;
    }
    std::cout << c.dim << "  " << text::fit("#", 4) << text::fit("Назва", 30) << text::fit("Платформа", 17)
              << text::fit("Статус", 17) << text::fit("Оцінка", 17) << "Дата" << c.reset << "\n";

    int n = 0;
    for (const GameEntry* g : games) {
        ++n;
        const std::string& statusColor =
            g->kind() == GameKind::Dropped ? c.error : (g->kind() == GameKind::Completionist ? c.warning : c.success);
        std::cout << "  " << c.accent << text::fit(std::to_string(n) + ".", 4) << c.reset << c.bold
                  << text::fit(g->title(), 30) << c.reset
                  << text::fit(platforms::displayName(g->platform()), 17)
                  << statusColor << text::fit(g->statusLabel(), 17) << c.reset   // ← поліморфно
                  << c.accent << ratingBar(g->rating()) << c.reset << " " << text::fit(std::to_string(g->rating()), 3)
                  << "  " << g->finishedOn().toDisplay() << "\n";
        std::cout << "      " << c.dim << g->summary() << c.reset << "\n";        // ← поліморфно
    }
}

void ConsoleApp::showList() {
    ConsoleIO::header("Мій щоденник");
    lastShown_ = library_.query(view_);
    printTable(lastShown_);
    std::cout << ui::colors().dim << "\n  Показано " << lastShown_.size() << " з " << library_.size()
              << ui::colors().reset << "\n";
}

const GameEntry* ConsoleApp::pickGame(const std::string& action) {
    if (library_.empty()) {
        ConsoleIO::warning("Щоденник поки порожній.");
        return nullptr;
    }
    showList();
    if (lastShown_.empty()) return nullptr;
    int idx = ConsoleIO::askInt("Номер запису, щоб " + action + " (0 — скасувати)", 0,
                                static_cast<int>(lastShown_.size()));
    if (idx == 0) return nullptr;
    return lastShown_[static_cast<std::size_t>(idx - 1)];
}

void ConsoleApp::showDetails() {
    const GameEntry* g = pickGame("переглянути");
    if (!g) return;
    const auto& c = ui::colors();
    ConsoleIO::header(g->title());
    for (const auto& row : g->details())                // ← поліморфний список полів
        std::cout << "  " << c.dim << text::fit(row.first, 14) << c.reset << row.second << "\n";
    std::cout << "  " << c.dim << text::fit("Прогрес", 14) << c.reset
              << static_cast<int>(std::lround(g->progressPercent())) << "%\n";
    if (!g->notes().empty())
        std::cout << "\n  " << c.accent << "Враження:" << c.reset << "\n  " << g->notes() << "\n";
    ConsoleIO::pause();
}

// ============================================================ додавання/редагування ===

void ConsoleApp::fillCommonFields(GameEntry& g, bool isNew) {
    untilValid([&] {
        g.setTitle(isNew ? ConsoleIO::askString("Назва гри") : ConsoleIO::askString("Назва гри", g.title()));
    });
    std::cout << "  Платформа:\n";
    g.setPlatform(platforms::all()[ConsoleIO::askChoice("Платформа", platformOptions(), indexOfPlatform(g.platform()))]);
    untilValid([&] { g.setRating(ConsoleIO::askInt("Оцінка", 1, 10, g.rating())); });
    g.setFinishedOn(ConsoleIO::askDate("Дата проходження", g.finishedOn()));
    untilValid([&] { g.setHours(ConsoleIO::askDouble("Годин у грі", 0, 10000, g.hours())); });
    untilValid([&] { g.setNotes(ConsoleIO::askString("Короткий відгук (Enter — залишити)", g.notes())); });
}

void ConsoleApp::addGame() {
    ConsoleIO::header("Нова гра");
    std::cout << "  Як ви пройшли гру?\n";
    GameKind kind = GameFactory::allKinds()[ConsoleIO::askChoice("Тип проходження", kindOptions())];

    GamePtr game = GameFactory::create(kind);           // фабрика → unique_ptr<GameEntry>
    std::cout << ui::colors().dim << "  (Enter біля поля — прийняти значення в дужках)\n" << ui::colors().reset;
    fillCommonFields(*game, true);

    ExtraFieldsForm form;
    game->accept(form);                                 // подвійна диспетчеризація

    std::string title = game->title();
    library_.add(std::move(game));
    save();
    ConsoleIO::success("Гру «" + title + "» додано до щоденника!");
}

void ConsoleApp::editGame() {
    const GameEntry* original = pickGame("редагувати");
    if (!original) return;
    ConsoleIO::header("Редагування: " + original->title());

    std::cout << "  Тип проходження:\n";
    GameKind kind = GameFactory::allKinds()[ConsoleIO::askChoice("Тип", kindOptions(), indexOfKind(original->kind()))];

    // Редагуємо КОПІЮ: якщо щось піде не так, оригінал залишиться неушкодженим.
    GamePtr draft;
    if (kind == original->kind()) {
        draft = original->clone();                      // віртуальний конструктор копіювання
    } else {
        draft = GameFactory::create(kind);              // тип змінився — новий об'єкт
        draft->copyCommonFrom(*original);
    }

    fillCommonFields(*draft, false);
    ExtraFieldsForm form;
    draft->accept(form);

    std::string id = original->id();
    library_.replace(id, std::move(draft));             // original тепер недійсний!
    save();
    ConsoleIO::success("Зміни збережено.");
}

void ConsoleApp::deleteGame() {
    const GameEntry* g = pickGame("видалити");
    if (!g) return;
    if (!ConsoleIO::askYesNo("Точно видалити «" + g->title() + "»?", false)) return;
    std::string title = g->title();
    library_.remove(g->id());
    save();
    ConsoleIO::success("Запис «" + title + "» видалено.");
}

// ================================================================ фільтри ===

void ConsoleApp::configureView() {
    ConsoleIO::header("Пошук, фільтри, сортування");
    view_.search = ConsoleIO::askString("Пошук за назвою (порожньо — без пошуку, «-» — очистити)", view_.search);
    if (view_.search == "-") view_.search.clear();

    std::vector<std::string> pOpts = {"Усі платформи"};
    for (auto& s : platformOptions()) pOpts.push_back(s);
    std::size_t p = ConsoleIO::askChoice("Платформа", pOpts,
                                         view_.platform ? indexOfPlatform(*view_.platform) + 1 : 0);
    view_.platform = p == 0 ? std::nullopt : std::optional<Platform>(platforms::all()[p - 1]);

    std::vector<std::string> kOpts = {"Усі статуси"};
    for (auto& s : kindOptions()) kOpts.push_back(s);
    std::size_t k = ConsoleIO::askChoice("Статус", kOpts, view_.kind ? indexOfKind(*view_.kind) + 1 : 0);
    view_.kind = k == 0 ? std::nullopt : std::optional<GameKind>(GameFactory::allKinds()[k - 1]);

    const SortOrder orders[] = {SortOrder::DateDesc, SortOrder::DateAsc, SortOrder::RatingDesc,
                                SortOrder::RatingAsc, SortOrder::TitleAsc};
    std::vector<std::string> sOpts;
    std::size_t cur = 0;
    for (std::size_t i = 0; i < 5; ++i) {
        sOpts.push_back(sortLabel(orders[i]));
        if (orders[i] == view_.sort) cur = i;
    }
    view_.sort = orders[ConsoleIO::askChoice("Сортування", sOpts, cur)];
    showList();
}

void ConsoleApp::resetView() {
    view_ = GameQuery{};
    ConsoleIO::success("Фільтри скинуто.");
}

// ============================================================== статистика ===

void ConsoleApp::showStatistics() {
    const auto& c = ui::colors();
    StatsReport r = Statistics::compute(library_.all());
    ConsoleIO::header("Статистика прогресу");
    if (r.totalEntries == 0) {
        ConsoleIO::warning("Поки немає даних — додайте першу гру.");
        return;
    }

    auto row = [&](const std::string& label, const std::string& value) {
        std::cout << "  " << c.dim << text::fit(label, 26) << c.reset << c.bold << value << c.reset << "\n";
    };
    row("Усього записів", std::to_string(r.totalEntries));
    row("Пройдено", std::to_string(r.completed));
    row("Із них на 100% / платина", std::to_string(r.platinums));
    row("Покинуто", std::to_string(r.dropped));
    row("Середня оцінка", fmt1(r.averageRating) + " / 10");
    row("Середня (лише пройдені)", fmt1(r.averageCompletedRating) + " / 10");
    row("Сумарно годин", fmt1(r.totalHours));
    row("Середній прогрес", fmt1(r.averageProgress) + "%");
    row("Очки прогресу", fmt1(r.progressPoints));
    row("Найвища оцінка", r.bestTitle);

    auto distribution = [&](const std::string& title, const auto& map) {
        std::cout << "\n  " << c.accent << title << c.reset << "\n";
        for (const auto& kv : map) {
            int barLen = static_cast<int>(std::lround(20.0 * kv.second / r.totalEntries));
            std::string bar;
            for (int i = 0; i < barLen; ++i) bar += "■";
            std::cout << "  " << text::fit(kv.first, 18) << c.accent << text::fit(bar, 21) << c.reset << kv.second
                      << "\n";
        }
    };
    distribution("За платформами", r.byPlatform);
    distribution("За статусами", r.byStatus);

    if (!r.byYear.empty()) {
        std::cout << "\n  " << c.accent << "Пройдено по роках" << c.reset << "\n";
        for (const auto& kv : r.byYear)
            std::cout << "  " << kv.first << ": " << kv.second << "\n";
    }
    ConsoleIO::pause();
}

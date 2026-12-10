# Щоденник пройдених ігор (Game Diary)

Мініпроєкт у двох реалізаціях з **однаковою архітектурою** і **спільним форматом даних**:

| | C++ (`cpp/`) | C# (`csharp/`) |
|---|---|---|
| Інтерфейс | консоль (кольори, таблиці, кирилиця) | WPF, темна тема, картки, панель статистики |
| Стандарт | C++17, без CMake і сторонніх бібліотек | .NET 8, WPF, MVVM |
| Дані | `games.json` | `games.json` — **той самий формат** |

Файл, створений однією програмою, відкривається іншою (перевірено: кирилиця, `\uXXXX`, BOM).

---

## 1. Архітектура та ієрархія класів

```
                    ┌────────────────────────────── «abstract» GameEntry ─────────────────────────────┐
                    │ - id, title, platform, rating(1–10), finishedOn, hours, notes   (інкапсульовано) │
                    │ + сеттери з валідацією → ValidationError / ValidationException                  │
                    │ + kind() / statusLabel() / summary() / countsAsCompleted()          (абстрактні) │
                    │ + progressPercent() / completionPoints() / validate() / details()   (віртуальні) │
                    │ + clone() / accept(visitor) / toJson() / loadFrom()                              │
                    └───────────────┬──────────────────────────┬──────────────────────────┬────────────┘
                                    │                          │                          │
                     StoryGame «Main Story»    CompletionistGame «100%/Platinum»   DroppedGame «Dropped»
                     + dlcCompleted            + achievementsUnlocked/Total        + stoppedAtPercent (0–99)
                                               + isPlatinum                        + dropReason
```

Допоміжні модулі (однакові в обох мовах):

| Шар | C++ | C# | Роль |
|---|---|---|---|
| Моделі | `GameEntry`, `StoryGame`, `CompletionistGame`, `DroppedGame`, `Platform`, `GameVisitor` | ті самі класи + `GameKind`, `ValidationException` | дані, валідація, поліморфна поведінка |
| Фабрика | `GameFactory` (реєстр `typeKey → creator`) | `GameFactory` (словник `GameKind → Func`) | єдине місце, що знає конкретні класи |
| Колекція | `GameLibrary` — `vector<unique_ptr<GameEntry>>` | `GameLibrary` — `List<GameEntry>` | додати/замінити/видалити, пошук, фільтри, сортування |
| Статистика | `Statistics` → `StatsReport` | `StatisticsService` → `StatsReport` | лічильники, середні, розподіли |
| Сховище | `IStorage` ← `JsonStorage` (+ власний мінімальний `Json`) | `IGameRepository` ← `JsonGameRepository` (System.Text.Json) | збереження/завантаження |
| UI | `ConsoleIO`, `ConsoleApp` | `MainViewModel`, `MainWindow`, `GameEditorWindow`, `IDialogService` | взаємодія з користувачем |

### Де саме працює поліморфізм

Єдина колекція базового типу (`vector<unique_ptr<GameEntry>>` / `List<GameEntry>`) містить об'єкти всіх трьох класів, і код, що її обходить, **не знає конкретних типів**:

| Метод | StoryGame | CompletionistGame | DroppedGame | Де використовується |
|---|---|---|---|---|
| `statusLabel()` | «Сюжет» / «Сюжет + DLC» | «100% / Платина» / «Комплішн» | «Покинуто» | таблиця, картки, розподіл за статусами |
| `summary()` | «Сюжет пройдено · 140 год · з DLC» | «Досягнення 38/42 (90%) · 118 год» | «Покинуто на 30% · 24 год · причина» | другий рядок у списку / картці |
| `countsAsCompleted()` | true | true | **false** | «Пройдено», «Покинуто», середня оцінка пройдених |
| `progressPercent()` | 100 | частка досягнень | на якому % покинуто | смужка прогресу, середній прогрес |
| `completionPoints()` | 1 (+0.25 за DLC) | 1 + 0.5·частка | 0.5·прогрес | «Очки прогресу» |
| `validate()` | базова | + unlocked ≤ total | базова | перед збереженням і після завантаження |
| `details()` (C++) | + рядок DLC | + досягнення, платина | + прогрес, причина | екран «Деталі запису» |
| `writeExtra/readExtra` (C++) | `dlcCompleted` | `achievements*` | `stoppedAtPercent`, `dropReason` | JSON |

Похідні методи **доповнюють** базові (`GameEntry::details()` / `base.PointsCore`), а не дублюють їх.

### Нюанси C++

* **Абстрактний клас** з чисто віртуальними методами (`= 0`) і **віртуальним деструктором** — без нього `unique_ptr<GameEntry>` не викликав би деструктор похідного класу.
* **Розумні вказівники.** `GameLibrary` володіє записами через `unique_ptr` (одноосібне володіння, автоматичне звільнення). Назовні віддаються лише `const GameEntry*` — спостерігачі без права володіння й зміни.
* **`clone()` — «віртуальний конструктор копіювання».** Редагування йде на копії; `library.replace()` підміняє вказівник лише після успішного вводу, старий об'єкт знищується автоматично.
* **Visitor (`accept` / `GameVisitor`)** — подвійна диспетчеризація: консольна форма `ExtraFieldsForm` питає поля конкретного типу без `dynamic_cast` і `switch`.
* **NVI / Template Method у серіалізації:** невіртуальні `toJson()` / `loadFrom()` пишуть спільні поля, а віртуальні `protected` гачки `writeExtra()` / `readExtra()` — специфічні.
* Конструктори бази `protected` — створити «просто GameEntry» неможливо, лише через фабрику.
* `final` на похідних класах — ієрархія навмисно закрита від подальшого наслідування.

### Нюанси C#

* **Абстрактний клас + атрибути `[JsonPolymorphic]` / `[JsonDerivedType]`** — System.Text.Json сам пише й читає поле-дискримінатор `"type"` і створює потрібний похідний клас.
* **NVI для властивостей:** публічні `StatusLabel`, `Summary`, `Progress`… — невіртуальні (зручно прив'язувати в XAML і позначати `[JsonIgnore]`), а всередині викликають `protected abstract`/`virtual` «ядра» (`BuildSummary()`, `PointsCore`…).
* **`Clone()` через `MemberwiseClone()`** вже створює об'єкт реального типу — не треба перевизначати в кожному класі, як у C++.
* Замість Visitor форма використовує **pattern matching** (`switch (entry) { case StoryGame s: … }`) — ідіоматичний для C# спосіб; Visitor теж можна реалізувати.
* **Інтерфейси** `IGameRepository` та `IDialogService` + впровадження залежностей через конструктор `MainViewModel` (composition root — `App.OnStartup`).
* **MVVM:** `ObservableObject` (INotifyPropertyChanged), `RelayCommand` (ICommand), `ObservableCollection<GameEntry>`. Картка в XAML має `DataType="GameEntry"` — **один шаблон на всі типи**, колір бейджа/смужки визначається `DataTrigger` по `Kind`.

### Валідація (обидві версії)

| Поле | Правило |
|---|---|
| Назва | не порожня, ≤ 100 символів (пробіли по краях обрізаються) |
| Оцінка | ціле 1–10 |
| Дата | коректна календарна дата, не в майбутньому |
| Години | 0–10000 (приймається і `12,5`, і `12.5`) |
| Відгук | ≤ 500 символів |
| Досягнення | total 1–5000, 0 ≤ unlocked ≤ total |
| Покинуто на | 0–99 % |

Сеттери кидають `ValidationError` (C++) / `ValidationException` (C#); UI перехоплює саме цей тип і показує повідомлення, а консоль просить ввести поле ще раз.

---

## 2. Структура файлів

```
щоденник пройдених ігор/
├── README.md
├── sample-games.json                 ← демо-дані (6 ігор) для обох версій
├── run_cpp.bat / run_csharp.bat      ← збірка і запуск в один клік
├── diagrams/                         ← use-case та UML-діаграма класів
├── cpp/
│   ├── build.bat                     ← збірка однією командою
│   ├── tasks.json                    ← перенесіть у cpp/.vscode/ для Ctrl+Shift+B
│   └── src/
│       ├── main.cpp
│       ├── core/        Date, Json (мінімальний парсер/запис), TextUtil (UTF-8)
│       ├── models/      GameEntry, StoryGame, CompletionistGame, DroppedGame,
│       │                Platform, GameVisitor, GameFactory
│       ├── services/    GameLibrary, Statistics, IStorage, JsonStorage
│       └── ui/          ConsoleIO, ConsoleApp
└── csharp/
    ├── GameDiary.sln
    └── GameDiary.Wpf/
        ├── GameDiary.Wpf.csproj
        ├── App.xaml(.cs)             ← composition root
        ├── Themes/DarkTheme.xaml     ← палітра і стилі всіх контролів
        ├── Models/      GameEntry, StoryGame, CompletionistGame, DroppedGame,
        │                Platform, GameKind, GameFactory
        ├── Services/    GameLibrary, StatisticsService, IGameRepository,
        │                JsonGameRepository, IDialogService
        ├── ViewModels/  ObservableObject, RelayCommand (+FilterOption), MainViewModel
        └── Views/       MainWindow, GameEditorWindow, ConfirmWindow,
                         DialogService, WindowTheme (темний заголовок вікна)
```

---

## 3. Запуск

**Найпростіше:** двічі клацніть `run_cpp.bat` або `run_csharp.bat` у корені папки. Скрипти самі зберуть проєкт, створять `games.json` з демо-даних і запустять програму; обидві версії працюють з одним і тим самим `games.json`. `run_cpp.bat` автоматично бере свіжий MinGW, вбудований у CLion.

### C++ (VS Code, без CMake)

Потрібен **MinGW-w64 g++ 9 або новіший** (`g++ --version`). Старий g++ (без C++17) дасть помилку `optional: No such file or directory`; тоді користуйтеся `run_cpp.bat`, який бере компілятор із CLion.

1. Відкрийте папку `cpp` у VS Code.
2. Створіть папку `cpp/.vscode` і перенесіть туди `cpp/tasks.json` — тоді `Ctrl+Shift+B` → «Зібрати GameDiary (g++)». Або просто в терміналі:
   ```
   cd cpp
   build.bat
   ```
   або вручну:
   ```
   g++ -std=c++17 -O2 -Isrc src/main.cpp src/core/*.cpp src/models/*.cpp src/services/*.cpp src/ui/*.cpp -o GameDiary.exe
   ```
   (деякі збірки MinGW не розкривають `*.cpp` — тоді перелічіть файли, як у `build.bat`)
   ```
   ```
3. Запуск: `GameDiary.exe` (дані у `games.json` у поточній папці) або `GameDiary.exe ..\sample-games.json`.

Нотатки:
* Якщо g++ 8 скаржиться на `std::filesystem`, додайте в кінець команди `-lstdc++fs`.
* MSVC: `cl /std:c++17 /utf-8 /EHsc /Isrc src\main.cpp src\core\*.cpp src\models\*.cpp src\services\*.cpp src\ui\*.cpp /Fe:GameDiary.exe` (ключ `/utf-8` обов'язковий через кирилицю в коді).
* Кирилиця у вводі працює через `ReadConsoleW` (звичайний `cin` у Windows її губить). Найкраще виглядає у Windows Terminal або терміналі VS Code.

### C# (WPF)

Потрібен **.NET SDK 8 або новіший** (`dotnet --version`) і Windows. У проєкті ввімкнено `RollForward=Major`, тож програма запускається й на новішому .NET без окремого runtime 8.

```
cd csharp\GameDiary.Wpf
dotnet run
```
або відкрийте `csharp\GameDiary.sln` у Visual Studio 2022 → F5.

* За замовчуванням дані в `Документи\GameDiary\games.json`.
* Щоб відкрити демо-дані або файл C++-версії:
  `dotnet run -- "..\..\sample-games.json"` (або `GameDiary.exe шлях\до\games.json`).

### Спільні дані
Обидві програми зберігають після кожної зміни (спершу у `.tmp`, потім атомарна заміна). Якщо файл пошкоджено, поруч створюється `*.broken.bak`, і програма стартує з порожнім щоденником. Записи невідомого типу або з невалідними полями пропускаються з попередженням.

---

## 4. Як розвивати проєкт

**Новий тип запису** (наприклад, `InProgressGame` — «граю зараз»):
1. Клас-нащадок з власними полями, валідацією і перевизначеними методами.
2. C++: рядок у реєстрі `GameFactory`, метод `visit()` у `GameVisitor` (компілятор сам покаже, де ще треба дописати). C#: рядок у `GameFactory` + `[JsonDerivedType]`, `case` у формі.
3. Статистика, список і збереження запрацюють **без змін** — у цьому і сенс поліморфізму.

**Ідеї функцій:**
* Окрема сутність `PlaySession` (дата, тривалість) з композицією в `GameEntry` → графік активності по місяцях.
* Теги/жанри, «улюблене», обкладинки (WPF: `Image` у картці, шлях у JSON).
* Експорт у CSV — нова реалізація `IStorage` / `IGameRepository` (Strategy).
* Undo/Redo через патерн Command (у WPF вже є `ICommand`).
* Графіки в WPF (LiveCharts2 або ScottPlot), фільтр за роком, пошук з підсвіткою.
* Юніт-тести: xUnit для `GameLibrary`/`StatisticsService` (завдяки `IDialogService` ViewModel тестується без вікон), doctest/Catch2 для C++.
* SQLite замість JSON, коли записів стане сотні.
* Об'єднати версії: C++-ядро як DLL + C#-інтерфейс через P/Invoke.

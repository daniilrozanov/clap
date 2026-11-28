# 1. Контекст и цель

Подготовить `clap` к согласованному API и реализовать соответствующий парсер.
Это задание для будущей сессии; при составлении этого плана реализация не менялась.
План самодостаточен, но перед работой необходимо перечитать `AGENTS.md`,
`CAPABILITIES.md` и `README.md`: они могут измениться после его создания.

`clap` — header-only библиотека C++26 с reflection-аннотациями, без runtime-зависимостей.
Публичная точка подключения — `<clap/clap.h>`. Все инструменты и зависимости
предоставляются Nix. Фактическая текущая конфигурация требует GCC >= 16
с `-std=c++26 -freflection`; в проверенном окружении используется GCC 16.2.
Не обещать поддержку Clang/MSVC, которой нет в текущем `CMakeLists.txt`,
и не добавлять модули в рамках этого изменения.

## 1.1. Почему нужна не только замена сигнатуры

В исходном `include/clap/clap.h`:

- `parse_fn::operator()` в строках 462–469 только создаёт `T args;` и возвращает его.
  Токены не разбираются. `inline constexpr parse_fn parse` не является целевым API.
- `detail::argument` в строках 227–380 хранит максимум одно короткое и одно длинное
  имя, а действие задаёт всему полю. Это несовместимо с несколькими aliases
  и разными действиями aliases одного поля.
- Есть часть вывода метаданных и проверок объявлений, но нет рабочего runtime-парсера,
  конвертеров, дерева команд, результатов запросов, диагностики и статической справки.
- Старые проверки имён расходятся с новым контрактом: разрешают цифры в short names
  и запрещают допустимые uppercase/underscore/dot в long names.
- Существующие 15 тестов проверяют преимущественно метаданные, не целевой `parse`.

Цель — реализовать контракт раздела 2, сохранить полезные существующие регрессии
и добавить проверки через публичный API. `CAPABILITIES.md` и `README.md` описывают
согласованную цель, а не уже реализованные возможности. Нельзя объявлять отсутствие
реализации основанием для изменения требований.

## 1.2. Границы работы и исходное состояние

- Не добавлять пользовательские конвертеры/валидаторы, `after_separator`,
  command-level policies, новые контейнеры или форматирование вывода.
- Не менять версию проекта и не добавлять зависимости.
- Не редактировать `build/`, `vendor/`, `*.generated.*` вручную.
- На момент составления плана уже есть изменения `CAPABILITIES.md`, новый
  `README.md` и пользовательское добавление `.envrc`. Не сбрасывать их.
- Номера строк ниже относятся к исходному 475-строчному `clap.h`.
  После первых изменений ориентироваться на указанные символы.
- Сохранить один публичный заголовок и реализовать новые внутренние компоненты
  в `clap::detail` внутри него. Выделение внутренних заголовков можно выполнить
  отдельным рефакторингом; оно не требуется для изменения API.

Проверенные технические предпосылки, **не готовая реализация**:

1. На GCC 16.2 компилируется structural NTTP `settings` с нормализованными
   строками и гетерогенным списком short/long names.
   Использованы `std::define_static_string` и `std::define_static_array`.
2. Компилируется доступ `object.[:members[I]:]` в шаблоне с compile-time индексом.
3. Неперехваченный `std::meta::exception` в consteval-проверке выводит `what()`
   в диагностике GCC. Это позволяет проверять категорию compile-fail, а не только
   ненулевой код компилятора.

# 2. Спецификация нового API

В этом разделе зафиксирован согласованный публичный контракт.
Названия внутренних структур в разделе 4 — предложение по реализации,
а не дополнительные публичные customization points.

## 2.1. Точки входа, результаты и диагностика

Определения находятся в `namespace clap`:

```cpp
enum class repeat_policy {
    last_wins,
    error,
};

struct help_request {
    std::string_view text;
};

struct version_request {
    std::string text;
};

enum class parse_errc {
    unknown_option,
    missing_value,
    unexpected_value,
    invalid_value,
    repeated_argument,
    unexpected_argument,
    unknown_command,
    missing_required_argument,
    missing_command,
};

struct parse_error {
    parse_errc code;
    std::string message;
    std::optional<std::size_t> argument_index;
};

template <typename Args>
using parse_result = std::expected<
    std::variant<Args, help_request, version_request>, parse_error>;

template <typename Args, settings Settings = settings{}>
parse_result<Args> parse(int argc, const char* const* argv);

template <typename Args, settings Settings = settings{}>
parse_result<Args> parse(std::span<const std::string_view> arguments);
```

`settings` определяется до шаблонов `parse`. Возвращаемый тип не зависит
от включённых built-ins. Вместо callable object нужны именно шаблоны функций:
`clap::parse<Args>(...)` и `clap::parse<Args, options>(...)`.

- `argc/argv` пропускает `argv[0]`; span содержит только токены аргументов.
  Вызов из обычного `main(int, char**)` должен компилироваться без casts.
- Обе точки входа используют один парсер и отличаются адаптацией входа
  и базой диагностических индексов. Единую строку команды библиотека не токенизирует.
- `Args` — только полностью успешный результат. Ошибка возвращается
  через `std::unexpected(parse_error{...})`, без частичных аргументов.
- Help/version — успешные terminal outcomes в `variant`, не ошибки.
- `parse` **не `noexcept`**. C++ exceptions от инициализаторов, конструкторов,
  строк/контейнеров и выделения памяти распространяются наружу.
  Не делать `catch (...)` с переводом таких исключений в CLI error.
- Библиотека не печатает, не вызывает `exit`, не меняет вход.
  Строковые значения, version и сообщения ошибок владеют данными.
  `help_request::text` ссылается на статическое хранилище.

## 2.2. Аннотации: точная согласованная форма использования

Здесь фиксируется callable/marker interface. Конкретные backing types,
включая существующие `*_t`, и точные return types фабрик не являются
согласованным публичным интерфейсом.

| Форма | Применение и смысл |
| --- | --- |
| `[[=clap::short_arg]]` | Поле: short name из первого символа идентификатора |
| `[[=clap::short_arg('o')]]` | Поле: явный short name |
| `[[=clap::short_arg('q', constant)]]` | Это имя присваивает константу, не читает значение |
| `[[=clap::long_arg]]` | Поле: long name из kebab-case идентификатора |
| `[[=clap::long_arg("output")]]` | Поле: явный long name |
| `[[=clap::long_arg("json", Format::Json)]]` | Это имя присваивает константу |
| `[[=clap::count]]` | Поле: счётчик |
| `[[=clap::subcommand]]` | Поле: selector на `std::variant` |
| `[[=clap::remainder]]` | Поле: сырой позиционный хвост |
| `[[=clap::description("...")]]` | Поле, тип команды или enumerator: текст справки |
| `[[=clap::value_name("FILE")]]` | Поле: placeholder справки |
| `[[=clap::on_repeat(clap::repeat_policy::error)]]` | Поле: override политики повторов |
| `[[=clap::negative_names(true)]]` / `false` | Boolean flag field: override генерации inverse names |
| `[[=clap::command_name]]` / `command_name("rm")` | Тип команды: inferred/explicit alias |
| `[[=clap::enum_name]]` / `enum_name("json")` | Enumerator: identifier/explicit text alias |

Short/long names можно повторять для нескольких aliases. `command_name` и
`enum_name` тоже повторяемые. Повтор одного и того же итогового имени — ошибка,
даже на том же поле/элементе.

`description`, `value_name`, `count`, `subcommand`, `remainder`, `on_repeat`,
`negative_names` — singleton-аннотации. Их повтор — compile-time ошибка,
даже если значения совпали. Известная аннотация на неподходящем target —
ошибка, а не молча проигнорированная настройка.

`value_name` меняет только помощь. По умолчанию `outputFile` даёт `OUTPUT_FILE`
через kebab-case, uppercase и замену `-` на `_`. Разрешены labels для обычных
значений, элементов коллекций, selector и raw tail. У смешанных aliases label
показывается только у value-taking names. На wholly zero-value field,
включая flag/counter или constant-only scalar, явный label запрещён.

Устаревшие заглушки `position`, `help<T, N>`, пустые `value_name`/`subcommand`
не описывают целевой API. Не сохранять их как новые обещания совместимости.
Новые формы `description`, `value_name` и `subcommand` должны работать именно
как показанные annotation expressions.

## 2.3. Compile-time settings

`settings` — aggregate, пригодный как structural non-type template argument.
Согласованы имена полей, синтаксис и смысл, но не имена типов их внутреннего хранения:

| Поле, в предлагаемом порядке объявления | Значение по умолчанию / смысл |
| --- | --- |
| `on_repeat` | `repeat_policy::last_wins` |
| `negative_names` | `false` |
| `help` | `true` |
| `help_names` | `{short_arg('h'), long_arg("help")}` |
| `version` | Не задано: version request выключен |
| `version_names` | `{long_arg("version")}` |

Порядок выше — выбор реализации, сохраняющий designated initializers из README;
согласованы сами поля и следующие формы использования:

```cpp
constexpr clap::settings options{
    .on_repeat = clap::repeat_policy::error,
    .negative_names = true,
    .help_names = {
        clap::short_arg('H'),
        clap::long_arg("usage"),
    },
    .version = "app 1.2.3",
    .version_names = {
        clap::short_arg('V'),
        clap::long_arg("version"),
    },
};
```

- Иерархия — глобальные settings всего дерева, затем applicable field overrides.
  Начального слоя настроек типов команд нет.
- Built-in name lists заменяют defaults, а не дополняют их.
  Нужны обычные braces, **не `clap::names`**.
- Элементы списков — только явные short/long names, без constant actions.
  При включённом request список непустой.
- Нормализовать строки и массивы в стабильное compile-time storage.
  Нельзя хранить указатель на временный `initializer_list`, его элементы
  или напрямую на литерал, недопустимый в reflection constant.
- Не задавать сами члены structural `settings` типами `std::string`,
  `std::vector`, `std::span`, `std::string_view`, `std::optional`:
  эти типы не дают требуемую structural representation.
  Использование стандартных view/container как временных consteval-значений допустимо.
- Для version внутренне различать «не задано» и предоставленный текст,
  не использовать пустоту строки как единственный признак enablement.
- `on_repeat` применим только к ordinary named singles/flags.
  Глобальный `error` не запрещает accumulation коллекций и counters.
  Явный override на positional, counter, collection, selector или raw tail запрещён.
- `negative_names` на поле применим только к named `bool`/`optional<bool>`.

## 2.4. Допустимые структуры, типы и инициализация

Каждый root/command type — aggregate с публичными non-static data members,
валидным `Args{}` и возможностью move construction. Не требовать copy/move
assignment всей структуры; не заменять это требование более сильным `std::movable`.
Запрещены user-declared constructors, bases, unions и anonymous unions.
Поля не могут быть references, cv-qualified, bit-fields или C-arrays.
Методы, static members и nested types сами по себе не являются аргументами.
Каждое instance field должно иметь поддерживаемую роль; `ignore` не предусмотрен.

Поддерживаются `T`, `std::optional<T>`, `std::vector<T>`, где `T`:

| Тип | Интерпретация |
| --- | --- |
| `short`, `int`, `long`, `long long` и unsigned counterparts | Десятичное целое |
| `signed char`, `unsigned char` | Десятичное число в диапазоне типа |
| `float`, `double`, `long double` | Десятичное floating-point значение |
| `char` | Ровно один байт |
| `bool` | Named flag либо positional textual Boolean |
| `std::string` | Owned неизменённый текст |
| Enum | Identifier или согласованный text alias |

Typedefs следуют underlying C++ type, включая `int8_t`/`uint8_t`.
Wide/UTF character types, borrowing string receivers, raw pointers,
`array`, `set`, arbitrary ranges и пользовательские value types не поддерживаются.
Все вложенные wrappers, например `optional<vector<T>>`, `vector<optional<T>>`,
`optional<optional<T>>`, `vector<vector<T>>`, запрещены.

Named `bool`/`optional<bool>` — zero-value flags.
Named `vector<bool>` запрещён. Positional `bool`, `optional<bool>`,
`vector<bool>` получают текст и используют Boolean conversion.

| Поле при отсутствии CLI assignment | Результат |
| --- | --- |
| Ordinary scalar без explicit member initializer | Missing-required error |
| Ordinary scalar с initializer | Сохранить его значение |
| `optional<T>` без initializer / с initializer | `nullopt` / сохранить initializer |
| Named `bool` без initializer / с initializer | `false` / сохранить initializer |
| Ordinary `vector<T>` без initializer / с initializer | Пустой / сохранить initializer |
| Counter | Ноль после сброса |
| Remainder | Пустой после сброса |
| Required selector | Не считать default variant alternative выбором пользователя |
| Selector с первым `monostate` | Без выбора остаётся `monostate` |

`has_default_member_initializer` нужно проверять reflection-метаданными.
Не путать default construction `std::string input;` с CLI default.
Отдельной requiredness-аннотации и минимального размера vector нет.
Constant-only ordinary scalar без initializer тоже required.

До чтения первого токена создаётся `Args{}`, затем counter/raw fields сбрасываются.
Initializer side effects и exceptions не подавляются даже для переопределённых
значений, help/version/error. CLI assignment не пересчитывает defaults других полей:
при `threads = 4; queue = threads * 2;` ввод `--threads 8` оставляет `queue == 8`.
Compile-time schema/help generation не выполняет эти инициализаторы.
У выбранных дочерних объектов также должны применяться counter/raw resets;
неоднозначность повторного создания default variant alternative отмечена в §2.12.

## 2.5. Имена и действия отдельных aliases

- Short: ровно одна ASCII letter `[A-Za-z]`, не digit.
  Inferred short — буквально первый символ identifier; `_threads` не даёт `t`.
- Long: непустое `[A-Za-z0-9][A-Za-z0-9_.-]*`, без `--` в объявлении.
  Explicit name не преобразуется. `LogLevel`, `log_level`, `log.level`,
  `log-level` различны. Unicode names не входят в начальный API.
- Inferred long — kebab-case identifier. Сохранить существующие проверенные
  snake/camel/Pascal/acronym transformations; неизвестные края см. §2.12.
- Matching exact, case-sensitive, без сокращений и поиска «свободной» short letter.
- Внутри команды уникальны все short names и отдельно все long names,
  включая aliases одного поля, generated names и включённые built-ins.
  `-o` и `--o` не конфликтуют. У parent/child/siblings независимые option namespaces.

У каждого имени ровно одно действие:

1. Explicit second argument `constant` → присвоить constant, consume zero.
2. Иначе имя Boolean flag → присвоить `true`, consume zero.
3. Иначе имя counter → increment by one, consume zero.
4. Иначе → consume ровно одно textual value.

При `negative_names = true` генерировать `--no-<alias>` для каждого positive
long Boolean alias. Не генерировать short inverse или inverse для уже false-action.
Field override выигрывает у global setting.
Explicit false aliases работают и при `negative_names(false)`.
Префиксы `no-`/`disable-` сами по себе не меняют действие.
Generated names проходят те же collision checks.

## 2.6. Constants, repetition и collections

Constant compatibility проверяется при построении схемы без textual conversion.
Для `optional<T>` проверяется `T`. Constants на collections запрещены.

| Target | Constant | Результат |
| --- | --- | --- |
| `unsigned` | `0` / `-1` | Допустимо / ошибка |
| `int` | `1.5` | Ошибка |
| `double` | `3` | Допустимо |
| `float` | `3.14` / `3.14f` | Ошибка потери точности / допустимо |
| `bool` | `false` / `0` | Допустимо / ошибка |
| Enum `Format` | `Format::Json` / другой enum / `"Json"` / `1` | Только первый допустим |
| `std::string` | `"result.txt"` | Допустимо, runtime result владеет текстом |

Одинаковые типы совместимы. Cross-numeric conversion допускается только
с точным представлением конкретного значения и без выхода из диапазона.
Не сводить проверку к `std::is_convertible` или narrowing warnings.
Поддержка дополнительных форм compile-time text не должна менять обязательную
поддержку string literals или превращаться в converter customization API.

Ordinary named singles/flags используют last assignment wins либо error-on-repeat.
Seen state общий для всех aliases поля, включая constants и generated inverses.
Initializer не является occurrence. Ошибка первого значения не скрывается
последующим корректным assignment.

Counter — named single integral; `countable_type<T>` остаётся `std::integral<T>`,
но проверка роли дополнительно исключает `bool` и все character types, включая
`signed char`/`unsigned char`. Counters не optional, не positional и не collections.
Initializer выполняется, затем значение сбрасывается в zero.
Aliases могут increment или assign совместимую constant. Actions идут в порядке
ввода: `-v --debug -v` при `debug = 3` даёт 4. Проверять overflow до increment,
без signed UB, wraparound или saturation.

Ordinary vectors: первый CLI element заменяет defaults, последующие append
в порядке ввода, в том числе через разные aliases. Если elements не было,
defaults сохраняются. Пустой строковый element — один element, не empty collection.
Каждое named occurrence consumes один element; `--include a b` не поглощает `b`.
Comma splitting и constant-append отсутствуют.

## 2.7. Преобразование текстовых значений

- Потреблять весь токен; не trim, не использовать locale-dependent parsing.
- Integers — decimal, signed допускают знак, `010 == 10`.
  Unsigned отвергают любой minus, включая `-0`.
  Пустое, `12workers`, `" 12 "` и out-of-range — invalid value.
- Floating-point — decimal point/exponent; принимаются `1.5`, `.5`, `1.`,
  `1e3`, `-2.5e-2`. Hex/binary, digit separators, `inf`, `nan` запрещены.
  Conversion/arithmetic overflow — ошибки. Неописанные края — §2.12.
- `char`: ровно один байт; UTF-8 multibyte sequence не является одним `char`.
  `signed char`/`unsigned char` — числа, не этот converter.
- Text Boolean: только `0`, `1`, `true`, `false`, `t`, `f`,
  ASCII case-insensitive. `yes/no/on/off` запрещены.
- String: сохранить байты без модификации и независимо от lifetime input.
  Не проверять существование файлов или бизнес-ограничения.
- Enum: exact identifier по умолчанию. Explicit `enum_name` заменяют identifier,
  bare `enum_name` добавляет identifier в список. Underlying integers автоматически
  не принимаются. Duplicate aliases внутри enum запрещены даже при одинаковых
  underlying values. Enum aliases — значения, не option names; option alphabet
  к ним не применять.
- Каждое реально принятое assignment сразу проходит conversion/range checks.
  Не пересортировывать assignments и не откладывать conversion до final value.
  Пример будущей пользовательской validation в `CAPABILITIES.md` не даёт
  разрешения реализовать `validate` сейчас.

## 2.8. Token routing и positional layout

- Long: `--name value` или `--name=value`, split только по первому `=`.
  `--output=a=b` передаёт `a=b`, `--output=` — пустую строку.
- Value-taking name без attached value безусловно забирает следующий токен:
  `--help`, `--`, `-10`, command name — всё может быть его значением.
  Только отсутствие следующего токена даёт missing value.
- Zero-value long action с `=...` даёт unexpected value.
  `--color=false` не является Boolean assignment.
- Short group сканируется слева направо. Zero-value actions продолжают группу.
  Первый consuming action забирает весь suffix либо следующий токен.
  `-vqo file` и `-vqofile` эквивалентны при counter `v`, flag `q`, value `o`.
- `=` в short forms не специальный: `-o=file` → `=file`, `-o=` → `=`.
  `-q=false` — ошибка члена группы `=`, а не textual flag.
- Options могут быть до/между/после ordinary positions, включая ordinary vector.
  Неизвестный option или short-group member — ошибка, не positional fallback.
- Lone `-` — обычное значение без stdin/stdout semantics.
- Лексически корректные negative decimal tokens, включая `-10`, `-0.5`, `-.5`,
  `-1e3`, идут в positional routing независимо от типа/диапазона receiver.
  `-1e3` для `int` даёт conversion error, без retry.
  `-10file` такой льготы не имеет; после separator его можно передать буквально.
- Positional порядок определяется только positional fields:
  required singles → optional singles → максимум один ordinary trailing vector.
  Required-after-optional, несколько vectors и singles после vector запрещены.
- Заполнение greedy слева направо, без skipping/backtracking.
  `int retries = 3; optional<string> label;` на токене `batch` не перескакивает
  к `label`, а сообщает conversion error для `retries`.
  Токены под required tail после variadic receiver не резервируются.

## 2.9. Команды, separator и remainder

`subcommand` применяется к `std::variant<Command...>`.
Без `monostate` выбор required; один `std::monostate` первым alternative разрешает
отсутствие выбора. `optional<variant<...>>` не предусмотрен.
Explicit member initializer у selector запрещён.
Default-constructed first variant alternative — storage state, не selection.

У одной команды максимум один selector. Перед ним разрешены только required
single parent positions; optional/variadic positions запрещены. После него
parent positions нет. Named collections/counters у parent разрешены.
Child может иметь следующий selector.

Command names задаются на type definition:

```cpp
struct [[=clap::command_name, =clap::command_name("rm")]] Remove {};
```

Без `command_name` infer kebab-case type name. Explicit names заменяют inference;
bare marker включает inferred name. Aliases unique среди alternatives одного
parent. Первое имя canonical и используется в static help даже при выборе alias.
После selection используются только child options; parent fallback нет.
`app add list` не выбирает sibling `list`, если `add` уже выбран.
При неизвестном command token — unknown command.

Ordinary `--`:

- Удаляется и отключает options/groups/help/subcommands до конца invocation,
  не только одного уровня. Последующие `--` — literal data.
- Не переключает receiver и не отключает conversion positional values.
- Не удовлетворяет required fields/selector.
- Если взят как значение named option, separator вообще не обрабатывается.

`remainder`:

- Только последний positional `std::vector<std::string>`, максимум один на команду.
  Нельзя names, `count`, ordinary variadic prefix или сосуществующий selector layout.
- После заполнения positional prefix немедленно включает raw capture,
  **до** проверки следующего токена на известные names/help/`--`.
- Без prefix raw mode активен с первого токена; пользовательские named fields
  в такой схеме запрещены как недостижимые. Built-ins — открытый пункт §2.12.
- Сбрасывается в empty независимо от initializer; все следующие tokens
  копируются точно, без `=` splitting, conversion и special name processing.
- Если raw mode уже активен, `--` сохраняется. Если separator встретился
  до raw mode, первый separator удаляется по обычному правилу.

Для схемы `Run{string image; [[=remainder]] vector<string> command;}`:
`ubuntu -- echo --help` → `image="ubuntu"`, tail `{"--","echo","--help"}`;
`-- ubuntu echo --help` → tail `{"echo","--help"}`.
Отдельного `after_separator` receiver нет.

## 2.10. Статическая помощь и version

- Help включён в каждой команде по умолчанию: `-h`, `--help`.
  `.help=false` отключает built-in, configurable names заменяют default list.
- Help компилируется из schema: canonical invocation path, names/aliases/actions,
  positions, requiredness, placeholders, repeatability, commands, descriptions.
  Значения runtime defaults автоматически не отображаются.
- Runtime `argv[0]`, terminal width и environment не влияют на текст.
  `help_request::text` — `std::string_view` в static storage.
  Не добавлять публичный `format_help`.
- Help распознаётся в обычном потоке, не prescan. Missing requirements не мешают
  распознанному request, ранняя ошибка остаётся ошибкой, поздние tokens игнорируются.
- `--unknown --help` — unknown option; `--help --unknown` — help.
  `--output --help` отдаёт `--help` в output. После ordinary separator или
  начала raw capture help names — данные.
- `.version` включает version request только на root, default name `--version`,
  без default short name. Текст полностью задаёт application.
  В child родительский built-in version не ищется.
- Version возвращается owned `std::string`, а не view.
  Terminal processing и обход missing requirements аналогичны help.

Точная верстка справки не согласована. Выбрать простой стабильный compile-time layout,
описать его как implementation choice и тестировать содержание; не выдавать
выбранные пробелы/переносы за отдельное требование прежнего обсуждения.

## 2.11. Ошибки и границы проверки

| Ситуация | `parse_errc` | Ответственный token |
| --- | --- | --- |
| Неизвестный option / short-group member | `unknown_option` | Весь option/group token |
| Consuming option в конце | `missing_value` | Его option token |
| Attached value у zero-value long name | `unexpected_value` | Его option token |
| Conversion, range или counter overflow | `invalid_value` | Value token, либо action token |
| Запрещённый повтор ordinary named field | `repeated_argument` | Второе occurrence |
| Некуда направить обычное positional value | `unexpected_argument` | Этот token |
| Неизвестное имя при активном selector | `unknown_command` | Command token |
| Отсутствует required field к завершению | `missing_required_argument` | Нет: `nullopt` |
| Отсутствует required command к завершению | `missing_command` | Нет: `nullopt` |

Для значения отдельным токеном индекс указывает на него, а не на option:

| Input | Индекс |
| --- | --- |
| `argv={"app","--threads","bad"}` | 2 |
| `argv={"app","--threads=bad"}` | 1 |
| `argv={"app","--threads"}` | 1 |
| span `{"--threads","bad"}` | 1 |

Индекс всегда относится к исходному вводу; не сбрасывается в child,
не меняется от slicing или разбиения short group/long attached value.
Для сообщений включать имя аргумента/команды и полезный контекст.
Точная формулировка сообщения не закреплена; тесты не должны зависеть
от случайной пунктуации. При нескольких нарушениях на одном токене — §2.12.

Schema errors, включая conflicts, unsupported types/layouts, incompatible constants
и неверные annotations, обнаруживаются в compile time при инстанцировании `parse`,
а не становятся `parse_error`. Проверяется всё достижимое дерево типов,
включая невыбранные alternatives. Не возвращать CLI success для invalid schema.
Конфликты объявлений не разрешаются runtime repetition policy.
Application сама проверяет cross-field dependencies, exclusions и бизнес-правила.

## 2.12. Открытые решения, отложенные предложения и риски

Не задавать пользователю весь список как блокирующий вопрос перед началом.
Продолжать независимые шаги; согласовать пункт **до** реализации/фиксации тестами
поведения, которое от него зависит. Записывать ответ в `CAPABILITIES.md` и этот план.

**Открытые пункты из `CAPABILITIES.md` §12:**

1. Остаточные numeric lexical edges и kebab-case edges. В частности, не считать
   incidental behavior `from_chars` решением для unsigned leading `+`,
   floating underflow и ещё неописанных форм. Согласованный signed sign
   и перечисленные decimal forms уже обязательны.
2. Immediately active remainder против default help и включённого root version:
   запрет схемы, специальная достижимость built-ins или иное правило не выбраны.
   Независимые raw tests использовать с `.help=false` и version not configured.
   Raw с непустым prefix реализуется без этого решения.
3. Возможный separator-disable setting: начального spelling нет.
   Реализовать обычный `--`, не изобретать поле settings.
4. Будущие user validation of defaults, help layout customization и command policies
   относятся к отложенному дизайну, не блокируют начальный parser.

**Неуточнённые края, обнаруженные при техническом планировании:**

5. `Args{}` уже создаёт first alternative required variant, включая её member
   initializers. При выборе этой же команды можно использовать существующий объект
   либо заново `emplace` его. Точное число повторных side effects не оговорено.
   Нельзя обещать, что невыбранные initializers вообще не выполняются.
   До закрепления initializer-count tests согласовать lifecycle при selection;
   не обходить контракт eager construction через lazy root/другой public selector.
6. При нескольких ошибках на одном token не задан приоритет: например, second
   occurrence вместе с missing/invalid value, несколько отсутствующих fields,
   required selector после separator. Для обычных одиночных ошибок действует
   §2.11; неоднозначные комбинации требуют отдельного решения.
7. Для explicit command aliases не прописаны все lexical restrictions так же
   явно, как для option names. Не переносить автоматически long-option alphabet
   на эти aliases или на enum text. Сначала покрыть согласованные ASCII names.
8. Поведение на некорректных programmer inputs (`argc < 0`, null `argv[i]` и т.п.)
   не определено. Тестировать валидные token sequences; не добавлять новые error
   codes/обещания для invalid pointers без согласования.
9. За пределами string literals точный набор входных compile-time text types
   для constants/factories не закреплён. Реализовать обязательные формы;
   дополнительные перегрузки не объявлять согласованными автоматически.

**Явно отложено, не реализовывать:**
`converter<T>`, `convert_with`, `validate`, `value_error`, arbitrary user types,
paths/durations/wide text, `after_separator`, multi-value occurrences, comma
splitting, другие structural containers, custom integer-like counters,
Unicode names, hex/binary formats, positional skipping/backtracking,
command-level policy inheritance, runtime formatter и dynamic-default display.

**Технические риски и обязательные меры:**

- Reflection/NTTP lifetime: каждую строку и каждый массив нормализовать до сохранения.
  Сохранить регрессию explicit long name длиннее SSO; pointer-to-literal bug не вернуть.
- Eager construction: help/error не должны обходить `Args{}`; compile-time help,
  наоборот, не должен выполнять пользовательский код инициализации.
- Numeric losslessness: не проверять cast-back после потенциально undefined cast;
  сначала доказать диапазон/точность, затем преобразовывать.
- Command scope: final required checks нельзя преждевременно выполнять на переходе
  к child и тем самым блокировать child help/version semantics.
- Header-only storage: использовать inline/template static definitions;
  не получить ODR violations при нескольких translation units.
- Тесты inference не всегда valid whole schemas; миграция описана в §4.7.

# 3. Затрагиваемые файлы

Пути относительно корня repository. Новых runtime-зависимостей и удаляемых файлов нет.
Удаляются только устаревшие объявления/комментарии внутри `clap.h`.

| Файл | Действие и роль |
| --- | --- |
| `include/clap/clap.h` | Изменить: весь public contract, annotations/settings, reflection schema, conversion, routing, help, parse |
| `tests/test_checks.hpp` | Изменить: adapters для field-level metadata и отдельных consteval validators |
| `tests/arguments_init.cpp` | Изменить: inference expectations под aliases/actions/unwrap |
| `tests/argument_checks.cpp` | Изменить: новые declaration restrictions; сохранить counter regressions |
| `tests/shortnames.cpp` | Изменить: ASCII-letter alphabet, aliases, duplicates |
| `tests/longnames.cpp` | Изменить: новый alphabet и duplicates; сохранить static-string regressions |
| `tests/kebab.cpp` | Сохранить имеющиеся cases; добавлять только согласованные edges |
| `tests/optional.cpp`, `tests/positional.cpp` | Изменить adapters, сохранить Boolean/ordering regressions |
| `tests/api.cpp` | Создать: result type, signatures, settings NTTP, default/overridden configuration |
| `tests/schema.cpp` | Создать: multiplicity, applicability, structures/types, aliases/actions, policy resolution, constants |
| `tests/conversion.cpp` | Создать: scalar/enum conversion и numeric boundaries |
| `tests/parse_named.cpp` | Создать: long/short forms, groups, option-looking values |
| `tests/parse_positional.cpp` | Создать: greedy positional routing, requiredness, optional/vector defaults |
| `tests/parse_actions.cpp` | Создать: constants, mixed aliases, repetitions, counters, named accumulation |
| `tests/parse_commands.cpp` | Создать: selector states, nested commands, aliases и option scopes |
| `tests/parse_remainder.cpp` | Создать: ordinary separator и raw-mode precedence |
| `tests/help_version.cpp` | Создать: static help, terminal ordering, root-only version |
| `tests/diagnostics.cpp` | Создать: codes, original indices, context, ownership |
| `tests/initialization.cpp` | Создать: eager defaults, resets, exceptions, no whole-object assignment |
| `tests/readme_examples.cpp` | Создать: самостоятельные schemas из README и их conformance cases |
| `tests/compile/accept_header.cpp` | Создать: include-only positive control без транзитивных includes |
| `tests/compile/accept_api.cpp` | Создать: positive compile probe, в том числе обычный `main`/target API |
| `tests/compile/fail_*.cpp` | Создать: изолированные negative cases из §5.2, по одной причине ошибки на файл |
| `tests/compile/CMakeLists.txt` | Создать: отдельный compile-probe project с target, связанным с `Clap::clap` |
| `cmake/ClapTest.cmake` | Изменить: сохранить Catch2 mode, добавить compile-only/expected-failure mode |
| `cmake/ClapCompileCheck.cmake` | Создать: CTest driver configure/build compile probes и проверки diagnostics |
| `tests/CMakeLists.txt` | Изменить: явно зарегистрировать все новые test sources через `clap_add_test` |
| `README.md`, `CAPABILITIES.md` | Изменять при уточнениях и завершении: реальные guarantees, decisions, статус примеров |
| `CMakeLists.txt` | Обычно без изменений: действующие interface flags/install rules уже достаточны |
| `flake.nix`, `flake.lock`, `.envrc` | Не менять: новые зависимости/окружения не нужны |

Compile-probe support files — infrastructure, не отдельные Catch executables.
Каждый новый test `.cpp` зарегистрировать через `clap_add_test`, включая compile-only.
Не заменять explicit registrations файловым glob.
Новые public headers, если позже согласован отдельный split, автоматически установятся
через существующее `install(DIRECTORY include/ ...)`; per-file install lists не нужны.

# 4. Пошаговый план изменений

Каждый шаг — отдельная небольшая законченная правка с указанными зависимостями.
При исправлении существующего bug сначала добавить и запустить failing regression,
затем менять реализацию. Для новой возможности сначала добавить её contract test.
Red из-за отсутствующего API нужно отличать от runtime failure и фиксировать в отчёте.
Не оставлять намеренно failing test или новый parser stub в завершённой реализации.

## 4.1. Зафиксировать baseline и границы

**Место:** `AGENTS.md`, `CAPABILITIES.md` §12, `README.md` design-status notice;
`CMakeLists.txt` compiler gate и interface target.
**Зависимости:** нет.

Проверить `git status --short`, сохранить существующие изменения. Выполнить Debug
configure/build/CTest из §5.3; ожидаемый исходный baseline — 15 tests.
Отметить, какие пункты §2.12 блокируют конкретные дальнейшие tests.
Не принимать устаревшие comments в `clap.h` за спецификацию.

## 4.2. Сделать исполняемые compile-only/compile-fail tests

**Место:** `cmake/ClapTest.cmake::clap_add_test`, новые
`cmake/ClapCompileCheck.cmake`, `tests/compile/CMakeLists.txt`,
`tests/CMakeLists.txt`.
**Зависимости:** 4.1.

Сохранить `clap_add_test(name source)` для Catch2. Через `cmake_parse_arguments`
добавить режим `COMPILE_ONLY`, flag `EXPECT_FAILURE` и строку `DIAGNOSTIC`:

```cmake
clap_add_test(compile_header compile/accept_header.cpp COMPILE_ONLY)
clap_add_test(compile_fail_count compile/fail_count_type.cpp
    COMPILE_ONLY EXPECT_FAILURE DIAGNOSTIC "clap: invalid counter")
```

Текст категории в примере — внутренний выбор реализации, не public message contract.
Обычный mode по-прежнему создаёт executable, links Catch2 и `catch_discover_tests`.
Compile mode создаёт CTest test с вызовом CMake driver, без Catch и без запуска binary.

Driver должен:

1. Configure отдельный build directory для каждого case.
2. Передать generator/platform/toolset, compiler/toolchain, configuration,
   `CLAP_WERROR` и применимые C++ flags из основного build.
   Fixture project подключает корень через `add_subdirectory`
   с `CLAP_BUILD_TESTS=OFF`, `CLAP_BUILD_EXAMPLES=OFF`, `CLAP_INSTALL=OFF`.
3. Создать OBJECT library из единственного test source и link `Clap::clap`,
   чтобы получить настоящие `cxx_std_26`, `-freflection`, include paths.
4. Считать любой configure failure инфраструктурной ошибкой, не expected rejection.
5. Для positive case требовать успешный build; для negative — failed build
   и совпадение с указанной диагностикой библиотеки. Сохранять output при несовпадении.
6. Использовать уникальные binary directories; не разделять writable cache
   между параллельными CTest cases.

Добавить `accept_header.cpp`. Сделать его CTest fixture setup и negative cases
fixture-required, чтобы сломанный compiler/header не выдавался за успешные rejections.
Временно проверить negative mode на уже работающем consteval count validator;
в §4.25 все final negative probes должны инстанцировать публичный `parse`.
Проверить, что неожиданно успешная компиляция negative case проваливает тест.

## 4.3. Ввести public result types и убрать header pollution

**Место:** `clap.h` includes (42–52), namespace preamble (54–58),
public declarations перед `namespace detail`.
**Зависимости:** 4.2.

Добавить public types из §2.1 кроме определения новых parse entry points,
которые подключаются в §4.16. Добавить `tests/api.cpp` с `std::same_as`
для `parse_result<Args>` и проверками полей outcomes/errors.

Удалить header-scope `using namespace std::meta/std::ranges/std::views`.
Квалифицировать затронутые uses; локальные namespace aliases допустимы.
Добавлять includes по использованию (`expected`, `variant`, `span`, `utility`,
`array`, `initializer_list`, `charconv`, `limits` и прочие необходимые),
не полагаться на `<iostream>`/Catch2. Удалить неиспользуемый `<iostream>`.
Заменить противоречащие контракту requirements-comments кратким указанием на docs.

## 4.4. Реализовать стабильное annotation storage и новые factories

**Место:** `clap.h` public annotation block (79–124), backing helpers в `detail`.
**Зависимости:** 4.3.

Сохранить bare `short_arg`/`long_arg`; добавить explicit constant overloads.
Хранить тип и значение constant до schema validation, а не приводить заранее
к одному numeric типу или строке. Для string-like constants нормализовать текст.

Общий внутренний text holder: public structural members pointer + length,
consteval normalization через `std::define_static_string`. Не сохранять
указатели на исходные literals/temporary containers. Length хранить явно.
Тот же механизм использовать для explicit names, descriptions, placeholders,
command/enum aliases, version и string constants.

Добавить marker objects/factories для всех форм §2.2; удалить старые пустые
`position`, `help`, `value_name`, `subcommand` placeholders.
Annotation recognition делать по нормализованному backing type, не по
случайной строке имени и не по cv/ref-qualified `type_of(annotation)`.
Сохранить исправленное recognition `count`.

Проверки: несколько aliases разных backing types, long name > SSO,
string constant > SSO, literal lifetime, descriptions/value labels.
Не требовать от пользователя naming backing types.

## 4.5. Реализовать structural `settings`

**Место:** `clap.h` после annotation factories, до parse declarations.
**Зависимости:** 4.4.

Добавить aggregate `settings` с полями/порядком/defaults из §2.3.
Для built-in lists использовать structural descriptor общего short/long name
и holder pointer + size. Converting constructors descriptor принимают
результаты `short_arg('H')`/`long_arg("usage")`; holder нормализует initializer list
через `std::define_static_array` до сохранения pointer.
Не добавлять `clap::names` и constructor самому `settings`.

У version holder хранить configured flag и stable text.
Отдельно валидировать implicit/constant entries и empty enabled lists.
В `tests/api.cpp` инстанцировать `template<clap::settings S>` с defaults,
designated settings из README, empty disabled lists и custom version names.
До готовности parser это независимые compile-time configuration probes.

## 4.6. Выделить type classification без эвристик ranges

**Место:** `clap.h::detail`, вместо `argument::is_container/is_template_of`
и поиска `value_type` через перебор members.
**Зависимости:** 4.4.

Сделать traits с partial specialization для scalar/`optional<T>`/`vector<T>`,
нормализуя aliases, но отдельно отвергая cv-qualified member types.
В явном виде определить wrapper shape и element type; вложенные wrappers отвергать.
Для selector отдельно распознавать `std::variant`, не считать его scalar.

Проверить все scalar types из §2.4, запрет borrowing/custom/container types,
named vs positional Boolean semantics и counter exclusions.
Сохранить `countable_type = std::integral`, более строгую `is_count_type`
применять именно к counter role.
Добавить coverage typedefs, `optional<bool>` и `vector<bool>` proxy behavior.

## 4.7. Заменить field metadata и мигрировать низкоуровневые tests

**Место:** `clap.h::detail::argument` (227–380),
`tests/test_checks.hpp`, `tests/arguments_init.cpp`, inference cases
в `tests/argument_checks.cpp`, `tests/optional.cpp`, `tests/positional.cpp`.
**Зависимости:** 4.5–4.6.

Вместо одного `NamedSemantic` и optional short/long добавить:

- field role: ordinary positional/named, counter, selector, remainder;
- wrapper shape, field/element reflection, source member index;
- explicit-initializer flag, requiredness и applicable effective policies;
- ordered list of name bindings: short/long spelling, action
  consume/constant/increment, reference на typed constant annotation;
- description и effective placeholder.

`bool` выводить после unwrap; ordinary `optional<T>` сохраняет shape.
Actions выводить по каждому binding, не по всему полю.
Не экспортировать временные allocating containers как final static metadata.

Разделить field inference и whole-schema validation. `accepts` из test helper
оставить для конкретного consteval validator с перехватом `std::meta::exception`.
`argument_matches` мигрировать на role/shape/requiredness/bindings; для mixed
actions добавить отдельные assertions, не прятать их в старом enum.

`tests/arguments_init.cpp::A` и локальная `A` из `argument_checks.cpp`
содержат несколько positional vectors и invalid whole layout.
Сохранить их как field-only fixtures либо разделить, но не пропускать целиком
через новый schema builder. Сохранить positional Boolean requiredness regression.

## 4.8. Заменить name validators

**Место:** `clap.h::detail::validate_short_names/validate_long_names` (411–445),
`tests/shortnames.cpp`, `tests/longnames.cpp`, `tests/kebab.cpp`.
**Зависимости:** 4.7.

Валидировать все bindings, а не первое имя поля. Реализовать §2.5:
short letters only, long nonempty с допустимым первым символом.
Duplicate checks по содержимому и виду имени, включая aliases того же field.
Explicit long strings не преобразовывать.

Переименовать `ErrExplicitUppercase`/`ErrExplicitUnderscore` в `Ok...`,
заменить rejection expectations на acceptance. Добавить dot, leading digit,
case-sensitive distinction. Добавить действительно invalid cases:
empty, leading `-`/`_`/`.`, space, `=`, slash, non-ASCII; short digit/underscore.
Не ослаблять duplicate и long explicit static-storage regressions.

Фикстуры с пользовательским `help` использовать для pure-name validators
либо с `settings{.help=false}` при проверке полной schema. Built-in collision
проверять отдельным отрицательным случаем, не ломая unrelated name tests.

## 4.9. Проверить annotation multiplicity/applicability и field policies

**Место:** annotation scan в новом field builder; `tests/schema.cpp`.
**Зависимости:** 4.7–4.8.

Обрабатывать все annotations в declaration order. Считать singleton occurrences
и отвергать второй до применения значения. Проверять target каждого известного
annotation и несовместимые роли. Effective repeat/negative policy вычислять
из global setting с field override; global repeat не применять к collections/counters.

Генерировать inverse aliases после определения explicit Boolean actions
и до общего collision check. Explicit false aliases не отключать global switch.
Сформировать `value_name` только для input-consuming role/bindings.
Покрыть generated-vs-explicit и generated-vs-built-in collisions.

## 4.10. Добавить aggregate/member и positional-layout validation

**Место:** новый `detail` schema builder, существующие positional validators
(382–409), `tests/schema.cpp`, `tests/optional.cpp`, `tests/positional.cpp`.
**Зависимости:** 4.9.

Отразить весь класс с `access_context::unchecked()` для обнаружения запрещённых
members/bases, затем явно проверить public fields; не молча отфильтровывать private.
Проверить aggregate, `requires { Args{}; }`, move construction, bases/unions,
anonymous members, references/cv/bit-fields/C-arrays и supported field roles.
Не выполнять initializer expressions для проверки CLI defaults.

Methods/static/nested declarations не превращать в arguments; известные annotations
на неподходящих declarations отвергать, когда они входят в проверяемую schema.
Использовать `members_of`, `bases_of`, `is_public`, `is_bit_field`,
`has_default_member_initializer` и type traits, а не memory offsets.

Собрать отдельный positional sequence и проверить required/optional/vector order,
selector prefix/tail restrictions и remainder restrictions из §2.8–2.9.
Не учитывать interleaved named members в positional ordering.
Сохранить частные validators для существующих focused tests.

## 4.11. Проверить typed constants без потери информации

**Место:** constant binding validation в `clap.h::detail`,
`tests/schema.cpp` и compile-fail fixtures.
**Зависимости:** 4.9–4.10.

Для каждого constant binding проверить target type, unwrap optional,
reject collection actions. Реализовать таблицу §2.6.
Отдельные branches для exact type, own enum, bool, owned text и cross-numeric.

Для integral pairs использовать standard range facilities, где применимы.
Для integer/floating и floating/integer сначала проверять range, integrality
и representability; cast-back не должен сам вызывать UB.
Проверить extrema и границу точности mantissa, не только примеры 0/3.
Готовая constant action должна сразу конструировать/присваивать value
без обращения к textual converter.

## 4.12. Построить enum tables и command tree

**Место:** `clap.h::detail` metadata builders, `tests/schema.cpp`,
`tests/parse_commands.cpp` на этом этапе — metadata cases.
**Зависимости:** 4.10–4.11.

Для enum перебрать enumerators и их annotations, построить exact text→value table,
сохранить descriptions, проверить duplicate aliases по строкам.
Bare/explicit replacement rules реализовать как §2.7.

Для каждого command type получить ordered aliases, canonical name и description.
У selector проверить variant shape, monostate position/count, отсутствие initializer;
рекурсивно проверить все command alternatives, даже если runtime их не выберет.
Проверить sibling alias collisions. Не вводить default dispatch.
Canonical path строить из canonical names root и каждого child, не aliases invocation.

## 4.13. Заморозить schema в стабильное compile-time storage

**Место:** новые `detail::schema<Args, Settings>` и builders в `clap.h`.
**Зависимости:** 4.8–4.12.

Разделить временный consteval construction и final static representation.
Promote strings до сохранения descriptors, arrays — через `define_static_array`.
Final metadata не должны указывать внутрь временных `std::string`/`vector`.
Help cache в дальнейшем учитывать не только child type/settings, но и canonical
parent path: один child type под разными roots получает разные invocation prefixes.

Built-in bindings включать в name table в нужных scopes: help каждой команды,
version только root. Проверить enabled list validity и collisions.
Сделать единый обязательный validation entry point для будущих parse overloads;
не оставлять validators, вызываемые исключительно тестами.

## 4.14. Реализовать string/char/Boolean/enum conversion

**Место:** новые conversion templates в `clap.h::detail`,
`tests/conversion.cpp`.
**Зависимости:** 4.12–4.13.

Возвращать внутренний typed value либо причину conversion failure;
public `value_error`/converter customization не вводить.
Контекст/index для `parse_error` добавляет parser, converter не читает cursor
и не изменяет поле. String копировать, char проверять по размеру,
Boolean сравнивать ASCII-case-insensitively с закрытым набором.
Enum lookup выполнять по static text table.

Проверить empty, embedded separators/whitespace для string, один/несколько bytes
для char, все Boolean spellings и enum replacement/case sensitivity.
Optional и vector не должны иметь отдельные несовместимые scalar converters.

## 4.15. Реализовать decimal numeric conversion и lexical classification

**Место:** numeric conversion и negative-number recognizer в `clap.h::detail`,
`tests/conversion.cpp`.
**Зависимости:** 4.14; решения по затронутым numeric edges из §2.12.

Использовать `std::from_chars` с полной проверкой `ptr/ec` и decimal grammar,
не `stoi`, streams, locale или filesystem. Для signed `+` выполнить необходимую
адаптацию, поскольку поведение `from_chars` само по себе не равно контракту.
Отвергать запрещённые formats/nonfinite input до принятия результата.
Для signed/unsigned char использовать numeric parsing и явную range check.

Negative-token recognizer проверяет только lexical grammar, не receiver/range;
разделить recognition и conversion, чтобы не было speculative conversion.
Проверить min/max каждого типа, вне диапазона, integer exponent rejection,
decimal leading zeroes, floating exponent, unsigned `-0`, malformed negative tokens.
Не закреплять ещё не согласованные lexical/underflow cases случайными expectations.

## 4.16. Создать cursor/state и заменить публичную parse-заглушку

**Место:** `clap.h` вместо `parse_fn`/`inline constexpr parse` (462–471);
новый runtime engine в `detail`; `tests/api.cpp`, `tests/parse_positional.cpp`.
**Зависимости:** 4.13–4.15.

Ввести cursor над tokens с абсолютным индексом, единый для обоих overloads.
`argv` адаптировать без мутации; не выполнять conversion или help prescan
при подготовке входа. Сохранять offset 1 для argv и 0 для token span.
Предпочесть ленивый доступ к `argv[i]`, чтобы до root initialization не читать
токены ради построения промежуточного `vector<string_view>`.
Не строить borrowing views, переживающие parse.

State содержит recognition mode, positional cursor, field seen/collection-started
flags и command selection state. Runtime индекс field/binding направлять
в templated handler через `index_sequence`/fold и `args.[:members[I]:]`;
runtime reflection или casts по offsets не нужны.

Определить оба шаблона функций из §2.1 и удалить callable object полностью.
В обоих entry points обязательно инстанцировать validated schema.
Создать ровно root `Args{}`, применить counter/raw resets, не присваивать
целую структуру. Начать engine с ordinary positional routing и end checks:
required fields проверять по seen flags, defaults сохранять, vector append
делать после первой замены defaults.
Args outcome конструировать через in-place variant и move construction.

Проверить точные типы обоих вызовов, вызов с `char**`, массивом `string_view`,
пустым span и отсутствие `noexcept`. После следующих шагов расширять этот engine,
не создавать второй parser для argv/commands.

## 4.17. Реализовать единый исполнитель actions и repetition

**Место:** field/binding dispatch в runtime engine,
`tests/parse_actions.cpp`, end-to-end cases `tests/conversion.cpp`.
**Зависимости:** 4.16.

Consume action: получить scalar value из converter и только потом обновить receiver.
Optional должен получить `T`, vector — element; учесть `vector<bool>` proxy
и не требовать адреса `bool` element.
Constant action: применить проверенное typed value без токенов/conversion.
Increment: проверить max до `++`, затем изменить counter.

Seen flags общие по field. Для ordinary named repeat-policy использовать effective
field setting; counter/vector accumulation не пропускать через этот механизм.
Collection defaults очищать ровно при первом принятом element; raw уже пуст после reset.
Покрыть смешанные consume/constant aliases, opposite flags и input-order counters.
При любой conversion/action error остановиться, не возвращать partial Args.

## 4.18. Добавить long-option routing

**Место:** основной token loop в `clap.h::detail`,
`tests/parse_named.cpp`, `tests/parse_actions.cpp`.
**Зависимости:** 4.17.

Lookup exact long spelling, split token только по первому `=`.
Consume action получает attached suffix, включая empty, либо следующий token
без его классификации. Зафиксировать индекс отдельно для option и value.
Zero-value action с attached suffix отвергать.
Неизвестное имя не отправлять позиционному receiver.

Добавить cases `--output=a=b`, `--output=`, `--output ""`,
option-looking/help/separator/command values, one-element vector occurrences,
unknown abbreviations, invalid-then-valid input.

## 4.19. Добавить short groups и negative-token exception

**Место:** тот же token loop и short-binding lookup,
`tests/parse_named.cpp`, `tests/parse_positional.cpp`.
**Зависимости:** 4.18.

Перед short-group scan проверить lone `-` и lexical negative decimal.
Группу обрабатывать слева направо; consuming member завершает её suffix/next value.
Никакой специальной обработки `=`. Все ошибки/действия группы сохраняют исходный
индекс token, отдельно взятое следующее value сохраняет собственный индекс.

Проверить `-vqo file`, `-vqofile`, `-o-vq`, `-vo --`, `-o=file`, `-o=`,
unknown middle member, flag `-q=false`, negative number для string и incompatible int.

## 4.20. Добавить runtime selection и nested command scopes

**Место:** selector branch runtime engine, `tests/parse_commands.cpp`.
**Зависимости:** 4.19; lifecycle decision из §2.12 перед фиксацией side-effect counts.

После required positional prefix следующий подходящий ordinary token сравнивать
с alias table selector. Выбрать variant alternative без assignment всей command
структуры, корректно создать/подготовить child и сбросить его counter/raw values.
Дальше разбирать только child schema оставшимся cursor с исходными indices.
Не искать parent options и не возвращаться к siblings.

Хранить user-selection отдельно от `variant::index()`.
Не проверять parent required named fields перед чтением child help;
проверить все выбранные scopes при обычном успешном завершении.
Child error возвращать немедленно, а terminal outcome впоследствии пропускать
наружу без missing-required checks.
Покрыть aliases, required/monostate, prefix, nesting, parent/child same names,
named vectors/counters до selection и unknown commands.

## 4.21. Добавить ordinary separator и raw remainder

**Место:** recognition modes token loop, `tests/parse_remainder.cpp`.
**Зависимости:** 4.20; raw-with-default-built-ins decision нужна только для этой комбинации.

Установить порядок routing: уже потребляемое named value → уже активный/raw-ready
remainder → ordinary separator/normal recognition → positional/selector dispatch.
Технически consumption может завершаться внутри named handler; не повторно
подавать взятый token в основной loop.

Ordinary `--` один раз отключает recognition для всего остатка invocation.
Повторный `--` направляется как literal positional value.
Не разрешать selection после separator и не обходить required selector.
В raw mode копировать все tokens неизменно; перед каждым новым token проверять,
заполнен ли prefix и поэтому raw уже должен начаться.

Протестировать четыре границы: `--` как named value, separator до prefix,
separator после заполнения prefix, immediately active raw с built-ins disabled.
Ordinary vector продолжает принимать interspersed options до separator;
raw, напротив, больше options не распознаёт.

## 4.22. Сгенерировать help при compile time

**Место:** новый consteval help builder/static cache в `clap.h::detail`,
`tests/help_version.cpp`.
**Зависимости:** 4.13, 4.20–4.21.

Собирать текст из уже validated schema и canonical path.
Выбрать простой стабильный layout; включить все сведения §2.10.
У mixed-action fields value placeholder рисовать только на consuming aliases;
zero-value names/counters показывать без argument consumption.

Временный `std::string` разрешён только внутри consteval generation.
Результат promote в `std::define_static_string`, сохранить pointer и length,
возвращать static `string_view`. Не создавать `Args` и не вычислять defaults.
Help для одного child под разными roots кешировать с разными path keys.

Проверить long descriptions/aliases > SSO, canonical alias invocation,
default/explicit placeholders, commands, requiredness/repeatability и descriptions.
Вспомогательное compile-time обращение к help не должно вызывать side effects.
Не добавлять отдельную публичную функцию formatting.

## 4.23. Подключить help/version terminal actions

**Место:** built-in bindings в dispatcher и propagation через command engine,
`tests/help_version.cpp`, `tests/api.cpp`.
**Зависимости:** 4.18–4.22.

Help action немедленно возвращает text текущей команды.
Version action доступен только на root и копирует весь настроенный text
в `version_request`. Оба обходят final required checks, но не ранние errors.
Никакого prescan, печати или exit.

Проверить default/replaced/disabled names, enabled-empty list rejection,
root-only version, version без default short alias, earlier/later errors,
named-value precedence, separator/raw suppression и child help.
Общий `parse_result` сохранить и при полностью отключённых built-ins.

## 4.24. Завершить диагностику, ownership и exception boundaries

**Место:** общий error construction в engine, final requirement checks,
`tests/diagnostics.cpp`, `tests/initialization.cpp`.
**Зависимости:** 4.17–4.23; согласование проверяемых ambiguous cases из §2.12.

Свести каждый согласованный failure к таблице §2.11. Добавить context в owned
message, но не публичный новый error protocol. Индексы не пересчитывать
от текущего command/span; missing requirements получают `nullopt`.
Проверить ошибки attached/separate/group/child/action и invalid-then-valid.

Создать deterministic initializer helpers со счётчиком side effects/throw.
Проверить eager construction перед help/version/unknown option,
выполнение initializer переопределённого field, counter/raw resets,
зависимый default `threads/queue`, propagation оригинального exception type.
Для структуры с удалённым whole-object assignment обеспечить успешный parse;
не добавлять user-declared constructors только ради fixture.
Не требовать move-only aggregate, если его нельзя выразить разрешёнными field types.

После возврата уничтожить/изменить backing input, затем проверить owned string
fields, vector elements, version и error message; help view должен оставаться валидным.
Проверить отсутствие вывода для success/help/version/error.

## 4.25. Подключить final public compile-fail и README conformance

**Место:** `tests/compile/fail_*.cpp`, `tests/compile/accept_api.cpp`,
`tests/readme_examples.cpp`, `tests/CMakeLists.txt`, документация.
**Зависимости:** 4.24.

Каждый negative source должен реально инстанцировать тело
`clap::parse<Bad, options>(std::span<const std::string_view>{})`,
например в определении обычной функции. Одного `decltype(parse(...))` недостаточно:
оно может не инстанцировать body/schema validation.
Удалить временные private-only probes §4.2 либо перевести их на public call.
Использовать устойчивую diagnostic category/substring библиотеки,
не полный GCC backtrace и не просто произвольный failed compilation.

Перенести standalone README schemas в отдельные namespaces tests,
положительные invocations проверить по значениям/outcomes, отрицательные —
по codes/indices там, где они согласованы. Full `main` example проверить
отдельным positive compile probe. Не пытаться компилировать все snippets
одним source без изоляции: README многократно объявляет `Args`/settings.

Обновить статус README только для действительно реализованной и проверенной части.
Не стирать §12 TODO и ограничения из-за частичного покрытия.
Нельзя молча изменить README schema, чтобы обойти дефект parser.

## 4.26. Выполнить итоговые проверки и составить отчёт

**Место:** все изменённые source/tests/docs; команды §5.3.
**Зависимости:** 4.25.

Отформатировать только затронутые C++ files, включая новые untracked sources.
Исправить warnings, в том числе от удалённого stub; не подавлять их flags
или pragmas без причины. Прогнать Debug, Release, compile rejection tests,
Werror и install consumer по плану верификации.
В отчёте отдельно перечислить реализованные guarantees, реальные результаты
команд и оставшиеся unresolved/unverified cases. Не писать «всё готово»,
если зависимый пункт §2.12 так и не согласован.

# 5. План верификации

## 5.1. Матрица runtime/consteval coverage

Для changed behavior проверять не только конечное значение, но declaration
validity, inferred metadata, routing, conversion boundary и outcome.
Catch2 `REQUIRE` перед `std::get`/`error()`; `assert` запрещён как тестовая проверка.
Никаких sleeps, network, зависимости от порядка tests/locale/terminal.

| Test source | Обязательные проверки |
| --- | --- |
| `api.cpp` | Точный result type обоих overloads; `char**`; span token-only; settings NTTP; `.help=false`; result type не меняется; не `noexcept` |
| `schema.cpp` | Все scalar/wrapper roles; optional unwrap; aliases mixed actions; singleton duplicates; invalid targets; constants таблицы §2.6; field overrides; generated names |
| Существующие inference tests | Инициализатор vs implicit default; positional Boolean requiredness; counter type exclusions; explicit names/static strings; aliases typedefs |
| `shortnames.cpp`, `longnames.cpp`, `kebab.cpp` | Alphabet, first character, exact/case-sensitive matching, same-field и cross-field duplicates; неизменённые explicit long names; existing kebab regressions |
| `conversion.cpp` | Каждый numeric type, границы и за границами; empty/trailing junk/whitespace; unsigned minus; decimal vs hex; char bytes; Boolean closed set; enum aliases и no numeric fallback |
| `parse_named.cpp` | Long attached/separate/empty; split first `=`; option-looking required values; short groups/suffix; invalid group member; no abbreviation/fallback; negative lexical tokens |
| `parse_positional.cpp` | Required/optional/defaulted singles, `optional<bool>`, default vectors; greedy no skip; ordinary positional `vector<bool>`; interspersed named options; extra tokens |
| `parse_actions.cpp` | Last-wins/error across aliases; initializers не occurrences; invalid-before-valid; constant-only required; bool не toggle; optional tri-state; input-order counters/overflow; vector first-replaces-then-appends |
| `parse_commands.cpp` | Required/monostate selection; no default dispatch; aliases/canonical names; prefix; nested scopes; parent option cutoff; original indices; required checks во всех выбранных scopes |
| `parse_remainder.cpp` | Первый/повторный `--`; no command recognition afterward; named-value precedence; ordinary vector vs raw; prefix activation; exact preservation; ignored raw defaults; immediate raw с disabled built-ins |
| `help_version.cpp` | Static lifetime/content; no runtime defaults/argv[0]; canonical path; aliases/actions labels; default/replaced/disabled built-ins; root-only version; terminal order; values/separator/raw suppression |
| `diagnostics.cpp` | Каждый `parse_errc`; separate/attached/group/child absolute indices; missing requirements nullopt; context и owned messages; first-error/no partial Args |
| `initialization.cpp` | Eager defaults перед всеми outcomes; counter/raw reset после initializer; dependent defaults; exception propagation; no whole-object assignment; input/result independence; no output |
| `readme_examples.cpp`, positive compile probes | Standalone target declarations и документированные invocations; include-only header; normal `main` entry point |

Проверять обе input APIs на representative success/help/version/error и indexed
child/attached-value cases. В остальных grammar cases использовать span,
чтобы не дублировать всю матрицу. Не превращать tests внутренних деталей
в замену end-to-end public calls.

## 5.2. Compile-time rejection tests

Минимальный набор изолированных sources ниже; вариации внутри каждой категории
дополнительно покрывать consteval `accepts` tests. В каждом `.cpp` только одна
намеренная причина rejection и actual public parse instantiation.

| Файл в `tests/compile/` | Причина rejection |
| --- | --- |
| `fail_not_aggregate.cpp` | User-declared constructor / non-aggregate root |
| `fail_base.cpp`, `fail_union.cpp` | Base либо union/anonymous union |
| `fail_member_reference.cpp`, `fail_member_const.cpp` | Reference/cv-qualified instance field |
| `fail_member_bitfield.cpp`, `fail_member_array.cpp` | Bit-field / C-array |
| `fail_member_unsupported.cpp`, `fail_nested_wrapper.cpp` | Unsupported receiver / nested wrapper |
| `fail_named_bool_vector.cpp`, `fail_count_type.cpp` | Named `vector<bool>` / prohibited counter type |
| `fail_duplicate_name.cpp` | Повтор alias даже на одном field |
| `fail_generated_name_collision.cpp` | Generated inverse collision |
| `fail_builtin_name_collision.cpp` | User name против включённого built-in |
| `fail_repeat_annotation.cpp`, `fail_annotation_target.cpp` | Singleton duplicate / annotation target |
| `fail_policy_target.cpp` | Field repeat/negative override на недопустимой роли |
| `fail_constant_range.cpp`, `fail_constant_bool.cpp` | Loss/range / bool constant другого типа |
| `fail_constant_enum.cpp`, `fail_constant_collection.cpp` | Wrong enum constant / constant на vector |
| `fail_positional_order.cpp` | Required-after-optional или запрещённый variadic layout |
| `fail_selector_initializer.cpp`, `fail_selector_layout.cpp` | Explicit selector initializer / invalid selector placement |
| `fail_enum_alias.cpp`, `fail_command_alias.cpp` | Duplicate enum text / sibling command alias |
| `fail_remainder_layout.cpp` | Raw неправильного типа/места или unreachable user names |
| `fail_builtin_names.cpp`, `fail_builtin_action.cpp` | Empty enabled list / implicit name или constant action в built-in list |

Для недопустимого unselected child добавить public rejection: valid root input
не должен скрывать invalid alternative schema. Для letters-only/long alphabet
дополнить compile-fail при необходимости, сохраняя focused consteval matrix.
CMake configure failure, missing compiler или синтаксическая опечатка вне
проверяемого объявления не должны считаться прошедшим negative test.

## 5.3. Команды и критерии завершения

Все commands выполнять из корня **внутри `nix develop`** либо активированного
direnv. Ни системные tools вне flake, ни скачанные ad-hoc зависимости не нужны.

```sh
nix develop

cmake -S . -B build/dev -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCLAP_BUILD_TESTS=ON \
  -DCMAKE_CXX_FLAGS="-Wall -Wextra -Wpedantic" \
  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

cmake --build build/dev
ctest --test-dir build/dev --output-on-failure
```

Для focused runs использовать фактический prefix `checks::`, а не устаревший
пример `clap_checks::`:

```sh
ctest --test-dir build/dev -R '^checks::argument annotation inference$' --output-on-failure
ctest --test-dir build/dev -R '^(schema|conversion|parse_.*|help_version|diagnostics|initialization)::' --output-on-failure
ctest --test-dir build/dev -R '^compile_' --output-on-failure
```

Имена compile-only tests регистрировать с prefix `compile_`.
При добавлении helper сохранить CTest discovery обычных Catch2 cases.

Форматирование изменённых/новых C++ files, затем обязательная проверка:

```sh
git diff --check
clang-format --dry-run --Werror $(git diff --name-only -- '*.cpp' '*.cppm' '*.h' '*.hpp')
```

Команда из `AGENTS.md` не включает новые untracked files. Дополнительно
собрать список новых C++ sources через `git ls-files --others --exclude-standard`
и проверить их тем же `clang-format --dry-run --Werror`.
Для исправления format использовать `clang-format -i` только на затронутых файлах.

После исправления warnings проверить отдельные configurations:

```sh
cmake -S . -B build/release -G Ninja \
  -DCMAKE_BUILD_TYPE=Release -DCLAP_BUILD_TESTS=ON
cmake --build build/release
ctest --test-dir build/release --output-on-failure

cmake -S . -B build/werror -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug -DCLAP_BUILD_TESTS=ON -DCLAP_WERROR=ON
cmake --build build/werror
ctest --test-dir build/werror --output-on-failure

cmake --install build/dev --prefix /tmp/opencode/clap-install
```

В `/tmp/opencode/` создать изолированный consumer project, выполнить
`find_package(Clap CONFIG REQUIRED)`, link `Clap::clap` и собрать минимум два TU,
подключающих только `<clap/clap.h>` и использующих одинаковые settings/schema/help.
Configure consumer с `-DCMAKE_PREFIX_PATH=/tmp/opencode/clap-install`.
Собрать и запустить representative success/help/error calls.
Это проверяет install/export, self-contained includes и ODR.
Временные consumer files не помещать в source tree/build directories вручную.

Дополнительно при доступности обычного Nix workflow:

```sh
nix build .#default
nix flake check
```

Перед этими командами учитывать, что flake Git source может не включить
untracked files: убедиться, что проверяется полный intended source set,
не stage чужие изменения ради запуска и не объявлять неполную сборку проверкой
новых tests. Если выполнить такой check нельзя, явно отметить его unverified.

**Done:** Debug build и весь CTest зелёные; новые negative tests действительно
reject через public API; Release/Werror и install consumer проверены либо
конкретно обозначены как не выполненные; formatting clean, нет новых warnings,
docs не выдают deferred/непроверенные features за готовые. Любое оставшееся
открытое решение указано вместе с зависимым невыполненным поведением.

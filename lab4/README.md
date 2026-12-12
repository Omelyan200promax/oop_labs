# Лабораторная работа №4. Обобщённое программирование: сортировка и контейнеры

Язык: **C++20**. Вариант **8**.

| Часть | Что реализовано |
|-------|-----------------|
| Задание 1 | `Binary tree sort`, `MSD Radix sort` |
| Задание 2 | вариант 2.1.8 — ориентированный граф (упорядоченные списки рёбер) |

## Структура проекта

```
lab4
├── app/                    консольное меню (отделено от библиотеки)
│   ├── main.cpp
│   ├── menu.hpp/.cpp           главное меню
│   ├── sorting_menu.hpp/.cpp   демонстрация сортировок
│   ├── graph_menu.hpp/.cpp     работа с графом
│   └── console_io.hpp/.cpp     ввод-вывод и общий цикл меню
├── include/lab4/           обобщённый код (шаблоны)
│   ├── BinaryTreeSort.hpp
│   ├── MsdRadixSort.hpp
│   ├── Person.hpp              пользовательский класс для сортировки
│   ├── DirectedGraph.hpp       контейнер
│   ├── GraphElements.hpp       Vertex, Edge, GraphError
│   └── GraphIterators.hpp      итераторы графа
├── src/                    Person.cpp и проверки концептов итераторов
├── tests/                  unit-тесты (собственный мини-каркас, без внешних зависимостей)
├── CMakeLists.txt
├── Doxyfile
└── README.md
```

## Требования

- компилятор с поддержкой C++20 (GCC 11+, Clang 14+, MSVC 19.30+);
- CMake 3.16+;
- для документации — Doxygen, для отчёта о покрытии — `gcovr` (`pip install gcovr`) и GCC.

Все команды выполняются из папки `lab4`.

## Сборка и запуск приложения

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target lab4_app
.\build\lab4.exe
```

Для Visual Studio (MSVC) генератор указывать не нужно, а при сборке добавляется конфигурация:

```powershell
cmake -S . -B build
cmake --build build --config Debug --target lab4_app
.\build\Debug\lab4.exe
```

## Тесты

В `tests/` лежат unit-тесты на простом собственном каркасе `test_framework.hpp`
(макросы `TEST`, `CHECK`, `CHECK_EQ`, `CHECK_THROWS_AS`). Внешние библиотеки не нужны.

| Файл | Что проверяется |
|------|-----------------|
| `test_person.cpp` | геттеры, сравнение, порядок, вывод в поток |
| `test_binary_tree_sort.cpp` | `binaryTreeSort`: граничные случаи, компараторы, контейнеры, устойчивость, исключения |
| `test_msd_radix_sort.cpp` | `msdRadixSort` и `msdRadixSortStrings`: типы ключей, строки, устойчивость |
| `test_msd_radix_sort_large.cpp` | те же сортировки на больших данных и всех типах ключей |
| `test_graph.cpp` | `DirectedGraph`: вершины, рёбра, степени, ошибки, копирование, сравнение |
| `test_graph_iterators.cpp` | все итераторы графа (прямые и обратные), инвалидация, std-алгоритмы |

Сборка и запуск:

```powershell
cmake --build build --target lab4_tests
ctest --test-dir build --output-on-failure
```

Для Visual Studio добавьте `--config Debug` к сборке и `-C Debug` к `ctest`.
Подробный список тестов даёт прямой запуск: `.\build\tests\lab4_tests.exe`.

## Покрытие кода

Покрытие собирается отдельно, в папке `build-cov` (GCC/MinGW):

```powershell
cmake -S . -B build-cov -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS="--coverage -O0"
cmake --build build-cov --target lab4_tests
Get-ChildItem build-cov -Recurse -Filter *.gcda | Remove-Item
ctest --test-dir build-cov --output-on-failure
gcovr -r . build-cov --filter include --filter src
```

Таблица покрытия по файлам выводится в терминал. Цель — не менее 90 % строк.
Тесты нужно запустить (`ctest`) до `gcovr`, иначе отчёт будет пустым.

## Документация

```powershell
doxygen Doxyfile
start docs\html\index.html
```

HTML-документация создаётся в `docs/html` (на главной странице — этот README).
Папку `docs` не коммитят, она генерируется заново.

## Сортировки

- `lab4::binaryTreeSort(first, last, comp)` / `binaryTreeSort(range, comp)` — устойчивая,
  работает на массивах, `std::vector`, `std::list` и любых прямых итераторах.
  Дерево хранится в индексном массиве, обход без рекурсии, поэтому вырожденные
  (уже отсортированные) данные не переполняют стек (но дают O(n²) по времени).
  Если компаратор бросает исключение, исходный диапазон не меняется.
- `lab4::msdRadixSort(range, keyFunction)` — по целочисленному ключу любого целого типа
  (знаковые числа обрабатываются корректно), `lab4::msdRadixSortStrings(range, keyFunction)` —
  по строковому ключу. Устойчивая, без рекурсии (явный стек), мелкие корзины
  (до 16 элементов) досортировываются вставками.

## Граф `lab4::DirectedGraph<T>`

- вершины идентифицируются `VertexId`, выдаваемым `addVertex`; идентификаторы не переиспользуются;
  внутреннее представление скрыто;
- рёбра хранятся упорядоченными списками: исходящие — по концу, входящие — по началу;
- степень вершины — входящие + исходящие рёбра (петля считается дважды);
  степень ребра — число других рёбер с общей вершиной;
- смежные вершины — концы исходящих рёбер; инцидентные рёбра — исходящие, затем входящие
  (петля встречается один раз);
- все итераторы двунаправленные (`std::bidirectional_iterator`), есть reverse-версии;
  рёбра неизменяемы, поэтому для них константная версия итератора совпадает с обычной;
- удаление вершины или ребра инвалидирует только итераторы на удаляемые элементы;
- графы сравниваются лексикографически (сначала вершины, затем рёбра);
- ошибки сообщаются исключением `GraphError`.

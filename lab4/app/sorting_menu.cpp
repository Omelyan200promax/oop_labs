/**
 * @file sorting_menu.cpp
 * @brief Реализация меню демонстрации сортировок.
 */
#include "sorting_menu.hpp"

#include <algorithm>
#include <functional>
#include <memory>
#include <span>

#include "lab4/BinaryTreeSort.hpp"
#include "lab4/MsdRadixSort.hpp"

namespace lab4::app {

namespace {

const std::vector<int> kSampleIntegers{170, -5, 42, 0, 256, -300, 42, 99999, 7, -1};
const std::vector<std::string> kSampleWords{"яблоко", "apple", "банан", "berry", "app", "яблони", "banana"};
const std::vector<Person> kSamplePeople{{"Иван", 30}, {"Анна", 25}, {"Борис", 30}, {"Анна", 19}, {"Вера", 25}};

constexpr int kBinaryTreeChoice = 1;
constexpr int kMsdRadixChoice = 2;
constexpr int kAgeChoice = 1;
constexpr int kNameChoice = 2;

using PersonComparator = std::function<bool(const Person&, const Person&)>;

PersonComparator personComparator(bool byAge)
{
    if (byAge) {
        return [](const Person& left, const Person& right) { return left.age() < right.age(); };
    }
    return [](const Person& left, const Person& right) { return left.name() < right.name(); };
}

template <typename Items>
void printItems(std::ostream& output, const std::string& label, const Items& items)
{
    output << label << ':';
    std::for_each(items.begin(), items.end(), [&output](const auto& item) { output << ' ' << item; });
    output << '\n';
}

template <typename Items, typename Expected>
void printResult(std::ostream& output, const std::string& label, const Items& sorted, const Expected& expected)
{
    printItems(output, label, sorted);
    const bool matches = std::equal(sorted.begin(), sorted.end(), expected.begin(), expected.end());
    output << "  совпадает с std::stable_sort: " << (matches ? "да" : "НЕТ") << '\n';
}

/// Сортирует диапазон выбранным алгоритмом; для MSD radix ключ задаёт @p radixSort.
template <typename Range, typename RadixSort>
void sortByAlgorithm(bool useBinaryTree, Range& range, RadixSort radixSort)
{
    if (useBinaryTree) {
        binaryTreeSort(range);
        return;
    }
    radixSort(range);
}

}  // namespace

SortingMenu::SortingMenu(ConsoleIo& io) : io_(io) {}

void SortingMenu::run()
{
    const std::vector<MenuItem> items{
        {"Целые числа (std::vector и обычный массив)", [this] { sortIntegers(); }},
        {"Строки", [this] { sortStrings(); }},
        {"Объекты класса Person (по возрасту или имени)", [this] { sortPeople(); }},
    };
    runMenuLoop(io_, "Сортировки", items, "Назад");
}

SortingMenu::Algorithm SortingMenu::askAlgorithm()
{
    io_.out() << "Алгоритм: " << kBinaryTreeChoice << " - Binary tree sort, " << kMsdRadixChoice << " - MSD Radix sort\n";
    while (true) {
        const int choice = io_.askNumber<int>("Ваш выбор: ");
        if (choice == kBinaryTreeChoice) {
            return Algorithm::BinaryTree;
        }
        if (choice == kMsdRadixChoice) {
            return Algorithm::MsdRadix;
        }
        io_.out() << "Выберите " << kBinaryTreeChoice << " или " << kMsdRadixChoice << ".\n";
    }
}

SortingMenu::PersonKey SortingMenu::askPersonKey()
{
    io_.out() << "Ключ: " << kAgeChoice << " - возраст, " << kNameChoice << " - имя\n";
    while (true) {
        const int choice = io_.askNumber<int>("Ваш выбор: ");
        if (choice == kAgeChoice) {
            return PersonKey::Age;
        }
        if (choice == kNameChoice) {
            return PersonKey::Name;
        }
        io_.out() << "Выберите " << kAgeChoice << " или " << kNameChoice << ".\n";
    }
}

std::vector<int> SortingMenu::readIntegers()
{
    const std::string line = io_.askLine("Введите целые числа через пробел (пустая строка - пример): ");
    const std::vector<std::string> words = splitWords(line);
    if (words.empty()) {
        return kSampleIntegers;
    }
    std::vector<int> numbers;
    for (const std::string& word : words) {
        const std::optional<int> number = parseNumber<int>(word);
        if (!number.has_value()) {
            throw std::invalid_argument("'" + word + "' не является целым числом");
        }
        numbers.push_back(*number);
    }
    return numbers;
}

std::vector<std::string> SortingMenu::readWords()
{
    const std::string line = io_.askLine("Введите слова через пробел (пустая строка - пример): ");
    const std::vector<std::string> words = splitWords(line);
    return words.empty() ? kSampleWords : words;
}

std::vector<Person> SortingMenu::readPeople()
{
    io_.out() << "Вводите людей по одному в строке в формате «Имя Возраст»; пустая строка - конец ввода"
                 " (если ничего не введено - берётся пример).\n";
    std::vector<Person> people;
    while (true) {
        const std::vector<std::string> words = splitWords(io_.askLine("> "));
        if (words.empty()) {
            return people.empty() ? kSamplePeople : people;
        }
        const std::optional<unsigned> age = parseNumber<unsigned>(words.back());
        if (words.size() < 2 || !age.has_value()) {
            io_.out() << "Ожидается «Имя Возраст», например: Анна 25\n";
            continue;
        }
        people.emplace_back(words.front(), *age);
    }
}

void SortingMenu::sortIntegers()
{
    const std::vector<int> numbers = readIntegers();
    const bool useBinaryTree = askAlgorithm() == Algorithm::BinaryTree;
    const auto radixSort = [](auto& range) { msdRadixSort(range); };
    std::vector<int> expected = numbers;
    std::stable_sort(expected.begin(), expected.end());

    std::vector<int> vectorCopy = numbers;
    sortByAlgorithm(useBinaryTree, vectorCopy, radixSort);

    const auto rawArray = std::make_unique<int[]>(numbers.size());
    std::copy(numbers.begin(), numbers.end(), rawArray.get());
    std::span<int> arrayView(rawArray.get(), numbers.size());
    sortByAlgorithm(useBinaryTree, arrayView, radixSort);

    printItems(io_.out(), "Исходные данные", numbers);
    printResult(io_.out(), "std::vector", vectorCopy, expected);
    printResult(io_.out(), "Массив", arrayView, expected);
}

void SortingMenu::sortStrings()
{
    const std::vector<std::string> words = readWords();
    const bool useBinaryTree = askAlgorithm() == Algorithm::BinaryTree;
    std::vector<std::string> expected = words;
    std::stable_sort(expected.begin(), expected.end());

    std::vector<std::string> sorted = words;
    sortByAlgorithm(useBinaryTree, sorted, [](auto& range) { msdRadixSortStrings(range); });

    printItems(io_.out(), "Исходные данные", words);
    printResult(io_.out(), "Результат", sorted, expected);
}

void SortingMenu::sortPeopleBy(Algorithm algorithm, PersonKey key, std::vector<Person>& people) const
{
    if (algorithm == Algorithm::BinaryTree) {
        binaryTreeSort(people, personComparator(key == PersonKey::Age));
        return;
    }
    if (key == PersonKey::Age) {
        msdRadixSort(people, [](const Person& person) { return person.age(); });
        return;
    }
    msdRadixSortStrings(people, [](const Person& person) -> const std::string& { return person.name(); });
}

void SortingMenu::sortPeople()
{
    const std::vector<Person> people = readPeople();
    const PersonKey key = askPersonKey();
    const Algorithm algorithm = askAlgorithm();
    std::vector<Person> expected = people;
    std::stable_sort(expected.begin(), expected.end(), personComparator(key == PersonKey::Age));

    std::vector<Person> sorted = people;
    sortPeopleBy(algorithm, key, sorted);

    printItems(io_.out(), "Исходные данные", people);
    printResult(io_.out(), "Результат (сортировка устойчива)", sorted, expected);
}

}  // namespace lab4::app

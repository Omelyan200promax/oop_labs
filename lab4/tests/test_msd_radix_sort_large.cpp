// Крупные входные данные: диапазоны длиннее порога вставок, чтобы пройти путь
// «раскладка по корзинам» для каждого используемого типа ключа.
#include <algorithm>
#include <cstdint>
#include <limits>
#include <random>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "lab4/MsdRadixSort.hpp"
#include "lab4/Person.hpp"
#include "test_framework.hpp"

using lab4::msdRadixSort;
using lab4::msdRadixSortStrings;

namespace {

template <typename Integer>
void checkIntegerType(std::size_t size, std::uint32_t seed)
{
    std::mt19937_64 generator(seed);
    std::vector<Integer> data(size);
    for (Integer& value : data) {
        // 64 случайных бит, приведённых к целевому типу (в C++20 приведение определено по модулю 2^N)
        value = static_cast<Integer>(generator());
    }
    auto expected = data;
    std::sort(expected.begin(), expected.end());
    msdRadixSort(data);
    CHECK(data == expected);
}

template <typename Integer>
void checkIntegerTypeAllSizes()
{
    checkIntegerType<Integer>(5, 1);      // вставки
    checkIntegerType<Integer>(16, 2);     // ровно порог
    checkIntegerType<Integer>(17, 3);     // первая раскладка по корзинам
    checkIntegerType<Integer>(3000, 4);   // несколько уровней
}

std::vector<std::string> randomStrings(std::size_t size, std::uint32_t seed, int maxLength, int alphabet)
{
    std::mt19937 generator(seed);
    std::uniform_int_distribution<int> length(0, maxLength);
    std::uniform_int_distribution<int> letter(0, alphabet - 1);
    std::vector<std::string> result(size);
    for (auto& text : result) {
        text.resize(static_cast<std::size_t>(length(generator)));
        for (char& symbol : text) {
            symbol = static_cast<char>('a' + letter(generator));
        }
    }
    return result;
}

}  // namespace

TEST("msdRadixSort: все целочисленные типы на малых и больших данных")
{
    checkIntegerTypeAllSizes<std::int8_t>();
    checkIntegerTypeAllSizes<std::uint8_t>();
    checkIntegerTypeAllSizes<std::int16_t>();
    checkIntegerTypeAllSizes<std::uint16_t>();
    checkIntegerTypeAllSizes<std::int32_t>();
    checkIntegerTypeAllSizes<std::uint32_t>();
    checkIntegerTypeAllSizes<std::int64_t>();
    checkIntegerTypeAllSizes<std::uint64_t>();
    checkIntegerTypeAllSizes<char>();
    checkIntegerTypeAllSizes<long long>();
}

TEST("msdRadixSort: Person по возрасту на крупных данных, устойчивость")
{
    using lab4::Person;
    auto key = [](const Person& p) { return p.age(); };
    std::vector<Person> few{{"a", 3}, {"b", 1}, {"c", 3}, {"d", 1}};
    msdRadixSort(few, key);  // короткий диапазон: вставки
    CHECK_EQ(few[0].name(), std::string("b"));
    CHECK_EQ(few[3].name(), std::string("c"));
    std::vector<Person> people;
    for (unsigned i = 0; i < 400; ++i) {
        people.emplace_back("p" + std::to_string(i), (i * 37u) % 50u);
    }
    msdRadixSort(people, key);
    for (std::size_t i = 1; i < people.size(); ++i) {
        CHECK(people[i - 1].age() <= people[i].age());
    }
    // среди равных возрастов порядок исходный: номер в имени растёт
    for (std::size_t i = 1; i < people.size(); ++i) {
        if (people[i - 1].age() == people[i].age()) {
            CHECK(std::stoi(people[i - 1].name().substr(1)) < std::stoi(people[i].name().substr(1)));
        }
    }
}

TEST("msdRadixSort: ключ-функция, возвращающая значение, на крупных данных")
{
    using Item = std::pair<std::int16_t, int>;
    auto key = [](const Item& item) { return item.first; };
    std::vector<Item> few{{5, 0}, {-5, 1}, {5, 2}};
    msdRadixSort(few, key);  // короткий диапазон: вставки
    CHECK_EQ(few[0].second, 1);
    std::vector<Item> data;
    for (int i = 0; i < 600; ++i) {
        data.emplace_back(static_cast<std::int16_t>((i * 7919) % 2001 - 1000), i);
    }
    msdRadixSort(data, key);
    for (std::size_t i = 1; i < data.size(); ++i) {
        CHECK(data[i - 1].first < data[i].first || (data[i - 1].first == data[i].first && data[i - 1].second < data[i].second));
    }
}

TEST("msdRadixSortStrings: разные размеры и алфавиты")
{
    for (std::size_t size : {5u, 16u, 17u, 300u, 4000u}) {
        for (int alphabet : {1, 2, 4, 26}) {
            auto data = randomStrings(size, static_cast<std::uint32_t>(size) + static_cast<std::uint32_t>(alphabet), 20, alphabet);
            auto expected = data;
            std::sort(expected.begin(), expected.end());
            msdRadixSortStrings(data);
            CHECK(data == expected);
        }
    }
}

TEST("msdRadixSortStrings: длинный общий префикс (явный стек вместо рекурсии)")
{
    std::vector<std::string> data;
    const std::string prefix(5000, 'x');
    for (int i = 0; i < 40; ++i) {
        data.push_back(prefix + std::to_string(40 - i));
    }
    auto expected = data;
    std::sort(expected.begin(), expected.end());
    msdRadixSortStrings(data);
    CHECK(data == expected);
}

TEST("msdRadixSortStrings: ключ-функции (string_view, const char*, значение) на крупных данных")
{
    const auto base = randomStrings(500, 99, 10, 5);

    std::vector<std::string_view> views(base.begin(), base.end());
    auto expectedViews = views;
    std::sort(expectedViews.begin(), expectedViews.end());
    msdRadixSortStrings(views);
    CHECK(views == expectedViews);

    std::vector<const char*> raw;
    for (const auto& text : base) {
        raw.push_back(text.c_str());
    }
    msdRadixSortStrings(raw);
    CHECK(std::is_sorted(raw.begin(), raw.end(), [](const char* l, const char* r) { return std::string_view(l) < std::string_view(r); }));

    using lab4::Person;
    std::vector<Person> people;
    for (std::size_t i = 0; i < base.size(); ++i) {
        people.emplace_back(base[i], static_cast<unsigned>(i));
    }
    auto byName = [](const Person& p) -> const std::string& { return p.name(); };
    std::vector<Person> few{{"b", 1}, {"a", 2}};
    msdRadixSortStrings(few, byName);
    CHECK_EQ(few[0].name(), std::string("a"));
    msdRadixSortStrings(people, byName);  // по ссылке
    for (std::size_t i = 1; i < people.size(); ++i) {
        CHECK(people[i - 1].name() <= people[i].name());
    }

    auto byValueKey = [](const Person& p) { return p.name(); };
    std::vector<Person> fewByValue{{"b", 1}, {"a", 2}};
    msdRadixSortStrings(fewByValue, byValueKey);
    CHECK_EQ(fewByValue[0].name(), std::string("a"));
    std::vector<Person> byValue(people.rbegin(), people.rend());
    msdRadixSortStrings(byValue, byValueKey);  // по значению
    for (std::size_t i = 1; i < byValue.size(); ++i) {
        CHECK(byValue[i - 1].name() <= byValue[i].name());
    }
}

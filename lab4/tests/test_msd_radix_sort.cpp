#include <algorithm>
#include <climits>
#include <cstdint>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "lab4/MsdRadixSort.hpp"
#include "lab4/Person.hpp"
#include "test_framework.hpp"

using lab4::msdRadixSort;
using lab4::msdRadixSortStrings;

TEST("msdRadixSort: пустой и одноэлементный диапазоны")
{
    std::vector<int> empty;
    msdRadixSort(empty);
    CHECK(empty.empty());
    std::vector<int> one{-1};
    msdRadixSort(one);
    CHECK_EQ(one, std::vector<int>{-1});
}

TEST("msdRadixSort: знаковые числа, включая границы типа")
{
    std::vector<int> data{5, -3, 0, INT_MAX, INT_MIN, -1, 1, 256, -256, 255};
    auto expected = data;
    std::sort(expected.begin(), expected.end());
    msdRadixSort(data);
    CHECK_EQ(data, expected);
}

TEST("msdRadixSort: разные целочисленные типы")
{
    std::vector<std::int8_t> small{5, -128, 127, 0, -1};
    msdRadixSort(small);
    CHECK(std::is_sorted(small.begin(), small.end()));

    std::vector<std::uint64_t> wide{UINT64_MAX, 0, 1ULL << 40, 12345, 1ULL << 63};
    msdRadixSort(wide);
    CHECK(std::is_sorted(wide.begin(), wide.end()));

    std::vector<std::int64_t> signedWide{INT64_MIN, INT64_MAX, -1, 0, 1};
    msdRadixSort(signedWide);
    CHECK(std::is_sorted(signedWide.begin(), signedWide.end()));

    std::vector<unsigned short> shorts{65535, 0, 256, 255};
    msdRadixSort(shorts);
    CHECK(std::is_sorted(shorts.begin(), shorts.end()));
}

TEST("msdRadixSort: случайные данные против std::sort (разные размеры)")
{
    std::mt19937 generator(2024);
    std::uniform_int_distribution<int> distribution(INT_MIN, INT_MAX);
    for (std::size_t size : {2u, 10u, 31u, 100u, 1000u, 5000u}) {
        std::vector<int> data(size);
        for (int& value : data) {
            value = distribution(generator);
        }
        auto expected = data;
        std::sort(expected.begin(), expected.end());
        msdRadixSort(data);
        CHECK_EQ(data, expected);
    }
}

TEST("msdRadixSort: много дубликатов и все элементы равны")
{
    std::vector<int> data;
    for (int i = 0; i < 500; ++i) {
        data.push_back(i % 3 - 1);
    }
    msdRadixSort(data);
    CHECK(std::is_sorted(data.begin(), data.end()));

    std::vector<int> same(200, 9);
    msdRadixSort(same);
    CHECK_EQ(same, std::vector<int>(200, 9));
}

TEST("msdRadixSort: ключ-функция и устойчивость")
{
    using Item = std::pair<int, int>;
    auto key = [](const Item& item) { return item.first; };
    std::vector<Item> small{{2, 0}, {1, 1}, {2, 2}, {1, 3}};
    msdRadixSort(small, key);  // короткий диапазон: вставки
    CHECK_EQ(small[0].second, 1);
    CHECK_EQ(small[1].second, 3);
    CHECK_EQ(small[2].second, 0);
    CHECK_EQ(small[3].second, 2);
    std::vector<Item> data;
    for (int i = 0; i < 300; ++i) {
        data.emplace_back((i * 7) % 5 - 2, i);
    }
    msdRadixSort(data, key);
    for (std::size_t i = 1; i < data.size(); ++i) {
        CHECK(data[i - 1].first < data[i].first || (data[i - 1].first == data[i].first && data[i - 1].second < data[i].second));
    }
}

TEST("msdRadixSort: пара итераторов (часть диапазона)")
{
    std::vector<int> data{9, 8, 7, 6, 5, 4};
    msdRadixSort(data.begin() + 1, data.begin() + 5);
    CHECK_EQ(data, (std::vector<int>{9, 5, 6, 7, 8, 4}));
}

TEST("msdRadixSort: Person по возрасту")
{
    using lab4::Person;
    std::vector<Person> people{{"A", 30}, {"B", 20}, {"C", 30}, {"D", 10}};
    msdRadixSort(people, [](const Person& p) { return p.age(); });
    CHECK_EQ(people[0].name(), std::string("D"));
    CHECK_EQ(people[1].name(), std::string("B"));
    CHECK_EQ(people[2].name(), std::string("A"));  // устойчивость: A раньше C
    CHECK_EQ(people[3].name(), std::string("C"));
}

TEST("msdRadixSortStrings: базовая сортировка и порядок std::string")
{
    std::vector<std::string> data{"banana", "apple", "app", "", "apple pie", "Banana", "b", "a"};
    auto expected = data;
    std::sort(expected.begin(), expected.end());
    msdRadixSortStrings(data);
    CHECK_EQ(data, expected);
}

TEST("msdRadixSortStrings: префиксы, дубликаты, пустые строки, пустой диапазон")
{
    std::vector<std::string> data{"aa", "a", "aaa", "a", "", "", "aa"};
    msdRadixSortStrings(data);
    CHECK_EQ(data, (std::vector<std::string>{"", "", "a", "a", "aa", "aa", "aaa"}));

    std::vector<std::string> empty;
    msdRadixSortStrings(empty);
    CHECK(empty.empty());
}

TEST("msdRadixSortStrings: байты >= 128 (кириллица UTF-8) и случайные строки")
{
    std::vector<std::string> data{"яблоко", "арбуз", "банан", "Яблоко", "abc"};
    auto expected = data;
    std::sort(expected.begin(), expected.end());
    msdRadixSortStrings(data);
    CHECK_EQ(data, expected);

    std::mt19937 generator(7);
    std::uniform_int_distribution<int> length(0, 12);
    std::uniform_int_distribution<int> letter('a', 'd');
    std::vector<std::string> random(1000);
    for (auto& s : random) {
        s.resize(static_cast<std::size_t>(length(generator)));
        for (char& c : s) {
            c = static_cast<char>(letter(generator));
        }
    }
    auto sortedRandom = random;
    std::sort(sortedRandom.begin(), sortedRandom.end());
    msdRadixSortStrings(random);
    CHECK_EQ(random, sortedRandom);
}

TEST("msdRadixSortStrings: ключ-функция, устойчивость")
{
    using Item = std::pair<std::string, int>;
    std::vector<Item> data{{"b", 0}, {"a", 1}, {"b", 2}, {"a", 3}};
    msdRadixSortStrings(data, [](const Item& item) -> const std::string& { return item.first; });
    CHECK_EQ(data[0].second, 1);
    CHECK_EQ(data[1].second, 3);
    CHECK_EQ(data[2].second, 0);
    CHECK_EQ(data[3].second, 2);
}

TEST("msdRadixSortStrings: Person по имени")
{
    using lab4::Person;
    std::vector<Person> people{{"Борис", 1}, {"Анна", 2}, {"Виктор", 3}};
    msdRadixSortStrings(people, [](const Person& p) -> const std::string& { return p.name(); });
    CHECK_EQ(people[0].name(), std::string("Анна"));
    CHECK_EQ(people[2].name(), std::string("Виктор"));
}

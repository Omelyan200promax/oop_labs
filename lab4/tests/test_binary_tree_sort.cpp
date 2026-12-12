#include <algorithm>
#include <array>
#include <functional>
#include <list>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "lab4/BinaryTreeSort.hpp"
#include "lab4/Person.hpp"
#include "test_framework.hpp"

using lab4::binaryTreeSort;

TEST("binaryTreeSort: пустой и одноэлементный диапазоны")
{
    std::vector<int> empty;
    binaryTreeSort(empty);
    CHECK(empty.empty());

    std::vector<int> one{42};
    binaryTreeSort(one);
    CHECK_EQ(one, std::vector<int>{42});
}

TEST("binaryTreeSort: обычный вектор")
{
    std::vector<int> data{5, 3, 8, 1, 9, 2, 7};
    binaryTreeSort(data);
    CHECK_EQ(data, (std::vector<int>{1, 2, 3, 5, 7, 8, 9}));
}

TEST("binaryTreeSort: дубликаты, отрицательные, уже отсортированные и обратные данные")
{
    std::vector<int> duplicates{3, 1, 3, 1, 2, 2, -5, -5};
    binaryTreeSort(duplicates);
    CHECK(std::is_sorted(duplicates.begin(), duplicates.end()));
    CHECK_EQ(duplicates.size(), 8u);

    std::vector<int> sorted(100);
    std::iota(sorted.begin(), sorted.end(), 0);
    auto expected = sorted;
    binaryTreeSort(sorted);
    CHECK_EQ(sorted, expected);

    std::vector<int> reversed(expected.rbegin(), expected.rend());
    binaryTreeSort(reversed);
    CHECK_EQ(reversed, expected);
}

TEST("binaryTreeSort: все элементы равны")
{
    std::vector<int> data(50, 7);
    binaryTreeSort(data);
    CHECK_EQ(data, std::vector<int>(50, 7));
}

TEST("binaryTreeSort: вырожденные данные большого размера не переполняют стек")
{
    std::vector<int> data(20000);
    std::iota(data.begin(), data.end(), 0);
    binaryTreeSort(data);
    CHECK(std::is_sorted(data.begin(), data.end()));
}

TEST("binaryTreeSort: сравнение со std::sort на случайных данных")
{
    std::mt19937 generator(12345);
    std::uniform_int_distribution<int> distribution(-1000, 1000);
    for (int round = 0; round < 20; ++round) {
        std::vector<int> data(static_cast<std::size_t>(round * 37));
        for (int& value : data) {
            value = distribution(generator);
        }
        auto expected = data;
        std::sort(expected.begin(), expected.end());
        binaryTreeSort(data);
        CHECK_EQ(data, expected);
    }
}

TEST("binaryTreeSort: пользовательский компаратор (по убыванию)")
{
    std::vector<int> data{4, 1, 3, 2};
    binaryTreeSort(data, std::greater<>{});
    CHECK_EQ(data, (std::vector<int>{4, 3, 2, 1}));
}

TEST("binaryTreeSort: встроенный массив, std::array, пара итераторов")
{
    int raw[] = {3, 2, 1};
    binaryTreeSort(raw);
    CHECK(raw[0] == 1 && raw[1] == 2 && raw[2] == 3);

    std::array<int, 4> array{9, 7, 8, 6};
    binaryTreeSort(array);
    CHECK(std::is_sorted(array.begin(), array.end()));

    std::vector<int> data{5, 4, 3, 2, 1};
    binaryTreeSort(data.begin() + 1, data.end() - 1);
    CHECK_EQ(data, (std::vector<int>{5, 2, 3, 4, 1}));
}

TEST("binaryTreeSort: std::list (прямые итераторы)")
{
    std::list<int> data{5, 1, 4, 2, 3};
    binaryTreeSort(data);
    CHECK_EQ(data, (std::list<int>{1, 2, 3, 4, 5}));
}

TEST("binaryTreeSort: строки")
{
    std::vector<std::string> data{"pear", "apple", "fig", "banana"};
    binaryTreeSort(data);
    CHECK_EQ(data, (std::vector<std::string>{"apple", "banana", "fig", "pear"}));
}

TEST("binaryTreeSort: Person, естественный порядок")
{
    using lab4::Person;
    std::vector<Person> people{{"Борис", 30}, {"Анна", 40}, {"Анна", 20}};
    binaryTreeSort(people);
    CHECK(people[0] == Person("Анна", 20));
    CHECK(people[1] == Person("Анна", 40));
    CHECK(people[2] == Person("Борис", 30));
}

TEST("binaryTreeSort: устойчивость")
{
    using Item = std::pair<int, int>;  // (ключ, исходный номер)
    std::vector<Item> data;
    for (int i = 0; i < 60; ++i) {
        data.emplace_back(i % 4, i);
    }
    binaryTreeSort(data, [](const Item& l, const Item& r) { return l.first < r.first; });
    for (std::size_t i = 1; i < data.size(); ++i) {
        CHECK(data[i - 1].first < data[i].first || (data[i - 1].first == data[i].first && data[i - 1].second < data[i].second));
    }
}

TEST("binaryTreeSort: исключение компаратора оставляет диапазон без изменений")
{
    std::vector<int> data{5, 3, 4, 1, 2};
    const auto original = data;
    int calls = 0;
    auto throwing = [&calls](int l, int r) {
        if (++calls > 3) {
            throw std::runtime_error("boom");
        }
        return l < r;
    };
    CHECK_THROWS_AS(binaryTreeSort(data, throwing), std::runtime_error);
    CHECK_EQ(data, original);
}

TEST("binaryTreeSort: короткие диапазоны разных типов и контейнеров")
{
    std::list<int> list{2, 1};
    binaryTreeSort(list);
    CHECK_EQ(list, (std::list<int>{1, 2}));
    std::list<int> emptyList;
    binaryTreeSort(emptyList);
    std::vector<std::string> oneString{"x"};
    binaryTreeSort(oneString);
    std::vector<lab4::Person> onePerson{{"A", 1}};
    binaryTreeSort(onePerson);
    int single[] = {1};
    binaryTreeSort(single);
    std::vector<int> v{3, 1, 2};
    binaryTreeSort(v, std::greater<>{});
    CHECK_EQ(v, (std::vector<int>{3, 2, 1}));
    std::vector<int> none;
    binaryTreeSort(none, std::greater<>{});
    std::vector<std::pair<int, int>> pairs{{2, 0}, {1, 0}};
    binaryTreeSort(pairs, [](const auto& l, const auto& r) { return l.first < r.first; });
    CHECK_EQ(pairs[0].first, 1);
    std::vector<std::pair<int, int>> onePair{{1, 1}};
    binaryTreeSort(onePair, [](const auto& l, const auto& r) { return l.first < r.first; });
}

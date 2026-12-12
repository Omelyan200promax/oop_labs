/**
 * @file BinaryTreeSort.hpp
 * @brief Обобщённая сортировка бинарным деревом (Binary tree sort).
 */
#pragma once

#include <cstddef>
#include <functional>
#include <iterator>
#include <ranges>
#include <utility>
#include <vector>

namespace lab4 {

/// @cond INTERNAL
namespace detail {

/// Признак отсутствия потомка у узла дерева.
constexpr std::size_t kNoChild = static_cast<std::size_t>(-1);

/// Индекс корня дерева (корнем всегда становится первый элемент последовательности).
constexpr std::size_t kRootIndex = 0;

/**
 * @brief Узел бинарного дерева поиска.
 *
 * Значения хранятся отдельно, в векторе значений; узел хранит только индексы
 * потомков. Благодаря этому дерево не использует рекурсию и динамические
 * указатели: оно не переполняет стек на вырожденных (уже отсортированных) данных.
 */
struct TreeNode {
    std::size_t left = kNoChild;   ///< Индекс левого потомка.
    std::size_t right = kNoChild;  ///< Индекс правого потомка.
};

/**
 * @brief Вставляет элемент с индексом @p index в дерево.
 *
 * Равные элементы уходят в правое поддерево, поэтому сортировка устойчива.
 *
 * @tparam Value   Тип элементов.
 * @tparam Compare Тип компаратора «строго меньше».
 * @param tree     Дерево (индексы совпадают с индексами @p values).
 * @param values   Значения элементов.
 * @param index    Индекс вставляемого элемента.
 * @param isLess   Компаратор.
 */
template <typename Value, typename Compare>
void insertIntoTree(std::vector<TreeNode>& tree, const std::vector<Value>& values, std::size_t index, Compare& isLess)
{
    std::size_t current = kRootIndex;
    while (true) {
        const bool goLeft = isLess(values[index], values[current]);
        std::size_t& childSlot = goLeft ? tree[current].left : tree[current].right;
        if (childSlot == kNoChild) {
            childSlot = index;
            return;
        }
        current = childSlot;
    }
}

/**
 * @brief Выписывает значения дерева в порядке симметричного обхода (без рекурсии).
 *
 * @tparam Value    Тип элементов.
 * @tparam Iterator Тип выходного итератора.
 * @param tree      Построенное дерево.
 * @param values    Значения элементов (перемещаются в результат).
 * @param output    Начало диапазона, в который записывается результат.
 */
template <typename Value, typename Iterator>
void writeInOrder(const std::vector<TreeNode>& tree, std::vector<Value>& values, Iterator output)
{
    std::vector<std::size_t> pendingNodes;
    std::size_t current = kRootIndex;
    while (current != kNoChild || !pendingNodes.empty()) {
        while (current != kNoChild) {
            pendingNodes.push_back(current);
            current = tree[current].left;
        }
        current = pendingNodes.back();
        pendingNodes.pop_back();
        *output = std::move(values[current]);
        ++output;
        current = tree[current].right;
    }
}

}  // namespace detail
/// @endcond

/**
 * @brief Сортирует диапазон бинарным деревом поиска.
 *
 * Элементы по очереди вставляются в бинарное дерево поиска, после чего
 * записываются обратно симметричным обходом. Сортировка устойчива.
 *
 * Сложность: в среднем O(n log n), в худшем случае (уже упорядоченные данные)
 * O(n^2); дополнительная память O(n).
 *
 * Если компаратор бросает исключение, исходный диапазон остаётся без изменений,
 * так как дерево строится по копии элементов.
 *
 * @tparam Iterator Прямой итератор (массивы, std::vector, std::list и т. д.).
 * @tparam Compare  Тип компаратора «строго меньше».
 * @param first     Начало диапазона.
 * @param last      Конец диапазона (за последним элементом).
 * @param isLess    Компаратор; по умолчанию std::less<>.
 */
template <std::forward_iterator Iterator, typename Compare = std::less<>>
void binaryTreeSort(Iterator first, Iterator last, Compare isLess = Compare{})
{
    using Value = std::iter_value_t<Iterator>;
    const auto count = static_cast<std::size_t>(std::distance(first, last));
    if (count < 2) {
        return;
    }
    std::vector<Value> values(first, last);
    std::vector<detail::TreeNode> tree(count);
    for (std::size_t index = detail::kRootIndex + 1; index < count; ++index) {
        detail::insertIntoTree(tree, values, index, isLess);
    }
    detail::writeInOrder(tree, values, first);
}

/**
 * @brief Сортирует контейнер или массив целиком.
 *
 * Принимает как встроенные массивы, так и стандартные коллекции
 * (std::vector, std::array, std::span, std::list и т. д.).
 *
 * @tparam Range   Тип диапазона.
 * @tparam Compare Тип компаратора «строго меньше».
 * @param range    Сортируемый диапазон.
 * @param isLess   Компаратор; по умолчанию std::less<>.
 */
template <std::ranges::forward_range Range, typename Compare = std::less<>>
    requires std::ranges::common_range<Range>
void binaryTreeSort(Range&& range, Compare isLess = Compare{})
{
    binaryTreeSort(std::ranges::begin(range), std::ranges::end(range), std::move(isLess));
}

}  // namespace lab4

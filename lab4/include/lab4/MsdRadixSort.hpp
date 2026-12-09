/**
 * @file MsdRadixSort.hpp
 * @brief Обобщённая поразрядная сортировка MSD Radix sort (от старшего разряда к младшему).
 */
#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <numeric>
#include <ranges>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace lab4 {

/// @cond INTERNAL
namespace detail {

constexpr std::size_t kBitsPerByte = 8;
constexpr std::size_t kByteValueCount = std::size_t{1} << kBitsPerByte;
constexpr std::size_t kByteMask = kByteValueCount - 1;
/// Для строк: одна корзина на каждый байт плюс корзина «строка закончилась».
constexpr std::size_t kStringBucketCount = kByteValueCount + 1;
/// Корзина «строка закончилась»: её элементы уже на своих местах.
constexpr std::size_t kTerminatorBucket = 0;
/// Диапазоны не длиннее этого значения досортировываются вставками.
constexpr std::size_t kInsertionSortThreshold = 16;
constexpr std::size_t kUnlimitedDigits = std::numeric_limits<std::size_t>::max();

/// Подзадача: отсортировать [begin, end) начиная с разряда digitIndex.
struct RadixTask {
    std::size_t begin;
    std::size_t end;
    std::size_t digitIndex;
};

/// Описание «алфавита» ключа.
struct RadixShape {
    std::size_t bucketCount;       ///< Количество корзин (значений одного разряда).
    std::size_t maxDigits;         ///< Максимальное число разрядов ключа.
    bool hasTerminatorBucket;      ///< Есть ли корзина 0 для «ключ закончился» (строки).
};

/// Целые типы, пригодные в качестве ключа (bool исключён).
template <typename Key>
concept RadixInteger = std::integral<Key> && !std::same_as<Key, bool>;

/**
 * @brief Преобразует целое в беззнаковое так, чтобы порядок беззнаковых значений
 *        совпадал с порядком исходных (для знаковых типов инвертируется старший бит).
 */
template <RadixInteger Key>
constexpr std::make_unsigned_t<Key> toOrderedUnsigned(Key key) noexcept
{
    using Unsigned = std::make_unsigned_t<Key>;
    const auto bits = static_cast<Unsigned>(key);
    if constexpr (std::is_signed_v<Key>) {
        constexpr auto signBit = static_cast<Unsigned>(Unsigned{1} << (std::numeric_limits<Unsigned>::digits - 1));
        return static_cast<Unsigned>(bits ^ signBit);
    } else {
        return bits;
    }
}

/// Возвращает байт числа с номером digitIndex, считая от старшего (0 — старший).
template <typename Unsigned>
constexpr std::size_t extractByte(Unsigned orderedKey, std::size_t digitIndex) noexcept
{
    const std::size_t lastDigit = sizeof(Unsigned) - 1;
    const std::size_t shift = kBitsPerByte * (lastDigit - digitIndex);
    return static_cast<std::size_t>(orderedKey >> shift) & kByteMask;
}

/// Возвращает «разряд» строки: 0 — строка закончилась, иначе код символа + 1.
constexpr std::size_t extractCharacter(std::string_view text, std::size_t digitIndex) noexcept
{
    if (digitIndex >= text.size()) {
        return kTerminatorBucket;
    }
    return static_cast<std::size_t>(static_cast<unsigned char>(text[digitIndex])) + 1;
}

/// Сравнивает два элемента по разрядам, начиная с разряда @p fromDigit.
template <typename Value, typename DigitFunction>
bool lessByDigits(const Value& left, const Value& right, std::size_t fromDigit, const RadixShape& shape,
                  DigitFunction& digitOf)
{
    for (std::size_t digit = fromDigit; digit < shape.maxDigits; ++digit) {
        const std::size_t leftDigit = digitOf(left, digit);
        const std::size_t rightDigit = digitOf(right, digit);
        if (leftDigit != rightDigit) {
            return leftDigit < rightDigit;
        }
        if (shape.hasTerminatorBucket && leftDigit == kTerminatorBucket) {
            return false;
        }
    }
    return false;
}

/// Устойчивая сортировка вставками по разрядам для коротких диапазонов.
template <typename Iterator, typename DigitFunction>
void insertionSortByDigits(Iterator first, Iterator last, std::size_t fromDigit, const RadixShape& shape,
                           DigitFunction& digitOf)
{
    for (Iterator current = std::next(first); current != last; ++current) {
        auto moving = std::move(*current);
        Iterator hole = current;
        while (hole != first && lessByDigits(moving, *std::prev(hole), fromDigit, shape, digitOf)) {
            *hole = std::move(*std::prev(hole));
            --hole;
        }
        *hole = std::move(moving);
    }
}

/**
 * @brief Раскладывает элементы подзадачи по корзинам текущего разряда (устойчиво).
 * @return Границы корзин относительно начала подзадачи (bucketCount + 1 значение).
 */
template <typename Iterator, typename Value, typename DigitFunction>
std::vector<std::size_t> distributeByDigit(Iterator first, const RadixTask& task, std::vector<Value>& auxiliary,
                                           const RadixShape& shape, DigitFunction& digitOf)
{
    std::vector<std::size_t> boundaries(shape.bucketCount + 1, 0);
    for (std::size_t index = task.begin; index < task.end; ++index) {
        ++boundaries[digitOf(first[index], task.digitIndex) + 1];
    }
    std::partial_sum(boundaries.begin(), boundaries.end(), boundaries.begin());

    std::move(first + task.begin, first + task.end, auxiliary.begin() + task.begin);
    std::vector<std::size_t> nextSlot(boundaries.begin(), boundaries.end() - 1);
    for (std::size_t index = task.begin; index < task.end; ++index) {
        const std::size_t bucket = digitOf(auxiliary[index], task.digitIndex);
        first[task.begin + nextSlot[bucket]] = std::move(auxiliary[index]);
        ++nextSlot[bucket];
    }
    return boundaries;
}

/// Добавляет в стек подзадачи для корзин, в которых больше одного элемента.
inline void scheduleBuckets(const RadixTask& task, const std::vector<std::size_t>& boundaries, const RadixShape& shape,
                            std::vector<RadixTask>& pendingTasks)
{
    if (task.digitIndex + 1 >= shape.maxDigits) {
        return;
    }
    const std::size_t firstBucket = shape.hasTerminatorBucket ? kTerminatorBucket + 1 : 0;
    for (std::size_t bucket = firstBucket; bucket < shape.bucketCount; ++bucket) {
        const std::size_t bucketBegin = task.begin + boundaries[bucket];
        const std::size_t bucketEnd = task.begin + boundaries[bucket + 1];
        if (bucketEnd - bucketBegin > 1) {
            pendingTasks.push_back({bucketBegin, bucketEnd, task.digitIndex + 1});
        }
    }
}

/// Обрабатывает одну подзадачу: вставками (мало элементов) или раскладкой по корзинам.
template <typename Iterator, typename Value, typename DigitFunction>
void processTask(Iterator first, const RadixTask& task, std::vector<Value>& auxiliary, const RadixShape& shape,
                 DigitFunction& digitOf, std::vector<RadixTask>& pendingTasks)
{
    if (task.end - task.begin <= kInsertionSortThreshold) {
        insertionSortByDigits(first + task.begin, first + task.end, task.digitIndex, shape, digitOf);
        return;
    }
    const std::vector<std::size_t> boundaries = distributeByDigit(first, task, auxiliary, shape, digitOf);
    scheduleBuckets(task, boundaries, shape, pendingTasks);
}

/**
 * @brief Общая реализация MSD radix sort.
 *
 * Рекурсия заменена явным стеком подзадач, поэтому длинные строки с общим
 * префиксом не переполняют стек вызовов.
 */
template <typename Iterator, typename DigitFunction>
void msdRadixSortImpl(Iterator first, Iterator last, const RadixShape& shape, DigitFunction digitOf)
{
    using Value = std::iter_value_t<Iterator>;
    const auto count = static_cast<std::size_t>(std::distance(first, last));
    if (count < 2 || shape.maxDigits == 0) {
        return;
    }
    std::vector<Value> auxiliary(first, last);
    std::vector<RadixTask> pendingTasks{{0, count, 0}};
    while (!pendingTasks.empty()) {
        const RadixTask task = pendingTasks.back();
        pendingTasks.pop_back();
        processTask(first, task, auxiliary, shape, digitOf, pendingTasks);
    }
}

}  // namespace detail
/// @endcond

/**
 * @brief Функтор-ключ по умолчанию: сам элемент является ключом.
 */
struct IdentityKey {
    /// Возвращает элемент без копирования.
    template <typename Element>
    constexpr const Element& operator()(const Element& element) const noexcept
    {
        return element;
    }
};

/**
 * @brief Сортирует диапазон по целочисленному ключу поразрядно, от старшего байта к младшему.
 *
 * Допускаются любые целые типы ключа (знаковые и беззнаковые, кроме bool).
 * Сортировка устойчива. Сложность O(w * n), где w — размер ключа в байтах;
 * дополнительная память O(n).
 *
 * @tparam Iterator Итератор произвольного доступа.
 * @tparam KeyFunction Функтор вида `Key(const Element&)`, возвращающий целый ключ.
 * @param first   Начало диапазона.
 * @param last    Конец диапазона.
 * @param keyOf   Функтор получения ключа; по умолчанию сам элемент.
 */
template <std::random_access_iterator Iterator, typename KeyFunction = IdentityKey>
void msdRadixSort(Iterator first, Iterator last, KeyFunction keyOf = KeyFunction{})
{
    using Value = std::iter_value_t<Iterator>;
    using Key = std::remove_cvref_t<std::invoke_result_t<KeyFunction&, const Value&>>;
    static_assert(detail::RadixInteger<Key>, "Ключ msdRadixSort должен быть целым типом (кроме bool)");

    const detail::RadixShape shape{detail::kByteValueCount, sizeof(Key), false};
    auto digitOf = [&keyOf](const Value& element, std::size_t digitIndex) {
        const auto orderedKey = detail::toOrderedUnsigned(keyOf(element));
        return detail::extractByte(orderedKey, digitIndex);
    };
    detail::msdRadixSortImpl(first, last, shape, digitOf);
}

/**
 * @brief Сортирует диапазон по целочисленному ключу (вариант для контейнеров и массивов).
 *
 * @tparam Range       Тип диапазона.
 * @tparam KeyFunction Функтор получения ключа.
 * @param range  Сортируемый диапазон.
 * @param keyOf  Функтор получения ключа; по умолчанию сам элемент.
 */
template <std::ranges::random_access_range Range, typename KeyFunction = IdentityKey>
    requires std::ranges::common_range<Range>
void msdRadixSort(Range&& range, KeyFunction keyOf = KeyFunction{})
{
    msdRadixSort(std::ranges::begin(range), std::ranges::end(range), std::move(keyOf));
}

/**
 * @brief Сортирует диапазон по строковому ключу в лексикографическом порядке байтов.
 *
 * Порядок совпадает с порядком std::string::operator<. Ключ — что-либо, из чего
 * можно построить std::string_view (std::string, const char*, std::string_view).
 * Сортировка устойчива.
 *
 * @tparam Iterator Итератор произвольного доступа.
 * @tparam KeyFunction Функтор вида `std::string(const Element&)` или `const std::string&(const Element&)`.
 * @param first   Начало диапазона.
 * @param last    Конец диапазона.
 * @param keyOf   Функтор получения ключа; по умолчанию сам элемент.
 */
template <std::random_access_iterator Iterator, typename KeyFunction = IdentityKey>
void msdRadixSortStrings(Iterator first, Iterator last, KeyFunction keyOf = KeyFunction{})
{
    using Value = std::iter_value_t<Iterator>;
    const detail::RadixShape shape{detail::kStringBucketCount, detail::kUnlimitedDigits, true};
    auto digitOf = [&keyOf](const Value& element, std::size_t digitIndex) {
        auto&& key = keyOf(element);
        return detail::extractCharacter(std::string_view(key), digitIndex);
    };
    detail::msdRadixSortImpl(first, last, shape, digitOf);
}

/**
 * @brief Сортирует диапазон по строковому ключу (вариант для контейнеров и массивов).
 *
 * @tparam Range       Тип диапазона.
 * @tparam KeyFunction Функтор получения строкового ключа.
 * @param range  Сортируемый диапазон.
 * @param keyOf  Функтор получения ключа; по умолчанию сам элемент.
 */
template <std::ranges::random_access_range Range, typename KeyFunction = IdentityKey>
    requires std::ranges::common_range<Range>
void msdRadixSortStrings(Range&& range, KeyFunction keyOf = KeyFunction{})
{
    msdRadixSortStrings(std::ranges::begin(range), std::ranges::end(range), std::move(keyOf));
}

}  // namespace lab4

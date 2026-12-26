#pragma once

#include <string>
#include <vector>

#include "catalog/Accommodation.hpp"
#include "core/DateRange.hpp"
#include "core/Money.hpp"

namespace travel {

class Tour;

/**
 * @brief Критерии поиска туров, заданные пользователем.
 *
 * Условия нестрогие: незаполненное поле не ограничивает поиск.
 * Метод matches проверяет соответствие тура сразу всем условиям.
 */
class SearchFilter {
public:
    /** Минимальное число ночей, которое имеет смысл искать. */
    static constexpr int MIN_NIGHTS = 1;
    /** Максимальное число ночей в поиске. */
    static constexpr int MAX_NIGHTS = 30;

    SearchFilter();

    /** @brief Ограничивает поиск городом направления. */
    void setCity(const std::string& cityName);

    /** @brief Ограничивает поиск ценой за человека. */
    void setPriceLimit(const Money& priceLimit);

    /** @brief Ограничивает поиск диапазоном ночей, ноль снимает границу. */
    void setNightsRange(int minNights, int maxNights);

    /** @brief Ограничивает поиск звёздностью отеля. */
    void setMinHotelStars(int minStars);

    /** @brief Ограничивает поиск оценкой гостей отеля. */
    void setMinHotelRating(double minRating);

    /** @brief Ограничивает поиск окном дат вылета. */
    void setDepartureWindow(const DateRange& window);

    /**
     * @brief Проверяет, что тур проходит по всем условиям.
     * @param tour Проверяемый тур.
     * @return true, если тур подходит под фильтр.
     */
    bool matches(const Tour& tour) const;

    /** @brief Возвращает описание заданных условий поиска. */
    std::string describe() const;

private:
    std::string cityName_;
    Money priceLimit_;
    bool hasPriceLimit_;
    int minNights_;
    int maxNights_;
    int minHotelStars_;
    double minHotelRating_;
    DateRange departureWindow_;
    bool hasDepartureWindow_;
};

/**
 * @brief Поисковый движок по каталогу туров.
 *
 * Отбирает туры по фильтру и сортирует результаты по цене.
 */
class TourSearchEngine {
public:
    /** Число результатов, возвращаемое поиском по умолчанию. */
    static constexpr int DEFAULT_RESULTS_LIMIT = 10;

    TourSearchEngine();

    /**
     * @brief Ищет туры по критериям фильтра.
     * @param tours Каталог туров агентства.
     * @param filter Условия поиска.
     * @return Подходящие туры, упорядоченные по цене по возрастанию.
     */
    std::vector<Tour*> search(const std::vector<Tour*>& tours, const SearchFilter& filter);

    /** @brief Возвращает самый дешёвый тур каталога или nullptr. */
    Tour* cheapest(const std::vector<Tour*>& tours);

    /** @brief Меняет лимит числа результатов поиска. */
    void setResultsLimit(int resultsLimit);

private:
    int resultsLimit_;
};

}

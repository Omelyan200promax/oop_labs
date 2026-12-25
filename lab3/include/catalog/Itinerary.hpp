#pragma once

#include <string>
#include <vector>

#include "core/Date.hpp"
#include "core/GeoLocation.hpp"

namespace travel {

/**
 * @brief Одна точка маршрута: город, даты пребывания и описание.
 */
class RouteStop {
public:
    RouteStop(const City& city, const Date& arrival, const Date& departure,
              const std::string& description);

    const City& city() const { return city_; }
    const Date& arrival() const { return arrival_; }

    /** @brief Число ночей, проведённых в точке маршрута. */
    int nights() const;

    /** @brief Проверяет, что город остановки совпадает с названным. */
    bool isCityNamed(const std::string& cityName) const;

    /** @brief Возвращает описание остановки с городом и датами. */
    std::string describe() const;

private:
    City city_;
    Date arrival_;
    Date departure_;
    std::string description_;
};

/**
 * @brief Маршрут путешествия: последовательность остановок по датам.
 *
 * Остановки обязаны идти в хронологическом порядке, маршрут проверяет
 * это при добавлении новой точки.
 */
class Itinerary {
public:
    Itinerary(const std::string& title);

    const std::string& title() const { return title_; }

    /**
     * @brief Добавляет остановку в конец маршрута.
     * @param stop Новая остановка.
     * @throw InvalidTourDataException если она начинается раньше
     *        окончания предыдущей.
     */
    void addStop(const RouteStop& stop);

    /** @brief Возвращает общее число ночей по всем остановкам. */
    int totalNights() const;

    int stopCount() const { return static_cast<int>(stops_.size()); }

    /** @brief Проверяет, проходит ли маршрут через названный город. */
    bool includesCity(const std::string& cityName) const;

    /** @brief Возвращает остановку с наибольшим числом ночей. */
    std::string longestStopDescription() const;

    /** @brief Собирает маршрут в текст с нумерацией остановок. */
    std::string describe() const;

private:
    std::string title_;
    std::vector<RouteStop> stops_;
};

}

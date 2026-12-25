#pragma once

#include <string>

#include "core/Date.hpp"

namespace travel {

/**
 * @brief Диапазон дат с началом и концом, начало не позже конца.
 *
 * Используется для периодов проживания, окон вылета и сроков действия
 * страховок и промокодов.
 */
class DateRange {
public:
    /**
     * @brief Создаёт диапазон и проверяет порядок дат.
     * @param from Дата начала, включается в диапазон.
     * @param to Дата конца, включается в диапазон.
     * @throw InvalidDateException если конец раньше начала.
     */
    DateRange(const Date& from, const Date& to);

    const Date& from() const { return from_; }
    const Date& to() const { return to_; }

    /** @brief Проверяет, что дата попадает в диапазон, границы включаются. */
    bool contains(const Date& date) const;

    /** @brief Проверяет пересечение диапазонов, касание границ считается. */
    bool overlaps(const DateRange& other) const;

    /** @brief Возвращает число дней от начала до конца диапазона. */
    int durationDays() const;

    /** @brief Проверяет, что весь диапазон лежит после указанной даты. */
    bool startsAfter(const Date& date) const;

    /** @brief Возвращает диапазон в виде строки ГГГГ-ММ-ДД : ГГГГ-ММ-ДД. */
    std::string toString() const;

private:
    Date from_;
    Date to_;
};

}

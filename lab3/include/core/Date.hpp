#pragma once

#include <string>

namespace travel {

/**
 * @brief Дата григорианского календаря без времени суток.
 *
 * Класс гарантирует корректность даты: конструктор проверяет номер
 * месяца, число дней с учётом високосного года и рабочий диапазон лет.
 * Используется во всех расчётах системы: сроки действия паспортов и
 * страховок, даты вылета, заезда, оплаты и возврата.
 */
class Date {
public:
    /** Минимальный год, который распознаёт система. */
    static constexpr int MIN_ALLOWED_YEAR = 1900;
    /** Максимальный год, который распознаёт система. */
    static constexpr int MAX_ALLOWED_YEAR = 2200;

    /**
     * @brief Создаёт дату и проверяет её корректность.
     * @param year Год.
     * @param month Номер месяца, начиная с единицы.
     * @param day Число месяца.
     * @throw InvalidDateException если дата не существует.
     */
    Date(int year, int month, int day);

    /**
     * @brief Разбирает дату из строки формата ГГГГ-ММ-ДД.
     * @param text Исходная строка.
     * @throw InvalidDateException если формат нарушен или дата не существует.
     */
    static Date fromString(const std::string& text);

    /** @brief Возвращает текущую дату по системным часам. */
    static Date today();

    /** @brief Проверяет, является ли год високосным. */
    static bool isLeapYear(int year);

    /** @brief Возвращает число дней в месяце с учётом високосного года. */
    static int daysInMonth(int year, int month);

    int year() const { return year_; }
    int month() const { return month_; }
    int day() const { return day_; }

    /** @brief Сравнивает даты на равенство. */
    bool operator==(const Date& other) const;

    /** @brief Проверяет, что дата строго раньше другой. */
    bool operator<(const Date& other) const;

    /** @brief Проверяет, что дата наступит раньше другой. */
    bool isBefore(const Date& other) const;

    /** @brief Проверяет, что дата наступит позже другой. */
    bool isAfter(const Date& other) const;

    /** @brief Проверяет попадание даты в диапазон, включительно. */
    bool isBetween(const Date& from, const Date& to) const;

    /**
     * @brief Считает число дней между датами.
     * @param other Вторая дата.
     * @return Абсолютная разница в днях.
     */
    int daysBetween(const Date& other) const;

    /**
     * @brief Возвращает дату, сдвинутую вперёд на несколько дней.
     * @param days Число дней, только неотрицательное.
     */
    Date addDays(int days) const;

    /** @brief Возвращает дату в виде строки ГГГГ-ММ-ДД. */
    std::string toString() const;

private:
    /**
     * @brief Переводит дату в порядковый номер дня.
     *
     * Порядковый номер нужен, чтобы разница дат и сравнения считались
     * простой арифметикой, без циклов по месяцам.
     */
    long dayNumber() const;

    /** @brief Вычисляет номер дня внутри года, от единицы. */
    int dayOfYear() const;

    int year_;
    int month_;
    int day_;
};

}

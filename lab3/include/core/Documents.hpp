#pragma once

#include <string>

#include "core/Date.hpp"

namespace travel {

/**
 * @brief Загранпаспорт туриста с номером, гражданством и сроком действия.
 *
 * По правилам большинства стран паспорт должен действовать ещё минимум
 * полгода после возвращения, поэтому проверка срока встроена в домен.
 */
class Passport {
public:
    /** Запас срока действия паспорта после возвращения, в месяцах. */
    static constexpr int REQUIRED_VALID_MONTHS = 6;
    /** Средняя длина месяца в днях, для перевода месяцев в дни. */
    static constexpr int DAYS_PER_MONTH = 30;

    Passport(const std::string& number, const std::string& holderName,
             const std::string& citizenship, const Date& issueDate, const Date& expiryDate);

    const std::string& number() const { return number_; }
    const std::string& holderName() const { return holderName_; }
    const std::string& citizenship() const { return citizenship_; }

    /** @brief Проверяет, что паспорт действует на указанную дату. */
    bool isValidAt(const Date& date) const;

    /**
     * @brief Считает, на сколько дней хватит паспорта с указанной даты.
     * @param date Дата, от которой считается остаток срока.
     * @return Остаток в днях, отрицательный если паспорт просрочен.
     */
    int daysLeftAt(const Date& date) const;

    /**
     * @brief Проверяет запас срока действия паспорта для поездки.
     *
     * Проверяется правило: паспорт должен действовать минимум
     * REQUIRED_VALID_MONTHS месяцев после возвращения из поездки.
     * @param returnDate Дата возвращения из поездки.
     * @return false, если после возвращения паспорт действует меньше нормы.
     */
    bool isValidForTrip(const Date& returnDate) const;

    /** @brief Возвращает строку с данными паспорта, номер маскируется. */
    std::string describe() const;

private:
    std::string number_;
    std::string holderName_;
    std::string citizenship_;
    Date issueDate_;
    Date expiryDate_;
};

/**
 * @brief Контактные данные: почта и телефон с проверкой формата.
 */
class ContactInfo {
public:
    /** Минимальная длина значимой части адреса почты. */
    static constexpr int MIN_EMAIL_LOCAL_LENGTH = 3;
    /** Минимальное и максимальное число цифр в номере телефона. */
    static constexpr int MIN_PHONE_DIGITS = 10;
    static constexpr int MAX_PHONE_DIGITS = 12;

    ContactInfo(const std::string& email, const std::string& phone);

    const std::string& email() const { return email_; }
    const std::string& phone() const { return phone_; }

    /** @brief Проверяет формат адреса почты: локальная часть, @ и домен с точкой. */
    static bool isValidEmail(const std::string& email);

    /** @brief Проверяет формат телефона: плюс и от 10 до 12 цифр. */
    static bool isValidPhone(const std::string& phone);

    /** @brief Возвращает почту и телефон одной строкой. */
    std::string describe() const;

private:
    std::string email_;
    std::string phone_;
};

/**
 * @brief Почтовый адрес: страна, город, улица, дом, квартира, индекс.
 */
class Address {
public:
    Address(const std::string& country, const std::string& city, const std::string& street,
            const std::string& building, const std::string& apartment,
            const std::string& zipCode);

    const std::string& city() const { return city_; }

    /** @brief Собирает адрес в одну строку для документов. */
    std::string fullAddress() const;

    /** @brief Проверяет, что два адреса указывают на один дом. */
    bool isSameBuilding(const Address& other) const;

    /** @brief Возвращает город и страну адреса. */
    std::string describe() const;

private:
    std::string country_;
    std::string city_;
    std::string street_;
    std::string building_;
    std::string apartment_;
    std::string zipCode_;
};

}

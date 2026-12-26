#pragma once

#include <string>
#include <vector>

#include "core/Date.hpp"
#include "core/Documents.hpp"
#include "core/GeoLocation.hpp"
#include "people/LoyaltyProgram.hpp"
#include "core/Money.hpp"

namespace travel {

/**
 * @brief Базовый класс всех людей в системе: туристов, агентов и гидов.
 *
 * Хранит имя, дату рождения и контакты, считает возраст и роль.
 * Класс абстрактный, экземпляры создают только наследники.
 */
class Person {
public:
    /** Возраст совершеннолетия для туров. */
    static constexpr int MAJORITY_AGE = 18;

    virtual ~Person() = default;

    /**
     * @brief Создаёт запись о человеке.
     * @param firstName Имя.
     * @param lastName Фамилия.
     * @param birthDate Дата рождения.
     * @param contact Контактные данные.
     */
    Person(const std::string& firstName, const std::string& lastName, const Date& birthDate,
           const ContactInfo& contact);

    /** @brief Возвращает имя и фамилию одной строкой. */
    std::string fullName() const;

    /**
     * @brief Считает возраст в полных годах на дату.
     * @param onDate Дата, на которую считается возраст.
     */
    int ageAt(const Date& onDate) const;

    /** @brief Проверяет, что на указанную дату человек совершеннолетний. */
    bool isAdultAt(const Date& onDate) const;

    const ContactInfo& contact() const { return contact_; }

    /** @brief Роль человека в системе, переопределяется наследниками. */
    virtual std::string roleDescription() const = 0;

protected:
    std::string firstName_;
    std::string lastName_;
    Date birthDate_;
    ContactInfo contact_;
};

/**
 * @brief Турист: клиент агентства с паспортом и бонусным счётом.
 */
class Customer final : public Person {
public:
    /** Формат кода клиента, номер подставляется в конец. */
    static const std::string CODE_PREFIX;

    Customer(const std::string& firstName, const std::string& lastName, const Date& birthDate,
             const ContactInfo& contact, const Passport& passport, const Date& registrationDate,
             const std::string& customerCode);

    const Passport& passport() const { return passport_; }
    const LoyaltyAccount& loyalty() const { return loyalty_; }
    const std::string& customerCode() const { return customerCode_; }

    std::string roleDescription() const override;

    /**
     * @brief Проверяет паспорт для поездки с датой возвращения.
     * @param returnDate Дата возвращения, до неё паспорт должен действовать
     *        с запасом.
     */
    bool hasValidPassportForTrip(const Date& returnDate) const;

    /**
     * @brief Проверяет, нужна ли туристу виза в страну.
     * @param destination Страна назначения.
     */
    bool needsVisaFor(const Country& destination) const;

    /**
     * @brief Начисляет бонусы за покупку.
     * @param purchase Сумма покупки.
     */
    int earnLoyaltyFrom(const Money& purchase);

    /**
     * @brief Списывает бонусы со счёта клиента.
     * @param points Сколько баллов списать.
     * @throw InsufficientFundsException если баллов не хватает.
     */
    void redeemLoyaltyPoints(int points);

    /** @brief Возвращает процент скидки по уровню бонусной программы. */
    int loyaltyDiscountPercent() const;

private:
    Passport passport_;
    LoyaltyAccount loyalty_;
    Date registrationDate_;
    std::string customerCode_;
};

/**
 * @brief Агент: менеджер агентства с процентом комиссии и итогами продаж.
 */
class Agent final : public Person {
public:
    /** Минимальный процент комиссии агента. */
    static constexpr int MIN_COMMISSION_PERCENT = 1;
    /** Максимальный процент комиссии агента. */
    static constexpr int MAX_COMMISSION_PERCENT = 15;
    /** Стаж в годах, после которого агент считается опытным. */
    static constexpr int SENIORITY_YEARS = 5;

    Agent(const std::string& firstName, const std::string& lastName, const Date& birthDate,
          const ContactInfo& contact, const std::string& employeeNumber, const Date& hireDate,
          int commissionPercent);

    const std::string& employeeNumber() const { return employeeNumber_; }

    std::string roleDescription() const override;

    /**
     * @brief Регистрирует продажу и повышает счётчик клиентов.
     * @param amount Сумма продажи.
     */
    void registerSale(const Money& amount);

    /** @brief Считает комиссию агента с указанной суммы. */
    Money commissionFor(const Money& amount) const;

    /** @brief Возвращает общий объём продаж агента. */
    const Money& totalSales() const { return totalSales_; }

    /**
     * @brief Считает стаж работы в полных годах.
     * @param onDate Дата, на которую считается стаж.
     */
    int experienceYearsAt(const Date& onDate) const;

    /** @brief Проверяет, что агент достиг порога опытности. */
    bool isSeniorAt(const Date& onDate) const;

private:
    std::string employeeNumber_;
    Date hireDate_;
    int commissionPercent_;
    Money totalSales_;
    int servedCustomersCount_;
};

/**
 * @brief Гид: проводит экскурсии, владеет языками, имеет календарь занятости.
 */
class Guide final : public Person {
public:
    /** Минимальная длительность рабочей смены гида, в часах. */
    static constexpr int MIN_WORK_DAY_HOURS = 4;

    Guide(const std::string& firstName, const std::string& lastName, const Date& birthDate,
          const ContactInfo& contact, const std::vector<std::string>& languages,
          int experienceYears, const Money& dailyRate);

    const std::vector<std::string>& languages() const { return languages_; }

    std::string roleDescription() const override;

    /** @brief Проверяет, ведёт ли гид экскурсии на указанном языке. */
    bool speaksLanguage(const std::string& language) const;

    /** @brief Проверяет, свободен ли гид в указанную дату. */
    bool isAvailableOn(const Date& date) const;

    /**
     * @brief Ставит экскурсию в календарь гида.
     * @param excursionTitle Название экскурсии для журнала.
     * @param date Дата проведения.
     * @return true, если дата была свободна и экскурсия записана.
     */
    bool assignExcursion(const std::string& excursionTitle, const Date& date);

    /** @brief Считает оплату гида за указанное число рабочих дней. */
    Money paymentForDays(int workDays) const;

    /** @brief Возвращает список занятых дат строкой. */
    std::string busyDatesText() const;

private:
    std::vector<std::string> languages_;
    int experienceYears_;
    Money dailyRate_;
    std::vector<Date> busyDates_;
    std::vector<std::string> assignedExcursionTitles_;
};

}

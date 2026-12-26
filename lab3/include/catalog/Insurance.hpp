#pragma once

#include <string>

#include "core/Date.hpp"
#include "core/Money.hpp"

namespace travel {

class InsurancePolicy;

/**
 * @brief Страховой тариф: покрытие, цена за день и риски.
 */
class Insurance {
public:
    /** Возраст, до которого действует детский коэффициент цены. */
    static constexpr int CHILD_AGE_LIMIT = 12;
    /** Возраст, с которого действует коэффициент для пожилых. */
    static constexpr int SENIOR_AGE_LIMIT = 65;
    /** Коэффициенты цены по возрасту. */
    static constexpr double CHILD_PRICE_FACTOR = 0.8;
    static constexpr double SENIOR_PRICE_FACTOR = 1.5;
    /** Минимальное число дней страховки. */
    static constexpr int MIN_INSURED_DAYS = 1;

    Insurance(const std::string& provider, const Money& coverageAmount,
              const Money& pricePerDayPerPerson, bool coversMedical, bool coversBaggage,
              bool coversTripCancellation);

    const std::string& provider() const { return provider_; }
    const Money& coverageAmount() const { return coverageAmount_; }

    /**
     * @brief Считает цену полиса на группу.
     * @param persons Число застрахованных.
     * @param days Число дней покрытия.
     * @param ageYears Возраст старшего туриста в группе.
     */
    Money estimatePrice(int persons, int days, int ageYears) const;

    /** @brief Проверяет, покрывает ли тариф все перечисленные риски. */
    bool covers(bool medical, bool baggage, bool tripCancellation) const;

    /** @brief Возвращает список покрываемых рисков строкой. */
    std::string coverageDescription() const;

    /**
     * @brief Оформляет полис на туриста по тарифу.
     * @param holderName Имя застрахованного.
     * @param validFrom Дата начала действия.
     * @param days Число дней действия полиса.
     * @param ageYears Возраст застрахованного.
     * @param policyNumber Номер полиса, назначает агентство.
     */
    InsurancePolicy issuePolicy(const std::string& holderName, const Date& validFrom, int days,
                                int ageYears, const std::string& policyNumber) const;

    /** @brief Возвращает описание тарифа с покрытием и ценой. */
    std::string describe() const;

private:
    std::string provider_;
    Money coverageAmount_;
    Money pricePerDayPerPerson_;
    bool coversMedical_;
    bool coversBaggage_;
    bool coversTripCancellation_;
};

/**
 * @brief Страховой полис, оформленный конкретному туристу.
 */
class InsurancePolicy {
public:
    InsurancePolicy(const std::string& number, const Insurance& insurance,
                    const std::string& holderName, const Date& validFrom, const Date& validUntil,
                    const Money& pricePaid);

    const std::string& number() const { return number_; }
    const std::string& holderName() const { return holderName_; }
    const Money& pricePaid() const { return pricePaid_; }

    /** @brief Проверяет, действует ли полис на указанную дату. */
    bool isActiveAt(const Date& date) const;

    /** @brief Возвращает число дней действия полиса от указанной даты. */
    int daysLeftAt(const Date& date) const;

    /** @brief Досрочно прекращает действие полиса. */
    void terminate(const Date& date);

    /** @brief Возвращает описание полиса со сроками и ценой. */
    std::string describe() const;

private:
    std::string number_;
    Insurance insurance_;
    std::string holderName_;
    Date validFrom_;
    Date validUntil_;
    Money pricePaid_;
};

}

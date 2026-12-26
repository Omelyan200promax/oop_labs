#pragma once

#include <string>

#include "core/Date.hpp"
#include "core/Money.hpp"

namespace travel {

class Tour;
class Customer;

/**
 * @brief Промокод со скидкой, сроком действия и лимитом использований.
 */
class PromoCode {
public:
    /** Минимальный и максимальный процент скидки по промокоду. */
    static constexpr int MIN_DISCOUNT_PERCENT = 1;
    static constexpr int MAX_DISCOUNT_PERCENT = 50;

    PromoCode(const std::string& code, int discountPercent, const Date& validFrom,
              const Date& validUntil, int maxUses);

    const std::string& code() const { return code_; }
    int discountPercent() const { return discountPercent_; }

    /** @brief Проверяет, что промокод действует на указанную дату. */
    bool isValidAt(const Date& date) const;

    /** @brief Возвращает оставшееся число активаций. */
    int remainingUses() const;

    /**
     * @brief Активирует промокод на дату, списывая одно использование.
     * @param date Дата активации.
     * @throw InvalidPromoCodeException если срок вышел или лимит исчерпан.
     */
    void apply(const Date& date);

    /** @brief Возвращает описание промокода с условиями. */
    std::string describe() const;

private:
    std::string code_;
    int discountPercent_;
    Date validFrom_;
    Date validUntil_;
    int maxUses_;
    int timesUsed_;
};

/**
 * @brief Сезонные коэффициенты цены по месяцам вылета.
 */
class SeasonPricing {
public:
    /** Месяцев в году, размер таблицы коэффициентов. */
    static constexpr int MONTHS_PER_YEAR = 12;
    /** Минимальный допустимый коэффициент сезона. */
    static constexpr double MIN_MULTIPLIER = 0.5;

    SeasonPricing();

    /**
     * @brief Возвращает коэффициент цены для месяца вылета.
     * @param month Номер месяца от единицы.
     */
    double multiplierFor(int month) const;

    /** @brief Задаёт коэффициент для месяца, высокий сезон дорожает. */
    void setMultiplier(int month, double multiplier);

    /** @brief Возвращает номер самого дорогого месяца года. */
    int highestSeasonMonth() const;

    /** @brief Собирает таблицу сезонов в текст, удобный для печати. */
    std::string describe() const;

private:
    double multipliers_[MONTHS_PER_YEAR];
};

/**
 * @brief Калькулятор цены тура: сезон, дети, группа и промокод.
 */
class PriceCalculator {
public:
    /** Размер группы, с которого действует групповая скидка. */
    static constexpr int GROUP_DISCOUNT_THRESHOLD = 4;
    /** Процент групповой скидки. */
    static constexpr double GROUP_DISCOUNT_PERCENT = 5.0;
    /** Процент скидки детям до совершеннолетия. */
    static constexpr double CHILD_DISCOUNT_PERCENT = 30.0;

    explicit PriceCalculator(const SeasonPricing& seasonPricing);

    /**
     * @brief Считает базовую цену тура на группу с детьми и сезоном.
     * @param tour Тур с базовой ценой за человека и датой вылета.
     * @param adults Число взрослых туристов.
     * @param children Число детей.
     * @throw InvalidTourDataException если тур недоступен.
     */
    Money tourPrice(const Tour& tour, int adults, int children) const;

    /** @brief Применяет скидку уровня бонусной программы клиента. */
    Money applyLoyaltyDiscount(const Money& price, const Customer& customer) const;

    /**
     * @brief Применяет скидку промокода к цене.
     * @param price Исходная цена.
     * @param promo Активируемый промокод.
     * @param activationDate Дата активации.
     */
    Money applyPromoDiscount(const Money& price, PromoCode& promo,
                             const Date& activationDate) const;

private:
    /** @brief Считает цену для одного взрослого с сезонным коэффициентом. */
    Money adultPriceFor(const Tour& tour) const;

    const SeasonPricing& seasonPricing_;
};

}

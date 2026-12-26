#pragma once

#include <string>

#include "core/Money.hpp"

namespace travel {

/**
 * @brief Бонусный счёт клиента в программе лояльности.
 *
 * Баллы начисляются за покупки и списываются на скидки. Уровень счёта
 * растёт вместе с накопленными баллами и повышает скидку клиента.
 */
class LoyaltyAccount {
public:
    /** Баллы за каждые сто основных единиц валюты (BYN). */
    static constexpr int POINTS_PER_HUNDRED_MAJOR = 5;
    /** Число основных единиц валюты, за которое начисляется пачка баллов. */
    static constexpr int MAJOR_UNITS_PER_HUNDRED = 100;
    /** Пороги уровней по суммарно накопленным баллам. */
    static constexpr int SILVER_THRESHOLD = 1000;
    static constexpr int GOLD_THRESHOLD = 5000;
    static constexpr int PLATINUM_THRESHOLD = 15000;
    /** Скидки уровней, в процентах. */
    static constexpr int SILVER_DISCOUNT_PERCENT = 3;
    static constexpr int GOLD_DISCOUNT_PERCENT = 5;
    static constexpr int PLATINUM_DISCOUNT_PERCENT = 7;
    /** Число действующих уровней программы. */
    static constexpr int TIER_COUNT = 4;

    LoyaltyAccount();

    int points() const { return points_; }
    int totalEarned() const { return totalEarned_; }

    /**
     * @brief Начисляет баллы за покупку на заданную сумму.
     * @param purchase Сумма покупки, ожидается в основных единицах валюты каталога.
     * @return Начисленное количество баллов.
     */
    int earnFrom(const Money& purchase);

    /**
     * @brief Списывает баллы со счёта.
     * @param amount Сколько баллов списать.
     * @throw InsufficientFundsException если баллов не хватает.
     */
    void redeem(int amount);

    /** @brief Возвращает название текущего уровня программы. */
    std::string tierName() const;

    /** @brief Возвращает процент скидки текущего уровня. */
    int discountPercent() const;

    /** @brief Возвращает, сколько баллов осталось до следующего уровня. */
    int pointsToNextTier() const;

private:
    /** @brief Пересчитывает уровень по суммарно накопленным баллам. */
    void updateTier();

    int points_;
    int totalEarned_;
    int tierLevel_;
};

}

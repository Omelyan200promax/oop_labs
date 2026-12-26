#pragma once

#include <string>

#include "core/Date.hpp"
#include "core/Money.hpp"

namespace travel {

/**
 * @brief Правила отмены тура: штраф растёт по мере приближения даты выезда.
 *
 * Пока до выезда остаётся больше freeCancellationDays дней, отмена
 * бесплатная. Дальше за каждые сутки до выезда штраф увеличивается
 * на penaltyPerDayPercent, но не выше максимума.
 */
class CancellationPolicy {
public:
    /** Значения по умолчанию для обычных туров. */
    static constexpr int DEFAULT_FREE_DAYS = 14;
    static constexpr int DEFAULT_PENALTY_PER_DAY = 5;
    static constexpr int DEFAULT_MIN_PENALTY_PERCENT = 10;
    static constexpr int DEFAULT_MAX_PENALTY_PERCENT = 90;

    /** @brief Создаёт политику со стандартными порогами. */
    CancellationPolicy();

    /**
     * @brief Создаёт политику с индивидуальными порогами.
     * @param freeCancellationDays Число дней до выезда, когда отмена бесплатна.
     * @param penaltyPerDayPercent Рост штрафа за каждые сутки.
     * @param minPenaltyPercent Минимальный штраф после потери бесплатного окна.
     * @param maxPenaltyPercent Максимальный штраф.
     */
    CancellationPolicy(int freeCancellationDays, int penaltyPerDayPercent, int minPenaltyPercent,
                       int maxPenaltyPercent);

    /**
     * @brief Считает штраф за отмену на дату.
     * @param cancellationDate Дата отмены.
     * @param tourStartDate Дата начала тура.
     * @return Процент штрафа от цены.
     */
    int penaltyPercentFor(const Date& cancellationDate, const Date& tourStartDate) const;

    /** @brief Проверяет, что отмена пока бесплатная. */
    bool canFreeCancel(const Date& cancellationDate, const Date& tourStartDate) const;

    /**
     * @brief Считает, сколько денег вернётся при отмене.
     * @param paidAmount Внесённая к моменту отмены сумма.
     * @param cancellationDate Дата отмены.
     * @param tourStartDate Дата начала тура.
     */
    Money refundAmountFor(const Money& paidAmount, const Date& cancellationDate,
                          const Date& tourStartDate) const;

    /** @brief Возвращает описание правил отмены. */
    std::string describe() const;

private:
    int freeCancellationDays_;
    int penaltyPerDayPercent_;
    int minPenaltyPercent_;
    int maxPenaltyPercent_;
};

}

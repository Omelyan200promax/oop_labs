#include "finance/CancellationPolicy.hpp"

#include <algorithm>
#include <sstream>

namespace travel {

CancellationPolicy::CancellationPolicy()
    : freeCancellationDays_(DEFAULT_FREE_DAYS),
      penaltyPerDayPercent_(DEFAULT_PENALTY_PER_DAY),
      minPenaltyPercent_(DEFAULT_MIN_PENALTY_PERCENT),
      maxPenaltyPercent_(DEFAULT_MAX_PENALTY_PERCENT) {
}

CancellationPolicy::CancellationPolicy(int freeCancellationDays, int penaltyPerDayPercent,
                                       int minPenaltyPercent, int maxPenaltyPercent)
    : freeCancellationDays_(freeCancellationDays),
      penaltyPerDayPercent_(penaltyPerDayPercent),
      minPenaltyPercent_(minPenaltyPercent),
      maxPenaltyPercent_(maxPenaltyPercent) {
}

int CancellationPolicy::penaltyPercentFor(const Date& cancellationDate,
                                          const Date& tourStartDate) const {
    const int daysBeforeStart = cancellationDate.daysBetween(tourStartDate);
    if (canFreeCancel(cancellationDate, tourStartDate)) {
        return 0;
    }
    // Если выезд уже прошёл или наступает сегодня, действует максимум
    if (daysBeforeStart <= 0) {
        return maxPenaltyPercent_;
    }
    const int daysIntoPenaltyZone = freeCancellationDays_ - daysBeforeStart;
    const int penalty = minPenaltyPercent_ + daysIntoPenaltyZone * penaltyPerDayPercent_;
    return std::min(penalty, maxPenaltyPercent_);
}

bool CancellationPolicy::canFreeCancel(const Date& cancellationDate,
                                       const Date& tourStartDate) const {
    const int daysBeforeStart = cancellationDate.daysBetween(tourStartDate);
    return daysBeforeStart >= freeCancellationDays_;
}

Money CancellationPolicy::refundAmountFor(const Money& paidAmount, const Date& cancellationDate,
                                          const Date& tourStartDate) const {
    // Туристу возвращается всё, что он заплатил, за вычетом штрафа
    const int penaltyPercent = penaltyPercentFor(cancellationDate, tourStartDate);
    return paidAmount.withDiscountPercent(penaltyPercent);
}

std::string CancellationPolicy::describe() const {
    std::ostringstream stream;
    stream << "Отмена бесплатно не позднее чем за " << freeCancellationDays_
           << " дн. до выезда, далее штраф от " << minPenaltyPercent_ << "% до "
           << maxPenaltyPercent_ << "% (по " << penaltyPerDayPercent_ << "% за сутки)";
    return stream.str();
}

}

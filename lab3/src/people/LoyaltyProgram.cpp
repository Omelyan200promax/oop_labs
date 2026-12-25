#include "people/LoyaltyProgram.hpp"

#include "core/Exceptions.hpp"

namespace travel {

LoyaltyAccount::LoyaltyAccount() : points_(0), totalEarned_(0), tierLevel_(0) {
}

int LoyaltyAccount::earnFrom(const Money& purchase) {
    // Баллы начисляются за каждые полные сто основных единиц валюты
    const long long majorUnits = purchase.minorUnits() / Money::MINOR_PER_MAJOR;
    const int earned =
        static_cast<int>(majorUnits / MAJOR_UNITS_PER_HUNDRED * POINTS_PER_HUNDRED_MAJOR);
    points_ += earned;
    totalEarned_ += earned;
    updateTier();
    return earned;
}

void LoyaltyAccount::redeem(int amount) {
    if (amount > points_) {
        throw InsufficientFundsException("на счету " + std::to_string(points_) +
                                         " баллов, требуется " + std::to_string(amount));
    }
    points_ -= amount;
}

std::string LoyaltyAccount::tierName() const {
    switch (tierLevel_) {
        case 0:
            return "Базовый";
        case 1:
            return "Серебряный";
        case 2:
            return "Золотой";
        default:
            return "Платиновый";
    }
}

int LoyaltyAccount::discountPercent() const {
    switch (tierLevel_) {
        case 1:
            return SILVER_DISCOUNT_PERCENT;
        case 2:
            return GOLD_DISCOUNT_PERCENT;
        case 3:
            return PLATINUM_DISCOUNT_PERCENT;
        default:
            return 0;
    }
}

int LoyaltyAccount::pointsToNextTier() const {
    // Уровень зависит от суммы всех когда либо начисленных баллов
    switch (tierLevel_) {
        case 0:
            return SILVER_THRESHOLD - totalEarned_;
        case 1:
            return GOLD_THRESHOLD - totalEarned_;
        case 2:
            return PLATINUM_THRESHOLD - totalEarned_;
        default:
            return 0;
    }
}

void LoyaltyAccount::updateTier() {
    tierLevel_ = 0;
    if (totalEarned_ >= SILVER_THRESHOLD) {
        tierLevel_ = 1;
    }
    if (totalEarned_ >= GOLD_THRESHOLD) {
        tierLevel_ = 2;
    }
    if (totalEarned_ >= PLATINUM_THRESHOLD) {
        tierLevel_ = 3;
    }
}

}

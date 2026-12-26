#include "finance/Pricing.hpp"

#include <sstream>

#include "core/Exceptions.hpp"
#include "people/Person.hpp"
#include "catalog/Tour.hpp"

namespace travel {

PromoCode::PromoCode(const std::string& code, int discountPercent, const Date& validFrom,
                     const Date& validUntil, int maxUses)
    : code_(code),
      discountPercent_(discountPercent),
      validFrom_(validFrom),
      validUntil_(validUntil),
      maxUses_(maxUses),
      timesUsed_(0) {
    const bool discountOk = discountPercent >= MIN_DISCOUNT_PERCENT &&
                            discountPercent <= MAX_DISCOUNT_PERCENT;
    if (!discountOk) {
        throw InvalidPromoCodeException("скидка должна быть от " +
                                        std::to_string(MIN_DISCOUNT_PERCENT) + "% до " +
                                        std::to_string(MAX_DISCOUNT_PERCENT) + "%");
    }
}

bool PromoCode::isValidAt(const Date& date) const {
    return date.isBetween(validFrom_, validUntil_) && remainingUses() > 0;
}

int PromoCode::remainingUses() const {
    return maxUses_ - timesUsed_;
}

void PromoCode::apply(const Date& date) {
    if (!date.isBetween(validFrom_, validUntil_)) {
        throw InvalidPromoCodeException("промокод " + code_ + " действует c " +
                                         validFrom_.toString() + " по " + validUntil_.toString());
    }
    if (remainingUses() <= 0) {
        throw InvalidPromoCodeException("лимит активаций промокода " + code_ + " исчерпан");
    }
    ++timesUsed_;
}

std::string PromoCode::describe() const {
    std::ostringstream stream;
    stream << code_ << ": -" << discountPercent_ << "%, действует с " << validFrom_.toString()
           << " по " << validUntil_.toString() << ", активаций осталось: " << remainingUses();
    return stream.str();
}

SeasonPricing::SeasonPricing() {
    // Стартовые коэффициенты: зимой и в разгар лета направление дороже,
    // в межсезонье действует понижающий коэффициент
    const double defaultMultipliers[MONTHS_PER_YEAR] = {1.2, 1.1, 0.9, 0.9, 1.0, 1.1,
                                                        1.2, 1.2, 1.0, 0.9, 0.9, 1.2};
    for (int month = 0; month < MONTHS_PER_YEAR; ++month) {
        multipliers_[month] = defaultMultipliers[month];
    }
}

double SeasonPricing::multiplierFor(int month) const {
    const bool monthOk = month >= 1 && month <= MONTHS_PER_YEAR;
    if (!monthOk) {
        throw InvalidTourDataException("номер месяца должен быть от 1 до 12");
    }
    return multipliers_[month - 1];
}

void SeasonPricing::setMultiplier(int month, double multiplier) {
    const bool monthOk = month >= 1 && month <= MONTHS_PER_YEAR;
    if (!monthOk) {
        throw InvalidTourDataException("номер месяца должен быть от 1 до 12");
    }
    multipliers_[month - 1] = multiplier < MIN_MULTIPLIER ? MIN_MULTIPLIER : multiplier;
}

int SeasonPricing::highestSeasonMonth() const {
    int bestMonth = 1;
    for (int month = 1; month <= MONTHS_PER_YEAR; ++month) {
        if (multipliers_[month - 1] > multipliers_[bestMonth - 1]) {
            bestMonth = month;
        }
    }
    return bestMonth;
}

std::string SeasonPricing::describe() const {
    std::ostringstream stream;
    stream << "Сезонные коэффициенты по месяцам: ";
    for (int month = 1; month <= MONTHS_PER_YEAR; ++month) {
        if (month > 1) {
            stream << ", ";
        }
        stream << month << ":" << multipliers_[month - 1];
    }
    return stream.str();
}

PriceCalculator::PriceCalculator(const SeasonPricing& seasonPricing)
    : seasonPricing_(seasonPricing) {
}

Money PriceCalculator::tourPrice(const Tour& tour, int adults, int children) const {
    const int personCount = adults + children;
    if (adults < 1 || personCount > tour.freeSeats()) {
        throw InvalidTourDataException("в туре не хватает мест на группу");
    }
    // Взрослые идут по полной сезонной цене, дети со скидкой
    const Money adultPrice = adultPriceFor(tour);
    const Money childPrice = adultPrice.withDiscountPercent(CHILD_DISCOUNT_PERCENT);
    Money total = adultPrice.multipliedBy(adults).add(childPrice.multipliedBy(children));
    if (personCount >= GROUP_DISCOUNT_THRESHOLD) {
        total = total.withDiscountPercent(GROUP_DISCOUNT_PERCENT);
    }
    return total;
}

Money PriceCalculator::applyLoyaltyDiscount(const Money& price, const Customer& customer) const {
    return price.withDiscountPercent(customer.loyaltyDiscountPercent());
}

Money PriceCalculator::applyPromoDiscount(const Money& price, PromoCode& promo,
                                           const Date& activationDate) const {
    // Активация списывает использование, поэтому промокод передаётся
    // по ссылке и остаётся изменённым после расчёта
    promo.apply(activationDate);
    return price.withDiscountPercent(promo.discountPercent());
}

Money PriceCalculator::adultPriceFor(const Tour& tour) const {
    const double seasonMultiplier = seasonPricing_.multiplierFor(tour.departureDate().month());
    return tour.basePricePerPerson().multipliedBy(seasonMultiplier);
}

}

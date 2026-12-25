#include "catalog/Insurance.hpp"

#include <sstream>

#include "core/Exceptions.hpp"

namespace travel {

Insurance::Insurance(const std::string& provider, const Money& coverageAmount,
                     const Money& pricePerDayPerPerson, bool coversMedical, bool coversBaggage,
                     bool coversTripCancellation)
    : provider_(provider),
      coverageAmount_(coverageAmount),
      pricePerDayPerPerson_(pricePerDayPerPerson),
      coversMedical_(coversMedical),
      coversBaggage_(coversBaggage),
      coversTripCancellation_(coversTripCancellation) {
}

Money Insurance::estimatePrice(int persons, int days, int ageYears) const {
    if (days < MIN_INSURED_DAYS) {
        throw InvalidTourDataException("страховка оформляется минимум на " +
                                       std::to_string(MIN_INSURED_DAYS) + " день");
    }
    // Возраст меняет риск, поэтому цена корректируется коэффициентом
    double ageFactor = 1.0;
    if (ageYears <= CHILD_AGE_LIMIT) {
        ageFactor = CHILD_PRICE_FACTOR;
    } else if (ageYears >= SENIOR_AGE_LIMIT) {
        ageFactor = SENIOR_PRICE_FACTOR;
    }
    const Money perPerson = pricePerDayPerPerson_.multipliedBy(days).multipliedBy(ageFactor);
    return perPerson.multipliedBy(persons);
}

bool Insurance::covers(bool medical, bool baggage, bool tripCancellation) const {
    const bool medicalOk = !medical || coversMedical_;
    const bool baggageOk = !baggage || coversBaggage_;
    const bool cancellationOk = !tripCancellation || coversTripCancellation_;
    return medicalOk && baggageOk && cancellationOk;
}

std::string Insurance::coverageDescription() const {
    std::ostringstream stream;
    bool first = true;
    if (coversMedical_) {
        stream << "медицина";
        first = false;
    }
    if (coversBaggage_) {
        stream << (first ? "" : ", ") << "багаж";
        first = false;
    }
    if (coversTripCancellation_) {
        stream << (first ? "" : ", ") << "отмена поездки";
    }
    return stream.str();
}

InsurancePolicy Insurance::issuePolicy(const std::string& holderName, const Date& validFrom,
                                       int days, int ageYears,
                                       const std::string& policyNumber) const {
    // Полис действует с первого дня поездки включительно
    const Date validUntil = validFrom.addDays(days - 1);
    const Money price = estimatePrice(1, days, ageYears);
    return InsurancePolicy(policyNumber, *this, holderName, validFrom, validUntil, price);
}

std::string Insurance::describe() const {
    std::ostringstream stream;
    stream << provider_ << ", покрытие " << coverageAmount_.toString() << ", "
           << pricePerDayPerPerson_.toString() << " в день на человека, риски: "
           << coverageDescription();
    return stream.str();
}

InsurancePolicy::InsurancePolicy(const std::string& number, const Insurance& insurance,
                                 const std::string& holderName, const Date& validFrom,
                                 const Date& validUntil, const Money& pricePaid)
    : number_(number),
      insurance_(insurance),
      holderName_(holderName),
      validFrom_(validFrom),
      validUntil_(validUntil),
      pricePaid_(pricePaid) {
}

bool InsurancePolicy::isActiveAt(const Date& date) const {
    return date.isBetween(validFrom_, validUntil_);
}

int InsurancePolicy::daysLeftAt(const Date& date) const {
    return date.daysBetween(validUntil_);
}

void InsurancePolicy::terminate(const Date& date) {
    validUntil_ = date;
}

std::string InsurancePolicy::describe() const {
    std::ostringstream stream;
    stream << "Полис " << number_ << ", " << insurance_.provider() << ", застрахованный: "
           << holderName_ << ", срок " << validFrom_.toString() << " - " << validUntil_.toString()
           << ", цена: " << pricePaid_.toString();
    return stream.str();
}

}

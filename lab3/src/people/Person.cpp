#include "people/Person.hpp"

#include <sstream>

#include "core/Exceptions.hpp"

namespace travel {

const std::string Customer::CODE_PREFIX = "TU-";

Person::Person(const std::string& firstName, const std::string& lastName, const Date& birthDate,
               const ContactInfo& contact)
    : firstName_(firstName), lastName_(lastName), birthDate_(birthDate), contact_(contact) {
}

std::string Person::fullName() const {
    return firstName_ + " " + lastName_;
}

int Person::ageAt(const Date& onDate) const {
    // Возраст в полных годах: день рождения в этом году ещё мог не наступить
    int age = onDate.year() - birthDate_.year();
    const bool birthdayNotYet =
        onDate.month() < birthDate_.month() ||
        (onDate.month() == birthDate_.month() && onDate.day() < birthDate_.day());
    if (birthdayNotYet) {
        --age;
    }
    return age;
}

bool Person::isAdultAt(const Date& onDate) const {
    return ageAt(onDate) >= MAJORITY_AGE;
}

Customer::Customer(const std::string& firstName, const std::string& lastName,
                   const Date& birthDate, const ContactInfo& contact, const Passport& passport,
                   const Date& registrationDate, const std::string& customerCode)
    : Person(firstName, lastName, birthDate, contact),
      passport_(passport),
      loyalty_(),
      registrationDate_(registrationDate),
      customerCode_(customerCode) {
}

std::string Customer::roleDescription() const {
    return "Турист " + fullName() + ", код " + customerCode_;
}

bool Customer::hasValidPassportForTrip(const Date& returnDate) const {
    return passport_.isValidForTrip(returnDate);
}

bool Customer::needsVisaFor(const Country& destination) const {
    return destination.requiresVisaFor(passport_.citizenship());
}

int Customer::earnLoyaltyFrom(const Money& purchase) {
    return loyalty_.earnFrom(purchase);
}

void Customer::redeemLoyaltyPoints(int points) {
    loyalty_.redeem(points);
}

int Customer::loyaltyDiscountPercent() const {
    return loyalty_.discountPercent();
}

Agent::Agent(const std::string& firstName, const std::string& lastName, const Date& birthDate,
             const ContactInfo& contact, const std::string& employeeNumber, const Date& hireDate,
             int commissionPercent)
    : Person(firstName, lastName, birthDate, contact),
      employeeNumber_(employeeNumber),
      hireDate_(hireDate),
      commissionPercent_(commissionPercent),
      totalSales_(0, "BYN"),
      servedCustomersCount_(0) {
    const bool commissionOk = commissionPercent >= MIN_COMMISSION_PERCENT &&
                              commissionPercent <= MAX_COMMISSION_PERCENT;
    if (!commissionOk) {
        throw InvalidCustomerDataException("процент комиссии должен быть от " +
                                           std::to_string(MIN_COMMISSION_PERCENT) + " до " +
                                           std::to_string(MAX_COMMISSION_PERCENT));
    }
}

std::string Agent::roleDescription() const {
    return "Агент " + fullName() + ", табельный номер " + employeeNumber_;
}

void Agent::registerSale(const Money& amount) {
    // Валюту продаж задаёт первая сделка, поэтому агент может работать
    // с каталогом в любой валюте
    if (totalSales_.isZero() && totalSales_.currencyCode() != amount.currencyCode()) {
        totalSales_ = Money(0, amount.currencyCode());
    }
    totalSales_ = totalSales_.add(amount);
    ++servedCustomersCount_;
}

Money Agent::commissionFor(const Money& amount) const {
    return amount.percentageOf(commissionPercent_);
}

int Agent::experienceYearsAt(const Date& onDate) const {
    int years = onDate.year() - hireDate_.year();
    if (onDate.month() < hireDate_.month()) {
        --years;
    }
    return years;
}

bool Agent::isSeniorAt(const Date& onDate) const {
    return experienceYearsAt(onDate) >= SENIORITY_YEARS;
}

Guide::Guide(const std::string& firstName, const std::string& lastName, const Date& birthDate,
             const ContactInfo& contact, const std::vector<std::string>& languages,
             int experienceYears, const Money& dailyRate)
    : Person(firstName, lastName, birthDate, contact),
      languages_(languages),
      experienceYears_(experienceYears),
      dailyRate_(dailyRate) {
}

std::string Guide::roleDescription() const {
    std::ostringstream stream;
    stream << "Гид " << fullName() << ", стаж " << experienceYears_ << " г.";
    return stream.str();
}

bool Guide::speaksLanguage(const std::string& language) const {
    for (const std::string& known : languages_) {
        if (known == language) {
            return true;
        }
    }
    return false;
}

bool Guide::isAvailableOn(const Date& date) const {
    for (const Date& busy : busyDates_) {
        if (busy == date) {
            return false;
        }
    }
    return true;
}

bool Guide::assignExcursion(const std::string& excursionTitle, const Date& date) {
    if (!isAvailableOn(date)) {
        return false;
    }
    busyDates_.push_back(date);
    assignedExcursionTitles_.push_back(excursionTitle);
    return true;
}

Money Guide::paymentForDays(int workDays) const {
    return dailyRate_.multipliedBy(workDays);
}

std::string Guide::busyDatesText() const {
    std::ostringstream stream;
    for (size_t index = 0; index < busyDates_.size(); ++index) {
        if (index > 0) {
            stream << ", ";
        }
        stream << busyDates_[index].toString() << " (" << assignedExcursionTitles_[index] << ")";
    }
    return stream.str();
}

}

#include "core/Documents.hpp"

#include <cctype>
#include <sstream>

namespace travel {

Passport::Passport(const std::string& number, const std::string& holderName,
                   const std::string& citizenship, const Date& issueDate, const Date& expiryDate)
    : number_(number),
      holderName_(holderName),
      citizenship_(citizenship),
      issueDate_(issueDate),
      expiryDate_(expiryDate) {
}

bool Passport::isValidAt(const Date& date) const {
    return !date.isAfter(expiryDate_);
}

int Passport::daysLeftAt(const Date& date) const {
    return date.daysBetween(expiryDate_);
}

bool Passport::isValidForTrip(const Date& returnDate) const {
    if (!isValidAt(returnDate)) {
        return false;
    }
    // После возвращения паспорт должен действовать ещё минимум полгода
    const int requiredDays = REQUIRED_VALID_MONTHS * DAYS_PER_MONTH;
    return returnDate.daysBetween(expiryDate_) >= requiredDays;
}

std::string Passport::describe() const {
    // В открытых данных показываем только первые символы номера
    const size_t visibleDigits = 4;
    std::string maskedNumber = number_.substr(0, visibleDigits);
    maskedNumber += "****";
    std::ostringstream stream;
    stream << "Паспорт " << maskedNumber << ", " << holderName_ << ", " << citizenship_
           << ", действует до " << expiryDate_.toString();
    return stream.str();
}

ContactInfo::ContactInfo(const std::string& email, const std::string& phone)
    : email_(email), phone_(phone) {
}

bool ContactInfo::isValidEmail(const std::string& email) {
    const size_t atPosition = email.find('@');
    if (atPosition == std::string::npos || atPosition < static_cast<size_t>(MIN_EMAIL_LOCAL_LENGTH)) {
        return false;
    }
    const std::string domain = email.substr(atPosition + 1);
    const size_t dotPosition = domain.find('.');
    if (dotPosition == std::string::npos || dotPosition == 0 ||
        dotPosition == domain.length() - 1) {
        return false;
    }
    return email.find(' ') == std::string::npos;
}

bool ContactInfo::isValidPhone(const std::string& phone) {
    if (phone.empty() || phone[0] != '+') {
        return false;
    }
    int digitCount = 0;
    for (const char symbol : phone) {
        if (std::isdigit(static_cast<unsigned char>(symbol))) {
            ++digitCount;
        } else if (symbol != '+' && symbol != '-' && symbol != ' ') {
            return false;
        }
    }
    return digitCount >= MIN_PHONE_DIGITS && digitCount <= MAX_PHONE_DIGITS;
}

std::string ContactInfo::describe() const {
    return email_ + ", " + phone_;
}

Address::Address(const std::string& country, const std::string& city, const std::string& street,
                 const std::string& building, const std::string& apartment,
                 const std::string& zipCode)
    : country_(country),
      city_(city),
      street_(street),
      building_(building),
      apartment_(apartment),
      zipCode_(zipCode) {
}

std::string Address::fullAddress() const {
    std::ostringstream stream;
    stream << zipCode_ << ", " << country_ << ", г. " << city_ << ", " << street_ << ", д. "
           << building_;
    if (!apartment_.empty()) {
        stream << ", кв. " << apartment_;
    }
    return stream.str();
}

bool Address::isSameBuilding(const Address& other) const {
    return country_ == other.country_ && city_ == other.city_ && street_ == other.street_ &&
           building_ == other.building_;
}

std::string Address::describe() const {
    return "г. " + city_ + ", " + street_ + ", д. " + building_;
}

}

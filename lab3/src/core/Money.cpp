#include "core/Money.hpp"

#include <cmath>
#include <sstream>

namespace travel {

namespace {

// Группа разрядов, на которую ставится пробел в выводе суммы
constexpr int DIGITS_PER_GROUP = 3;

// Число минорных единиц, отображаемых после запятой
constexpr int MINOR_FRACTION_DIGITS = 2;

}

Money::Money(long long minorUnits, const std::string& currencyCode)
    : minorUnits_(minorUnits), currencyCode_(currencyCode) {
    const bool codeLengthOk = currencyCode_.length() == CURRENCY_CODE_LENGTH;
    const bool lettersOnly = currencyCode_.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ") ==
                             std::string::npos;
    if (!codeLengthOk || !lettersOnly) {
        throw CurrencyConversionException("неверный код валюты \"" + currencyCode + "\"");
    }
}

Money Money::fromMajor(long long majorUnits, const std::string& currencyCode) {
    return Money(majorUnits * MINOR_PER_MAJOR, currencyCode);
}

Money Money::add(const Money& other) const {
    ensureSameCurrency(other);
    return Money(minorUnits_ + other.minorUnits_, currencyCode_);
}

Money Money::subtract(const Money& other) const {
    ensureSameCurrency(other);
    return Money(minorUnits_ - other.minorUnits_, currencyCode_);
}

bool Money::isNegative() const {
    return minorUnits_ < 0;
}

bool Money::isZero() const {
    return minorUnits_ == 0;
}

bool Money::operator==(const Money& other) const {
    return minorUnits_ == other.minorUnits_ && currencyCode_ == other.currencyCode_;
}

bool Money::operator<(const Money& other) const {
    ensureSameCurrency(other);
    return minorUnits_ < other.minorUnits_;
}

Money Money::multipliedBy(int factor) const {
    return Money(minorUnits_ * factor, currencyCode_);
}

Money Money::multipliedBy(double factor) const {
    return Money(static_cast<long long>(std::llround(minorUnits_ * factor)), currencyCode_);
}

Money Money::percentageOf(double percent) const {
    return Money(static_cast<long long>(std::llround(minorUnits_ * percent / 100.0)),
                 currencyCode_);
}

Money Money::withDiscountPercent(double percent) const {
    const Money discount = percentageOf(percent);
    return subtract(discount);
}

std::string Money::toString() const {
    const bool negative = minorUnits_ < 0;
    long long absolute = negative ? -minorUnits_ : minorUnits_;
    const long long major = absolute / MINOR_PER_MAJOR;
    const long long minor = absolute % MINOR_PER_MAJOR;

    std::string majorText = std::to_string(major);
    // Вставляем пробелы между группами разрядов справа налево
    for (int position = static_cast<int>(majorText.length()) - DIGITS_PER_GROUP;
         position > 0; position -= DIGITS_PER_GROUP) {
        majorText.insert(static_cast<size_t>(position), " ");
    }

    std::ostringstream stream;
    if (negative) {
        stream << "-";
    }
    stream << majorText << ".";
    if (minor < 10) {
        stream << "0";
    }
    stream << minor << " " << currencyCode_;
    return stream.str();
}

void Money::ensureSameCurrency(const Money& other) const {
    if (currencyCode_ != other.currencyCode_) {
        throw CurrencyConversionException("операция над разными валютами: " + currencyCode_ +
                                          " и " + other.currencyCode_);
    }
}

CurrencyConverter::CurrencyConverter()
    : commissionPercent_(DEFAULT_COMMISSION_PERCENT) {
    // Стартовый набор курсов: сколько белорусских рублей в одной единице валюты.
    // BYN — база конвертера, RUB и курсы зарубежных валют нужны для справки.
    ratesToByn_["BYN"] = 1.0;
    ratesToByn_["RUB"] = 0.032;
    ratesToByn_["USD"] = 3.20;
    ratesToByn_["EUR"] = 3.50;
    ratesToByn_["TRY"] = 0.085;
    ratesToByn_["EGP"] = 0.065;
}

void CurrencyConverter::addRate(const std::string& currencyCode, double bynsPerUnit) {
    ratesToByn_[currencyCode] = bynsPerUnit;
}

bool CurrencyConverter::hasRate(const std::string& currencyCode) const {
    return ratesToByn_.find(currencyCode) != ratesToByn_.end();
}

Money CurrencyConverter::convert(const Money& source, const std::string& targetCode) const {
    const bool sourceKnown = hasRate(source.currencyCode());
    const bool targetKnown = hasRate(targetCode);
    if (!sourceKnown || !targetKnown) {
        throw CurrencyConversionException("нет курса для пары " + source.currencyCode() + " -> " +
                                          targetCode);
    }
    if (source.currencyCode() == targetCode) {
        return source;
    }
    const double sourceRate = ratesToByn_.at(source.currencyCode());
    const double targetRate = ratesToByn_.at(targetCode);
    const double converted = static_cast<double>(source.minorUnits()) * sourceRate / targetRate;
    const long long withCommission =
        static_cast<long long>(std::llround(converted * (100.0 - commissionPercent_) / 100.0));
    return Money(withCommission, targetCode);
}

std::string CurrencyConverter::describe() const {
    std::ostringstream stream;
    stream << "Курсы к белорусскому рублю (комиссия " << commissionPercent_ << "%): ";
    for (const auto& rate : ratesToByn_) {
        stream << rate.first << "=" << rate.second << "; ";
    }
    return stream.str();
}

}

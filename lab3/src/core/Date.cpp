#include "core/Date.hpp"

#include <ctime>
#include <stdexcept>

#include "core/Exceptions.hpp"

namespace travel {

namespace {

// Длина корректной строки даты и позиции разделителей в формате ГГГГ-ММ-ДД
constexpr int DATE_TEXT_LENGTH = 10;
constexpr int FIRST_DASH_POSITION = 4;
constexpr int SECOND_DASH_POSITION = 7;
constexpr int DAY_POSITION = 8;
constexpr int MONTH_POSITION = 5;

// Число дней в месяцах невисокосного года, индексы с нуля
const int REGULAR_MONTH_DAYS[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

// Длина корректного года в символах при разборе строки
constexpr int YEAR_TEXT_LENGTH = 4;

// Число дней в обычном году, применяется при подсчёте номера дня
constexpr int DAYS_IN_YEAR = 365;

}

Date::Date(int year, int month, int day)
    : year_(year), month_(month), day_(day) {
    const bool monthValid = month >= 1 && month <= 12;
    if (year < MIN_ALLOWED_YEAR || year > MAX_ALLOWED_YEAR || !monthValid) {
        throw InvalidDateException("год или месяц вне допустимого диапазона");
    }
    if (day < 1 || day > daysInMonth(year, month)) {
        throw InvalidDateException(std::to_string(day) + "." + std::to_string(month) +
                                   "." + std::to_string(year));
    }
}

Date Date::today() {
    const std::time_t rawTime = std::time(nullptr);
    const std::tm localTime = *std::localtime(&rawTime);
    return Date(localTime.tm_year + 1900, localTime.tm_mon + 1, localTime.tm_mday);
}

Date Date::fromString(const std::string& text) {
    const bool lengthOk = text.length() == DATE_TEXT_LENGTH;
    const bool dashesOk = text[FIRST_DASH_POSITION] == '-' && text[SECOND_DASH_POSITION] == '-';
    if (!lengthOk || !dashesOk) {
        throw InvalidDateException("ожидается формат ГГГГ-ММ-ДД, получено \"" + text + "\"");
    }
    try {
        const int year = std::stoi(text.substr(0, YEAR_TEXT_LENGTH));
        const int month = std::stoi(text.substr(MONTH_POSITION, 2));
        const int day = std::stoi(text.substr(DAY_POSITION, 2));
        return Date(year, month, day);
    } catch (const std::invalid_argument&) {
        throw InvalidDateException("в дате найдены нечисловые символы: " + text);
    } catch (const std::out_of_range&) {
        throw InvalidDateException("компоненты даты слишком велики: " + text);
    }
}

bool Date::isLeapYear(int year) {
    // Год високосный, если он кратен четырём, но не кратен сотне,
    // либо кратен четырёмстам
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int Date::daysInMonth(int year, int month) {
    if (month < 1 || month > 12) {
        return 0;
    }
    if (month == 2 && isLeapYear(year)) {
        return REGULAR_MONTH_DAYS[month - 1] + 1;
    }
    return REGULAR_MONTH_DAYS[month - 1];
}

bool Date::operator==(const Date& other) const {
    return year_ == other.year_ && month_ == other.month_ && day_ == other.day_;
}

bool Date::operator<(const Date& other) const {
    return dayNumber() < other.dayNumber();
}

bool Date::isBefore(const Date& other) const {
    return dayNumber() < other.dayNumber();
}

bool Date::isAfter(const Date& other) const {
    return dayNumber() > other.dayNumber();
}

bool Date::isBetween(const Date& from, const Date& to) const {
    return !isBefore(from) && !isAfter(to);
}

int Date::daysBetween(const Date& other) const {
    const long difference = dayNumber() - other.dayNumber();
    return static_cast<int>(difference < 0 ? -difference : difference);
}

Date Date::addDays(int days) const {
    int year = year_;
    int month = month_;
    int day = day_ + days;
    // Прокручиваем день по календарю, пока он не уместится в текущий месяц
    while (day > daysInMonth(year, month)) {
        day -= daysInMonth(year, month);
        ++month;
        if (month > 12) {
            month = 1;
            ++year;
        }
    }
    return Date(year, month, day);
}

std::string Date::toString() const {
    std::string monthText = std::to_string(month_);
    std::string dayText = std::to_string(day_);
    if (monthText.length() < 2) {
        monthText = "0" + monthText;
    }
    if (dayText.length() < 2) {
        dayText = "0" + dayText;
    }
    return std::to_string(year_) + "-" + monthText + "-" + dayText;
}

long Date::dayNumber() const {
    const long fullYears = static_cast<long>(year_) - 1;
    // Високосные сутки набегают раз в четыре года, минус сотые,
    // но плюс четырёхсотые
    const long leapDays = fullYears / 4 - fullYears / 100 + fullYears / 400;
    return fullYears * DAYS_IN_YEAR + leapDays + dayOfYear() - 1;
}

int Date::dayOfYear() const {
    int result = day_;
    for (int monthIndex = 1; monthIndex < month_; ++monthIndex) {
        result += daysInMonth(year_, monthIndex);
    }
    return result;
}

}

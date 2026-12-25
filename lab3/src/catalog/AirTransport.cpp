#include "catalog/AirTransport.hpp"

#include <sstream>

#include "core/Exceptions.hpp"

namespace travel {

namespace {

// Буквы рядов по классам: у эконома шесть кресел в ряд, у бизнеса четыре
const std::string ECONOMY_ROW_LETTERS = "ABCDEF";
const std::string BUSINESS_ROW_LETTERS = "ABCD";

// Позиция первой буквы ряда в строке букв
constexpr size_t FIRST_LETTER_INDEX = 0;

}

Airport::Airport(const std::string& code, const std::string& name, const std::string& cityName,
                 int terminalCount)
    : code_(code), name_(name), cityName_(cityName), terminalCount_(terminalCount) {
}

bool Airport::servesCity(const std::string& cityName) const {
    return cityName_ == cityName;
}

std::string Airport::describe() const {
    std::ostringstream stream;
    stream << code_ << " (" << name_ << ", г. " << cityName_ << ", терминалов: " << terminalCount_
           << ")";
    return stream.str();
}

Airline::Airline(const std::string& name, const std::string& code, double onTimePercent,
                 int aircraftCount)
    : name_(name), code_(code), onTimePercent_(onTimePercent), aircraftCount_(aircraftCount) {
}

std::string Airline::reliabilityLevel() const {
    if (onTimePercent_ >= EXCELLENT_ON_TIME_PERCENT) {
        return "отличная";
    }
    if (onTimePercent_ >= POOR_ON_TIME_PERCENT) {
        return "хорошая";
    }
    return "низкая";
}

void Airline::registerAircraftAdded() {
    ++aircraftCount_;
}

std::string Airline::describe() const {
    std::ostringstream stream;
    stream << name_ << " (" << code_ << "), пунктуальность " << onTimePercent_ << "%, бортов: "
           << aircraftCount_;
    return stream.str();
}

std::string seatClassName(SeatClass seatClass) {
    switch (seatClass) {
        case SeatClass::Economy:
            return "эконом";
        case SeatClass::Business:
            return "бизнес";
        default:
            return "первый";
    }
}

Aircraft::Aircraft(const std::string& model, const std::string& registrationNumber,
                    int businessRows, int economyRows)
    : model_(model),
      registrationNumber_(registrationNumber),
      businessRows_(businessRows),
      economyRows_(economyRows) {
}

int Aircraft::totalSeats() const {
    const int businessSeats = static_cast<int>(BUSINESS_ROW_LETTERS.length()) * businessRows_;
    const int economySeats = static_cast<int>(ECONOMY_ROW_LETTERS.length()) * economyRows_;
    return businessSeats + economySeats;
}

std::string Aircraft::rowLetters(SeatClass seatClass) {
    return seatClass == SeatClass::Economy ? ECONOMY_ROW_LETTERS : BUSINESS_ROW_LETTERS;
}

bool Aircraft::hasRow(int row) const {
    return row >= 1 && row <= businessRows_ + economyRows_;
}

std::string Aircraft::configurationDescription() const {
    std::ostringstream stream;
    stream << "бизнес-рядов: " << businessRows_ << " по " << BUSINESS_ROW_LETTERS.length()
           << " кресел, эконом-рядов: " << economyRows_ << " по " << ECONOMY_ROW_LETTERS.length()
           << " кресел";
    return stream.str();
}

std::string Aircraft::describe() const {
    return model_ + ", борт " + registrationNumber_ + ", " + configurationDescription();
}

Seat::Seat(int row, char letter, SeatClass seatClass)
    : row_(row), letter_(letter), seatClass_(seatClass), occupied_(false) {
}

std::string Seat::label() const {
    return std::to_string(row_) + letter_;
}

bool Seat::isWindowSeat() const {
    // У иллюминатора крайние кресла ряда: первая и последняя буквы
    const std::string letters = seatClass_ == SeatClass::Economy ? ECONOMY_ROW_LETTERS
                                                                 : BUSINESS_ROW_LETTERS;
    return letter_ == letters[FIRST_LETTER_INDEX] || letter_ == letters.back();
}

bool Seat::isAisleSeat() const {
    // У прохода кресла рядом с серединой ряда
    const std::string letters = seatClass_ == SeatClass::Economy ? ECONOMY_ROW_LETTERS
                                                                 : BUSINESS_ROW_LETTERS;
    const size_t middle = letters.length() / 2;
    return letter_ == letters[middle - 1] || letter_ == letters[middle];
}

void Seat::reserve() {
    if (occupied_) {
        throw SeatNotAvailableException(label());
    }
    occupied_ = true;
}

void Seat::release() {
    occupied_ = false;
}

}

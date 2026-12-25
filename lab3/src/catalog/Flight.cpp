#include "catalog/Flight.hpp"

#include <sstream>

#include "core/Exceptions.hpp"

namespace travel {

namespace {

// Допустимые границы часа суток
constexpr int MIN_HOUR = 0;
constexpr int MAX_HOUR = 23;

}

Flight::Flight(const std::string& number, const Airline& airline, const Aircraft& aircraft,
               const Airport* origin, const Airport* destination, const Date& departureDate,
               int departureHour, const Date& arrivalDate, int arrivalHour,
               const Money& basePrice, int freeBaggageKg)
    : number_(number),
      airline_(airline),
      aircraft_(aircraft),
      origin_(origin),
      destination_(destination),
      departureDate_(departureDate),
      departureHour_(departureHour),
      arrivalDate_(arrivalDate),
      arrivalHour_(arrivalHour),
      basePrice_(basePrice),
      freeBaggageKg_(freeBaggageKg) {
    const bool hoursOk = departureHour >= MIN_HOUR && departureHour <= MAX_HOUR &&
                         arrivalHour >= MIN_HOUR && arrivalHour <= MAX_HOUR;
    if (!hoursOk) {
        throw InvalidTourDataException("час вылета или прилёта вне суток");
    }
    // Раскладываем места: первые ряды бизнес, остальные эконом
    const int businessRows = aircraft_.businessRows();
    const std::string businessLetters = Aircraft::rowLetters(SeatClass::Business);
    for (int row = 1; row <= businessRows; ++row) {
        for (char letter : businessLetters) {
            seats_.emplace_back(row, letter, SeatClass::Business);
        }
    }
    const std::string economyLetters = Aircraft::rowLetters(SeatClass::Economy);
    for (int row = businessRows + 1; row <= businessRows + aircraft_.economyRows(); ++row) {
        for (char letter : economyLetters) {
            seats_.emplace_back(row, letter, SeatClass::Economy);
        }
    }
}

int Flight::durationHours() const {
    const int dayGap = departureDate_.daysBetween(arrivalDate_);
    return dayGap * HOURS_PER_DAY + arrivalHour_ - departureHour_;
}

int Flight::freeSeatsCount() const {
    int freeCount = 0;
    for (const Seat& seat : seats_) {
        if (!seat.isOccupied()) {
            ++freeCount;
        }
    }
    return freeCount;
}

bool Flight::isFullyBooked() const {
    return freeSeatsCount() == 0;
}

std::string Flight::reserveSeat(SeatClass seatClass, bool preferWindow) {
    // Сначала пробуем место у окна, если оно важно клиенту
    Seat* chosen = findFreeSeat(seatClass, preferWindow);
    if (chosen == nullptr && preferWindow) {
        chosen = findFreeSeat(seatClass, false);
    }
    if (chosen == nullptr) {
        throw SeatNotAvailableException("нет мест класса " + seatClassName(seatClass) +
                                        " на рейсе " + number_);
    }
    chosen->reserve();
    return chosen->label();
}

void Flight::releaseSeat(const std::string& seatLabel) {
    for (Seat& seat : seats_) {
        if (seat.label() == seatLabel) {
            seat.release();
            return;
        }
    }
    throw InvalidBookingDataException("на рейсе " + number_ + " нет места " + seatLabel);
}

Money Flight::currentPrice() const {
    const int total = static_cast<int>(seats_.size());
    const int booked = total - freeSeatsCount();
    // Считаем, сколько полных шагов заполняемости уже прошло
    const int occupiedPercent = total > 0 ? booked * FULL_PERCENT / total : 0;
    const int steps = occupiedPercent / OCCUPANCY_STEP_PERCENT;
    const int growthPercent = steps * PRICE_STEP_PERCENT;
    const int cappedGrowth = growthPercent > MAX_PRICE_INCREASE_PERCENT ? MAX_PRICE_INCREASE_PERCENT
                                                                        : growthPercent;
    return basePrice_.multipliedBy(1.0 + cappedGrowth / 100.0);
}

std::string Flight::describe() const {
    std::ostringstream stream;
    stream << "Рейс " << number_ << ": " << origin_->code() << " -> " << destination_->code()
           << ", вылет " << departureDate_.toString() << " в " << departureHour_ << ":00, в пути "
           << durationHours() << " ч, " << airline_.describe() << ", свободно мест: "
           << freeSeatsCount() << ", билет от " << currentPrice().toString();
    return stream.str();
}

Seat* Flight::findFreeSeat(SeatClass seatClass, bool windowOnly) {
    for (Seat& seat : seats_) {
        const bool classOk = seat.seatClass() == seatClass;
        const bool windowOk = !windowOnly || seat.isWindowSeat();
        if (classOk && windowOk && !seat.isOccupied()) {
            return &seat;
        }
    }
    return nullptr;
}

}

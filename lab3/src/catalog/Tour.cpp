#include "catalog/Tour.hpp"

#include <sstream>

#include "core/Exceptions.hpp"
#include "catalog/Flight.hpp"
#include "booking/SearchEngine.hpp"

namespace travel {

std::string tourStatusName(TourStatus status) {
    switch (status) {
        case TourStatus::OpenForSale:
            return "в продаже";
        case TourStatus::Closed:
            return "закрыт";
        default:
            return "черновик";
    }
}

Tour::Tour(const std::string& number, const std::string& title, const City& destination,
           const Date& departureDate, int nights, const Money& basePricePerPerson, int seatsTotal,
           Hotel* hotel, Flight* flight, const Itinerary& itinerary, const MealPlan& mealPlan)
    : number_(number),
      title_(title),
      destination_(destination),
      departureDate_(departureDate),
      nights_(nights),
      basePricePerPerson_(basePricePerPerson),
      seatsTotal_(seatsTotal),
      seatsBooked_(0),
      status_(TourStatus::OpenForSale),
      hotel_(hotel),
      flight_(flight),
      itinerary_(itinerary),
      mealPlan_(mealPlan) {
    const bool groupOk = seatsTotal >= 1 && seatsTotal <= MAX_GROUP_SIZE;
    if (!groupOk) {
        throw InvalidTourDataException("размер группы должен быть от 1 до " +
                                       std::to_string(MAX_GROUP_SIZE));
    }
    if (nights_ < 1) {
        throw InvalidTourDataException("число ночей должно быть положительным");
    }
    if (basePricePerPerson_.isNegative() || basePricePerPerson_.isZero()) {
        throw InvalidTourDataException("базовая цена тура должна быть положительной");
    }
}

Date Tour::returnDate() const {
    return departureDate_.addDays(nights_);
}

int Tour::hotelStars() const {
    return hotel_ == nullptr ? 0 : hotel_->stars();
}

double Tour::hotelRating() const {
    return hotel_ == nullptr ? 0.0 : hotel_->averageRating();
}

int Tour::freeSeats() const {
    return seatsTotal_ - seatsBooked_;
}

bool Tour::isAvailable() const {
    return status_ == TourStatus::OpenForSale && freeSeats() > 0;
}

void Tour::openSales() {
    status_ = TourStatus::OpenForSale;
}

void Tour::closeSales() {
    status_ = TourStatus::Closed;
}

void Tour::reserveSeats(int seatCount) {
    ensureSalesOpen();
    if (seatCount > freeSeats()) {
        throw TourNotAvailableException("в туре " + title_ + " осталось мест: " +
                                        std::to_string(freeSeats()) + ", нужно: " +
                                        std::to_string(seatCount));
    }
    seatsBooked_ += seatCount;
}

void Tour::releaseSeats(int seatCount) {
    seatsBooked_ -= seatCount;
    if (seatsBooked_ < 0) {
        seatsBooked_ = 0;
    }
}

bool Tour::matches(const SearchFilter& filter) const {
    return filter.matches(*this);
}

void Tour::addIncludedExcursion(Excursion& excursion) {
    // Экскурсия попадает в тур только если в её группе есть места
    if (!excursion.hasFreeSlots(1)) {
        throw ExcursionFullException(excursion.title());
    }
    includedExcursions_.push_back(&excursion);
}

void Tour::addTransfer(const Transfer& transfer) {
    transfers_.push_back(transfer);
}

bool Tour::hasIncludedExcursions() const {
    return !includedExcursions_.empty();
}

std::string Tour::describe() const {
    std::ostringstream stream;
    stream << number_ << " \"" << title_ << "\", " << destination_.describe() << ", начало "
           << departureDate_.toString() << ", " << nights_ << " ночей, от "
           << basePricePerPerson_.toString() << " за человека, мест: " << freeSeats() << " из "
           << seatsTotal_ << ", " << tourStatusName(status_);
    return stream.str();
}

std::string Tour::describeFull() const {
    std::ostringstream stream;
    stream << describe() << "\n  Отель: "
           << (hotel_ == nullptr ? "не назначен" : hotel_->describe()) << "\n  Перелёт: "
           << (flight_ == nullptr ? "не назначен" : flight_->describe()) << "\n  Маршрут: "
           << itinerary_.describe() << "\n  Питание: " << mealPlan_.describe();
    for (const Excursion* excursion : includedExcursions_) {
        stream << "\n  Экскурсия: " << excursion->describe();
    }
    for (const Transfer& transfer : transfers_) {
        stream << "\n  " << transfer.describe();
    }
    stream << "\n  " << cancellationPolicy_.describe();
    return stream.str();
}

void Tour::ensureSalesOpen() const {
    if (status_ != TourStatus::OpenForSale) {
        throw TourNotAvailableException("тур " + title_ + " не продаётся, статус: " +
                                        tourStatusName(status_));
    }
}

}

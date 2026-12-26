#include "booking/BookingManager.hpp"

#include <sstream>

#include "core/Exceptions.hpp"
#include "people/Person.hpp"
#include "catalog/Tour.hpp"

namespace travel {

namespace {

// Число цифр в номере бронирования вида BR-0001
constexpr int BOOKING_NUMBER_WIDTH = 4;

}

BookingManager::BookingManager() : nextBookingNumber_(1) {
}

Booking& BookingManager::createBooking(Customer* customer, Tour* tour,
                                        const std::vector<BookingParticipant>& participants,
                                        Agent* agent, const PriceCalculator& calculator,
                                        const Date& creationDate) {
    if (participants.empty()) {
        throw InvalidBookingDataException("в группе должен быть хотя бы один турист");
    }
    // Загранпаспорт обязан действовать на всю поездку, проверяем до
    // резервирования мест, иначе их придётся возвращать
    if (!customer->hasValidPassportForTrip(tour->returnDate())) {
        throw InvalidBookingDataException("паспорт клиента истекает раньше конца поездки");
    }
    bookings_.push_back(std::make_unique<Booking>(
        nextBookingNumber(), customer, tour, agent, std::vector<BookingParticipant>(),
        creationDate));
    Booking& booking = *bookings_.back();
    for (const BookingParticipant& participant : participants) {
        booking.addParticipant(participant);
    }
    booking.recalculateTotal(calculator);
    if (agent != nullptr) {
        agent->registerSale(booking.totalPrice());
    }
    return booking;
}

Money BookingManager::cancelBooking(const std::string& bookingNumber, const std::string& reason,
                                    const Date& cancellationDate) {
    Booking& booking = findBooking(bookingNumber);
    // Сумму возврата считаем до смены статуса, по правилам отмены тура
    const Money refundAmount = booking.tour()->cancellationPolicy().refundAmountFor(
        booking.paidAmount(), cancellationDate, booking.tour()->departureDate());
    booking.cancel(reason);
    return refundAmount;
}

Booking& BookingManager::confirmBooking(const std::string& bookingNumber) {
    Booking& booking = findBooking(bookingNumber);
    booking.confirm();
    return booking;
}

Booking& BookingManager::markBookingCompleted(const std::string& bookingNumber) {
    Booking& booking = findBooking(bookingNumber);
    booking.markCompleted();
    return booking;
}

Booking& BookingManager::findBooking(const std::string& bookingNumber) {
    for (std::unique_ptr<Booking>& booking : bookings_) {
        if (booking->number() == bookingNumber) {
            return *booking;
        }
    }
    throw BookingNotFoundException(bookingNumber);
}

std::vector<Booking*> BookingManager::bookingsOfCustomer(const Customer* customer) const {
    std::vector<Booking*> found;
    for (const std::unique_ptr<Booking>& booking : bookings_) {
        if (booking->customer() == customer) {
            found.push_back(booking.get());
        }
    }
    return found;
}

int BookingManager::countByStatus(BookingStatus status) const {
    int count = 0;
    for (const std::unique_ptr<Booking>& booking : bookings_) {
        if (booking->status() == status) {
            ++count;
        }
    }
    return count;
}

Money BookingManager::paidRevenue() const {
    // Валюта выручки определяется первым оплаченным бронированием,
    // поэтому метод одинаково работает с любым каталогом
    Money revenue(0, "BYN");
    bool hasPaidBooking = false;
    for (const std::unique_ptr<Booking>& booking : bookings_) {
        const bool paid = booking->status() == BookingStatus::Paid ||
                          booking->status() == BookingStatus::Completed;
        if (paid) {
            if (!hasPaidBooking) {
                revenue = Money(0, booking->totalPrice().currencyCode());
                hasPaidBooking = true;
            }
            revenue = revenue.add(booking->totalPrice());
        }
    }
    return revenue;
}

std::string BookingManager::nextBookingNumber() {
    std::ostringstream stream;
    stream << "BR-";
    stream.width(BOOKING_NUMBER_WIDTH);
    stream.fill('0');
    stream << nextBookingNumber_++;
    return stream.str();
}

}

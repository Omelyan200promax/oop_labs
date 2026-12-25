#include "booking/Booking.hpp"

#include <sstream>

#include "core/Exceptions.hpp"
#include "catalog/Flight.hpp"
#include "people/Person.hpp"
#include "catalog/Tour.hpp"

namespace travel {

std::string bookingStatusName(BookingStatus status) {
    switch (status) {
        case BookingStatus::Confirmed:
            return "подтверждено";
        case BookingStatus::Paid:
            return "оплачено";
        case BookingStatus::Cancelled:
            return "отменено";
        case BookingStatus::Completed:
            return "завершено";
        default:
            return "новая заявка";
    }
}

BookingParticipant::BookingParticipant(const std::string& fullName, const Date& birthDate,
                                       const std::string& passportNumber)
    : fullName_(fullName), birthDate_(birthDate), passportNumber_(passportNumber) {
}

int BookingParticipant::ageAt(const Date& onDate) const {
    int age = onDate.year() - birthDate_.year();
    const bool birthdayNotYet =
        onDate.month() < birthDate_.month() ||
        (onDate.month() == birthDate_.month() && onDate.day() < birthDate_.day());
    if (birthdayNotYet) {
        --age;
    }
    return age;
}

bool BookingParticipant::isAdultOn(const Date& onDate) const {
    return ageAt(onDate) >= Person::MAJORITY_AGE;
}

std::string BookingParticipant::describe(const Date& onDate) const {
    return fullName_ + ", " + std::to_string(ageAt(onDate)) + " лет, паспорт " + passportNumber_;
}

Booking::Booking(const std::string& number, Customer* customer, Tour* tour, Agent* agent,
                 const std::vector<BookingParticipant>& participants, const Date& creationDate)
    : number_(number),
      customer_(customer),
      tour_(tour),
      agent_(agent),
      participants_(participants),
      status_(BookingStatus::New),
      creationDate_(creationDate),
      totalPrice_(0, tour->basePricePerPerson().currencyCode()),
      paidAmount_(0, tour->basePricePerPerson().currencyCode()) {
}

int Booking::adultsCount() const {
    const Date departureDate = tour_->departureDate();
    int adults = 0;
    for (const BookingParticipant& participant : participants_) {
        if (participant.isAdultOn(departureDate)) {
            ++adults;
        }
    }
    return adults;
}

int Booking::childrenCount() const {
    return participantCount() - adultsCount();
}

void Booking::addParticipant(const BookingParticipant& participant) {
    if (status_ != BookingStatus::New) {
        throw InvalidBookingDataException("состав группы можно менять только у новой заявки");
    }
    // Место в туре занимается сразу, чтобы два бронирования не продали
    // одно и то же место
    tour_->reserveSeats(1);
    participants_.push_back(participant);
}

void Booking::bookHotelRoom() {
    Hotel* hotel = tour_->hotel();
    if (hotel == nullptr) {
        throw InvalidBookingDataException("у тура не назначен отель");
    }
    roomNumber_ = hotel->bookFreeRoom(participantCount());
}

void Booking::reserveFlightSeats(int seatCount) {
    Flight* flight = tour_->flight();
    if (flight == nullptr) {
        throw InvalidBookingDataException("у тура не назначен перелёт");
    }
    for (int seatIndex = 0; seatIndex < seatCount; ++seatIndex) {
        flightSeatLabels_.push_back(flight->reserveSeat(SeatClass::Economy, false));
    }
}

void Booking::attachInsurance(const InsurancePolicy& policy) {
    insurance_ = policy;
}

void Booking::attachPayment(const Payment& payment) {
    payment_ = payment;
}

const Payment* Booking::payment() const {
    return payment_.has_value() ? &payment_.value() : nullptr;
}

void Booking::applyPromoCode(PromoCode& promo, const Date& activationDate) {
    // Активация проходит внутри промокода и кидает исключение,
    // если срок или лимит уже вышел
    promo.apply(activationDate);
    promo_ = promo;
}

void Booking::addExtraExcursion(Excursion& excursion, int ticketCount) {
    excursion.reservePlaces(ticketCount);
    extraExcursions_.emplace_back(&excursion, ticketCount);
}

void Booking::recalculateTotal(const PriceCalculator& calculator) {
    Money total = calculator.tourPrice(*tour_, adultsCount(), childrenCount());
    total = total.add(extraExcursionsCost());
    if (insurance_.has_value()) {
        total = total.add(insurance_->pricePaid());
    }
    if (promo_.has_value()) {
        total = total.withDiscountPercent(promo_->discountPercent());
    }
    // Скидка бонусной программы клиента применяется поверх всего
    total = total.withDiscountPercent(customer_->loyaltyDiscountPercent());
    totalPrice_ = total;
}

void Booking::confirm() {
    if (status_ != BookingStatus::New) {
        throw InvalidBookingDataException("подтвердить можно только новую заявку, статус: " +
                                         bookingStatusName(status_));
    }
    if (participants_.empty()) {
        throw InvalidBookingDataException("нельзя подтвердить поездку без туристов");
    }
    if (adultsCount() == 0) {
        throw InvalidBookingDataException("в группе должен быть хотя бы один взрослый");
    }
    status_ = BookingStatus::Confirmed;
}

void Booking::registerPayment(const Money& amount) {
    if (status_ != BookingStatus::Confirmed) {
        throw InvalidBookingDataException("оплата принимается только по подтверждённой заявке");
    }
    paidAmount_ = paidAmount_.add(amount);
    if (isFullyPaid()) {
        status_ = BookingStatus::Paid;
    }
}

bool Booking::isFullyPaid() const {
    return !(paidAmount_ < totalPrice_);
}

void Booking::cancel(const std::string& reason) {
    if (status_ == BookingStatus::Cancelled || status_ == BookingStatus::Completed) {
        throw InvalidBookingDataException("бронирование уже закрыто");
    }
    status_ = BookingStatus::Cancelled;
    cancellationReason_ = reason;
    releaseResources();
}

void Booking::markCompleted() {
    if (status_ != BookingStatus::Paid) {
        throw InvalidBookingDataException("завершить можно только оплаченную поездку");
    }
    status_ = BookingStatus::Completed;
}

std::string Booking::describe() const {
    std::ostringstream stream;
    stream << number_ << ": тур \"" << tour_->title() << "\", клиент "
           << customer_->fullName() << ", туристов: " << participantCount() << " (взрослых: "
           << adultsCount() << "), статус: " << bookingStatusName(status_) << ", к оплате: "
           << totalPrice_.toString() << ", внесено: " << paidAmount_.toString();
    if (!roomNumber_.empty()) {
        stream << ", комната " << roomNumber_;
    }
    if (!cancellationReason_.empty()) {
        stream << ", причина отмены: " << cancellationReason_;
    }
    return stream.str();
}

Money Booking::extraExcursionsCost() const {
    Money sum(0, tour_->basePricePerPerson().currencyCode());
    for (const auto& excursionTickets : extraExcursions_) {
        const Money groupPrice =
            excursionTickets.first->pricePerPerson().multipliedBy(excursionTickets.second);
        sum = sum.add(groupPrice);
    }
    return sum;
}

void Booking::releaseResources() {
    tour_->releaseSeats(participantCount());
    if (!roomNumber_.empty()) {
        tour_->hotel()->releaseRoom(roomNumber_);
    }
    for (const std::string& seatLabel : flightSeatLabels_) {
        tour_->flight()->releaseSeat(seatLabel);
    }
    for (const auto& excursionTickets : extraExcursions_) {
        excursionTickets.first->releasePlaces(excursionTickets.second);
    }
}

}

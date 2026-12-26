#include "catalog/Services.hpp"

#include <sstream>

#include "core/Exceptions.hpp"
#include "people/Person.hpp"

namespace travel {

std::string transferTypeName(TransferType type) {
    switch (type) {
        case TransferType::Private:
            return "индивидуальный";
        case TransferType::Group:
            return "групповой";
        default:
            return "общественный транспорт";
    }
}

Transfer::Transfer(TransferType type, const Address& from, const Address& to,
                   const std::string& vehicleModel, const Money& pricePerSeat, int totalSeats)
    : type_(type),
      from_(from),
      to_(to),
      vehicleModel_(vehicleModel),
      pricePerSeat_(pricePerSeat),
      totalSeats_(totalSeats),
      bookedSeats_(0) {
}

bool Transfer::isPrivate() const {
    return type_ == TransferType::Private;
}

int Transfer::freeSeatsCount() const {
    return totalSeats_ - bookedSeats_;
}

void Transfer::reserveSeats(int seatCount) {
    if (seatCount < MIN_SEATS_TO_RESERVE) {
        throw TransferFullException("нужно бронировать хотя бы одно место");
    }
    if (seatCount > freeSeatsCount()) {
        throw TransferFullException(describe());
    }
    bookedSeats_ += seatCount;
}

Money Transfer::priceForGroup(int persons) const {
    return pricePerSeat_.multipliedBy(persons);
}

std::string Transfer::describe() const {
    std::ostringstream stream;
    stream << transferTypeName(type_) << " трансфер " << from_.describe() << " -> "
           << to_.describe() << ", " << vehicleModel_ << ", " << pricePerSeat_.toString()
           << " за место, свободно " << freeSeatsCount() << " из " << totalSeats_;
    return stream.str();
}

Excursion::Excursion(const std::string& title, const City& city, Guide* guide,
                     const Date& scheduleDate, int durationHours, const Money& pricePerPerson,
                     int maxParticipants, const std::string& description)
    : title_(title),
      city_(city),
      guide_(guide),
      scheduleDate_(scheduleDate),
      durationHours_(durationHours),
      pricePerPerson_(pricePerPerson),
      maxParticipants_(maxParticipants),
      bookedParticipants_(0),
      description_(description) {
    const bool durationOk = durationHours >= NORMAL_DURATION_HOURS &&
                             durationHours <= MAX_DURATION_HOURS;
    if (!durationOk) {
        throw InvalidTourDataException("длительность экскурсии должна быть от " +
                                       std::to_string(NORMAL_DURATION_HOURS) + " до " +
                                       std::to_string(MAX_DURATION_HOURS) + " часов");
    }
    // Сразу занимаем дату в календаре гида, иначе двое экскурсий попадут
    // на один день
    if (guide_ != nullptr && !guide_->assignExcursion(title, scheduleDate)) {
        throw InvalidTourDataException("гид уже занят " + scheduleDate.toString());
    }
}

bool Excursion::hasFreeSlots(int personCount) const {
    return maxParticipants_ - bookedParticipants_ >= personCount;
}

bool Excursion::isOnDate(const Date& date) const {
    return scheduleDate_ == date;
}

void Excursion::reservePlaces(int personCount) {
    if (!hasFreeSlots(personCount)) {
        throw ExcursionFullException(title_);
    }
    bookedParticipants_ += personCount;
}

void Excursion::releasePlaces(int personCount) {
    bookedParticipants_ -= personCount;
    if (bookedParticipants_ < 0) {
        bookedParticipants_ = 0;
    }
}

std::string Excursion::guideName() const {
    return guide_ == nullptr ? "гид не назначен" : guide_->fullName();
}

bool Excursion::isGuidedBy(const Guide* guide) const {
    return guide_ == guide;
}

std::string Excursion::describe() const {
    std::ostringstream stream;
    stream << title_ << ", " << city_.describe() << ", " << scheduleDate_.toString() << ", "
           << durationHours_ << " ч, гид: " << guideName() << ", " << pricePerPerson_.toString()
           << " за человека, мест: " << (maxParticipants_ - bookedParticipants_) << " из "
           << maxParticipants_ << ". " << description_;
    return stream.str();
}

}

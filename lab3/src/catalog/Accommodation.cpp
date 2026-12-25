#include "catalog/Accommodation.hpp"

#include <sstream>

#include "core/Exceptions.hpp"

namespace travel {

std::string mealTypeName(MealType type) {
    switch (type) {
        case MealType::Breakfast:
            return "завтраки";
        case MealType::HalfBoard:
            return "полупансион";
        case MealType::AllInclusive:
            return "всё включено";
        default:
            return "без питания";
    }
}

std::string roomTypeName(RoomType type) {
    switch (type) {
        case RoomType::Deluxe:
            return "делюкс";
        case RoomType::Suite:
            return "люкс";
        case RoomType::FamilyRoom:
            return "семейный";
        default:
            return "стандарт";
    }
}

std::string roomStatusName(RoomStatus status) {
    switch (status) {
        case RoomStatus::Booked:
            return "забронирован";
        case RoomStatus::Maintenance:
            return "обслуживание";
        default:
            return "свободен";
    }
}

MealPlan::MealPlan(MealType type, const Money& pricePerDayPerPerson, bool includedIntoTour)
    : type_(type), pricePerDayPerPerson_(pricePerDayPerPerson), includedIntoTour_(includedIntoTour) {
}

Money MealPlan::totalFor(int days, int persons) const {
    return pricePerDayPerPerson_.multipliedBy(days).multipliedBy(persons);
}

std::string MealPlan::describe() const {
    std::ostringstream stream;
    stream << mealTypeName(type_) << " (" << pricePerDayPerPerson_.toString() << " в день на человека, "
           << (includedIntoTour_ ? "включено в тур" : "оплачивается отдельно") << ")";
    return stream.str();
}

Room::Room(const std::string& number, RoomType roomType, int capacity,
           const Money& pricePerNight, const std::vector<std::string>& amenities)
    : number_(number),
      roomType_(roomType),
      capacity_(capacity),
      pricePerNight_(pricePerNight),
      amenities_(amenities),
      status_(RoomStatus::Free) {
}

bool Room::isAvailable() const {
    return status_ == RoomStatus::Free;
}

bool Room::hasAmenity(const std::string& amenity) const {
    for (const std::string& available : amenities_) {
        if (available == amenity) {
            return true;
        }
    }
    return false;
}

bool Room::fitsGuests(int guests) const {
    return capacity_ >= guests;
}

void Room::book() {
    if (status_ != RoomStatus::Free) {
        throw RoomNotAvailableException("номер " + number_ + " сейчас " +
                                         roomStatusName(status_));
    }
    status_ = RoomStatus::Booked;
}

void Room::release() {
    status_ = RoomStatus::Free;
}

Money Room::priceForNights(int nights) const {
    return pricePerNight_.multipliedBy(nights);
}

std::string Room::describe() const {
    std::ostringstream stream;
    stream << "Номер " << number_ << ", " << roomTypeName(roomType_) << " на " << capacity_
           << " чел., " << pricePerNight_.toString() << " за ночь, " << roomStatusName(status_);
    for (const std::string& amenity : amenities_) {
        stream << ", " << amenity;
    }
    return stream.str();
}

Hotel::Hotel(const std::string& name, int stars, const Address& address)
    : name_(name), stars_(stars), address_(address), ratingSum_(0), ratingCount_(0) {
    const bool starsOk = stars >= MIN_STARS && stars <= MAX_STARS;
    if (!starsOk) {
        throw InvalidTourDataException("звёздность отеля должна быть от " +
                                       std::to_string(MIN_STARS) + " до " +
                                       std::to_string(MAX_STARS));
    }
}

void Hotel::addRoom(const Room& room) {
    rooms_.push_back(room);
}

int Hotel::freeRoomsCount() const {
    int freeCount = 0;
    for (const Room& room : rooms_) {
        if (room.isAvailable()) {
            ++freeCount;
        }
    }
    return freeCount;
}

const Room* Hotel::findFreeRoom(int guests) const {
    for (const Room& room : rooms_) {
        if (room.isAvailable() && room.fitsGuests(guests)) {
            return &room;
        }
    }
    return nullptr;
}

Room* Hotel::findFreeRoomFor(int guests) {
    for (Room& room : rooms_) {
        if (room.isAvailable() && room.fitsGuests(guests)) {
            return &room;
        }
    }
    return nullptr;
}

std::string Hotel::bookFreeRoom(int guests) {
    Room* freeRoom = findFreeRoomFor(guests);
    if (freeRoom == nullptr) {
        throw RoomNotAvailableException(name_);
    }
    freeRoom->book();
    return freeRoom->number();
}

void Hotel::releaseRoom(const std::string& roomNumber) {
    for (Room& room : rooms_) {
        if (room.number() == roomNumber) {
            room.release();
            return;
        }
    }
}

void Hotel::addRating(int rating) {
    const bool ratingOk = rating >= MIN_RATING && rating <= MAX_RATING;
    if (!ratingOk) {
        throw InvalidReviewDataException("оценка должна быть от " +
                                         std::to_string(MIN_RATING) + " до " +
                                         std::to_string(MAX_RATING));
    }
    ratingSum_ += rating;
    ++ratingCount_;
}

double Hotel::averageRating() const {
    if (ratingCount_ == 0) {
        return 0.0;
    }
    return static_cast<double>(ratingSum_) / ratingCount_;
}

std::string Hotel::starCategory() const {
    return std::to_string(stars_) + "*";
}

std::string Hotel::describe() const {
    std::ostringstream stream;
    stream << name_ << " " << starCategory() << ", " << address_.describe() << ", свободно номеров: "
           << freeRoomsCount() << " из " << rooms_.size();
    if (ratingCount_ > 0) {
        stream << ", оценка гостей: " << averageRating();
    }
    return stream.str();
}

}

#include "core/DateRange.hpp"

#include "core/Exceptions.hpp"

namespace travel {

DateRange::DateRange(const Date& from, const Date& to) : from_(from), to_(to) {
    if (from_.isAfter(to_)) {
        throw InvalidDateException("конец периода раньше его начала");
    }
}

bool DateRange::contains(const Date& date) const {
    return date.isBetween(from_, to_);
}

bool DateRange::overlaps(const DateRange& other) const {
    // Диапазоны пересекаются, если начало каждого не позже конца другого
    return !from_.isAfter(other.to_) && !other.from_.isAfter(to_);
}

int DateRange::durationDays() const {
    return from_.daysBetween(to_);
}

bool DateRange::startsAfter(const Date& date) const {
    return from_.isAfter(date);
}

std::string DateRange::toString() const {
    return from_.toString() + " : " + to_.toString();
}

}

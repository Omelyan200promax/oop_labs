#include "core/GeoLocation.hpp"

#include <cmath>
#include <sstream>

namespace travel {

namespace {

// Допустимые границы географических координат
constexpr double MAX_ABS_LATITUDE = 90.0;
constexpr double MAX_ABS_LONGITUDE = 180.0;

}

GeoPoint::GeoPoint(double latitude, double longitude)
    : latitude_(latitude), longitude_(longitude) {
    // Координаты вне диапазона означают опечатку в данных, поэтому
    // отсекаем их сразу
    if (latitude_ < -MAX_ABS_LATITUDE || latitude_ > MAX_ABS_LATITUDE ||
        longitude_ < -MAX_ABS_LONGITUDE || longitude_ > MAX_ABS_LONGITUDE) {
        latitude_ = 0.0;
        longitude_ = 0.0;
    }
}

double GeoPoint::distanceTo(const GeoPoint& other) const {
    // Формула гаверсинусов: считаем дугу большого круга между точками
    const double latDiff = (other.latitude_ - latitude_) * DEGREES_TO_RADIANS;
    const double lonDiff = (other.longitude_ - longitude_) * DEGREES_TO_RADIANS;
    const double latRad = latitude_ * DEGREES_TO_RADIANS;
    const double otherLatRad = other.latitude_ * DEGREES_TO_RADIANS;

    const double halfChord = std::sin(latDiff / 2.0) * std::sin(latDiff / 2.0) +
                             std::cos(latRad) * std::cos(otherLatRad) * std::sin(lonDiff / 2.0) *
                                 std::sin(lonDiff / 2.0);
    const double angular = 2.0 * std::asin(std::sqrt(halfChord));
    return EARTH_RADIUS_KM * angular;
}

bool GeoPoint::isNear(const GeoPoint& other, double radiusKm) const {
    return distanceTo(other) <= radiusKm;
}

Country::Country(const std::string& name, const std::string& isoCode,
                 const std::string& currencyCode,
                 const std::vector<std::string>& visaFreeCitizenships)
    : name_(name),
      isoCode_(isoCode),
      currencyCode_(currencyCode),
      visaFreeCitizenships_(visaFreeCitizenships) {
}

bool Country::requiresVisaFor(const std::string& citizenship) const {
    for (const std::string& freeCitizenship : visaFreeCitizenships_) {
        if (freeCitizenship == citizenship) {
            return false;
        }
    }
    return true;
}

std::string Country::describe() const {
    std::ostringstream stream;
    stream << name_ << " (" << isoCode_ << ", валюта " << currencyCode_ << ")";
    if (visaFreeCitizenships_.empty()) {
        stream << ", безвизового въезда нет";
    }
    return stream.str();
}

City::City(const std::string& name, const Country& country, const GeoPoint& position,
           const std::string& airportCode)
    : name_(name), country_(country), position_(position), airportCode_(airportCode) {
}

double City::distanceTo(const City& other) const {
    return position_.distanceTo(other.position_);
}

bool City::isSameCountry(const City& other) const {
    return country_.isoCode() == other.country_.isoCode();
}

std::string City::describe() const {
    return name_ + ", " + country_.name();
}

const GeoPoint MINSK_REFERENCE(53.9006, 27.5590);

int roundedDistanceKm(double distanceKm) {
    return static_cast<int>(distanceKm + 0.5);
}

}

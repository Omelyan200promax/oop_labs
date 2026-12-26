#include "catalog/Itinerary.hpp"

#include <sstream>

#include "core/Exceptions.hpp"

namespace travel {

RouteStop::RouteStop(const City& city, const Date& arrival, const Date& departure,
                     const std::string& description)
    : city_(city), arrival_(arrival), departure_(departure), description_(description) {
}

int RouteStop::nights() const {
    return arrival_.daysBetween(departure_);
}

bool RouteStop::isCityNamed(const std::string& cityName) const {
    return city_.name() == cityName;
}

std::string RouteStop::describe() const {
    std::ostringstream stream;
    stream << city_.describe() << ", " << arrival_.toString() << " - " << departure_.toString()
           << ", " << description_;
    return stream.str();
}

Itinerary::Itinerary(const std::string& title) : title_(title) {
}

void Itinerary::addStop(const RouteStop& stop) {
    if (!stops_.empty() && stop.arrival().isBefore(stops_.back().arrival())) {
        throw InvalidTourDataException("остановка маршрута нарушает порядок дат");
    }
    stops_.push_back(stop);
}

int Itinerary::totalNights() const {
    int total = 0;
    for (const RouteStop& stop : stops_) {
        total += stop.nights();
    }
    return total;
}

bool Itinerary::includesCity(const std::string& cityName) const {
    for (const RouteStop& stop : stops_) {
        if (stop.isCityNamed(cityName)) {
            return true;
        }
    }
    return false;
}

std::string Itinerary::longestStopDescription() const {
    if (stops_.empty()) {
        return "остановок нет";
    }
    const RouteStop* longest = &stops_.front();
    for (const RouteStop& stop : stops_) {
        if (stop.nights() > longest->nights()) {
            longest = &stop;
        }
    }
    return longest->describe();
}

std::string Itinerary::describe() const {
    std::ostringstream stream;
    stream << title_ << ": ";
    for (size_t index = 0; index < stops_.size(); ++index) {
        if (index > 0) {
            stream << " -> ";
        }
        stream << stops_[index].describe();
    }
    return stream.str();
}

}

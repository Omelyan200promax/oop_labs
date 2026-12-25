#include "booking/SearchEngine.hpp"

#include <algorithm>
#include <sstream>

#include "core/Exceptions.hpp"
#include "catalog/Tour.hpp"

namespace travel {

SearchFilter::SearchFilter()
    : priceLimit_(0, "BYN"),
      hasPriceLimit_(false),
      minNights_(0),
      maxNights_(0),
      minHotelStars_(0),
      minHotelRating_(0.0),
      departureWindow_(Date(2000, 1, 1), Date(2000, 1, 1)),
      hasDepartureWindow_(false) {
}

void SearchFilter::setCity(const std::string& cityName) {
    cityName_ = cityName;
}

void SearchFilter::setPriceLimit(const Money& priceLimit) {
    priceLimit_ = priceLimit;
    hasPriceLimit_ = true;
}

void SearchFilter::setNightsRange(int minNights, int maxNights) {
    const bool rangeOk = minNights >= 0 && maxNights >= 0 && maxNights >= minNights &&
                         maxNights <= MAX_NIGHTS;
    if (!rangeOk) {
        throw InvalidTourDataException("диапазон ночей должен быть от 0 до " +
                                       std::to_string(MAX_NIGHTS) + ", минимум не больше максимума");
    }
    minNights_ = minNights;
    maxNights_ = maxNights;
}

void SearchFilter::setMinHotelStars(int minStars) {
    if (minStars < Hotel::MIN_STARS || minStars > Hotel::MAX_STARS) {
        throw InvalidTourDataException("звёздность отеля в поиске должна быть от " +
                                       std::to_string(Hotel::MIN_STARS) + " до " +
                                       std::to_string(Hotel::MAX_STARS));
    }
    minHotelStars_ = minStars;
}

void SearchFilter::setMinHotelRating(double minRating) {
    minHotelRating_ = minRating;
}

void SearchFilter::setDepartureWindow(const DateRange& window) {
    departureWindow_ = window;
    hasDepartureWindow_ = true;
}

bool SearchFilter::matches(const Tour& tour) const {
    if (!cityName_.empty() && tour.destination().name() != cityName_) {
        return false;
    }
    if (hasPriceLimit_ && priceLimit_ < tour.basePricePerPerson()) {
        return false;
    }
    if (minNights_ > 0 && tour.nights() < minNights_) {
        return false;
    }
    if (maxNights_ > 0 && tour.nights() > maxNights_) {
        return false;
    }
    if (minHotelStars_ > 0 && (tour.hotelStars() < minHotelStars_ || !tour.hasHotel())) {
        return false;
    }
    if (minHotelRating_ > 0.0 &&
        (tour.hotelRating() < minHotelRating_ || !tour.hasHotel())) {
        return false;
    }
    if (hasDepartureWindow_ && !departureWindow_.contains(tour.departureDate())) {
        return false;
    }
    return true;
}

std::string SearchFilter::describe() const {
    std::ostringstream stream;
    stream << "Условия поиска:";
    if (!cityName_.empty()) {
        stream << " город " << cityName_ << ";";
    }
    if (hasPriceLimit_) {
        stream << " до " << priceLimit_.toString() << ";";
    }
    if (minNights_ > 0 || maxNights_ > 0) {
        stream << " ночей от " << minNights_ << " до " << maxNights_ << ";";
    }
    if (minHotelStars_ > 0) {
        stream << " отель от " << minHotelStars_ << "*;";
    }
    if (minHotelRating_ > 0.0) {
        stream << " рейтинг отеля от " << minHotelRating_ << ";";
    }
    if (hasDepartureWindow_) {
        stream << " вылет " << departureWindow_.toString() << ";";
    }
    return stream.str();
}

TourSearchEngine::TourSearchEngine() : resultsLimit_(DEFAULT_RESULTS_LIMIT) {
}

std::vector<Tour*> TourSearchEngine::search(const std::vector<Tour*>& tours,
                                            const SearchFilter& filter) {
    std::vector<Tour*> found;
    for (Tour* tour : tours) {
        if (tour->isAvailable() && filter.matches(*tour)) {
            found.push_back(tour);
        }
    }
    // Дешёвые туры показываем первыми, при равной цене смотрим на номер
    std::sort(found.begin(), found.end(), [](const Tour* first, const Tour* second) {
        if (first->basePricePerPerson() == second->basePricePerPerson()) {
            return first->number() < second->number();
        }
        return first->basePricePerPerson() < second->basePricePerPerson();
    });
    if (static_cast<int>(found.size()) > resultsLimit_) {
        found.resize(static_cast<size_t>(resultsLimit_));
    }
    return found;
}

Tour* TourSearchEngine::cheapest(const std::vector<Tour*>& tours) {
    Tour* cheapestTour = nullptr;
    for (Tour* tour : tours) {
        const bool cheaper = cheapestTour == nullptr ||
                             tour->basePricePerPerson() < cheapestTour->basePricePerPerson();
        if (tour->isAvailable() && cheaper) {
            cheapestTour = tour;
        }
    }
    return cheapestTour;
}

void TourSearchEngine::setResultsLimit(int resultsLimit) {
    if (resultsLimit < 1) {
        throw InvalidTourDataException("лимит результатов поиска должен быть положительным");
    }
    resultsLimit_ = resultsLimit;
}

}

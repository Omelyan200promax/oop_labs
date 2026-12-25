#pragma once

#include <ostream>
#include <string>
#include <vector>

#include "booking/Booking.hpp"
#include "catalog/Accommodation.hpp"
#include "catalog/AirTransport.hpp"
#include "catalog/Flight.hpp"
#include "catalog/Itinerary.hpp"
#include "catalog/Tour.hpp"
#include "core/Date.hpp"
#include "core/Documents.hpp"
#include "core/GeoLocation.hpp"
#include "core/Money.hpp"
#include "finance/Pricing.hpp"
#include "people/Person.hpp"

namespace travel {

// Читаемый вывод Money в сообщениях об ошибках Google Test
inline void PrintTo(const Money& money, std::ostream* os) {
    *os << money.toString();
}

namespace testdata {

// Египет: виза гражданам России требуется, безвизового списка нет
inline Country makeEgypt() {
    return Country("Египет", "EG", "EGP", {});
}

// Турция: безвизовый въезд для граждан России
inline Country makeTurkey() {
    return Country("Турция", "TR", "TRY", {"Россия"});
}

inline City makeHurghada() {
    return City("Хургада", makeEgypt(), GeoPoint(27.2579, 33.8116), "HRG");
}

inline ContactInfo makeContact() {
    return ContactInfo("ivan.petrov@mail.ru", "+79161234567");
}

inline Passport makePassport() {
    return Passport("7500123456", "Иван Петров", "Россия",
                    Date(2020, 5, 10), Date(2032, 5, 10));
}

inline Customer makeCustomer() {
    return Customer("Иван", "Петров", Date(1990, 6, 15), makeContact(),
                    makePassport(), Date(2026, 12, 1), "TU-0001");
}

inline Address makeHotelAddress() {
    return Address("Египет", "Хургада", "ул. Корниш", "12", "", "84551");
}

/**
 * @brief Мир тестового тура: всё, из чего собирается поездка в Хургаду.
 *
 * Объекты живут в фикстуре теста, поэтому созданные по указателю тур
 * и рейс ссылаются на корректные адреса, пока фикстура существует.
 */
struct TourWorld {
    Country egypt = makeEgypt();
    City hurghada{"Хургада", egypt, GeoPoint(27.2579, 33.8116), "HRG"};
    Airport dme{"DME", "Домодедово", "Москва", 4};
    Airport hrg{"HRG", "Хургада Интернэшнл", "Хургада", 2};
    Airline airline{"Египетские авиалинии", "MS", 91.5, 45};
    Aircraft aircraft{"Boeing 737-800", "RA-73701", 2, 10};
    Hotel hotel{"Лагуна Бич", 4, makeHotelAddress()};
    Itinerary itinerary{"Пляжный отдых"};
    MealPlan meals{MealType::AllInclusive, Money(0, "RUB"), true};
    Date departure{2027, 5, 1};
    Money basePrice = Money::fromMajor(100000, "RUB");

    TourWorld() {
        hotel.addRoom(Room("201", RoomType::Standard, 2, Money::fromMajor(5000, "RUB"),
                           {"кондиционер", "балкон"}));
        hotel.addRoom(Room("202", RoomType::Standard, 2, Money::fromMajor(5000, "RUB"),
                           {"кондиционер"}));
        hotel.addRoom(Room("301", RoomType::FamilyRoom, 4, Money::fromMajor(7500, "RUB"),
                           {"кондиционер", "вид на море"}));
        itinerary.addStop(RouteStop(hurghada, Date(2027, 5, 1), Date(2027, 5, 8),
                                    "неделя у Красного моря"));
    }

    /** Рейс Москва - Хургада, эконом-компоновка 60 мест и 8 бизнес-мест. */
    Flight makeFlight() const {
        return Flight("MS-0410", airline, aircraft, &dme, &hrg, departure, 9,
                      Date(2027, 5, 1), 14, Money::fromMajor(20000, "RUB"), 20);
    }

    /** Тур на неделю в мае: сезонный коэффициент мая равен единице. */
    Tour makeTour(Hotel* hotelPtr = nullptr, Flight* flightPtr = nullptr) const {
        return Tour("TR-01", "Египет: неделя у Красного моря", hurghada, departure, 7,
                    basePrice, 20, hotelPtr, flightPtr, itinerary, meals);
    }

    /** Группа из двух взрослых туристов. */
    std::vector<BookingParticipant> makeTwoAdults() const {
        return {BookingParticipant("Иван Петров", Date(1990, 6, 15), "7500123456"),
                BookingParticipant("Мария Петрова", Date(1992, 9, 20), "7500654321")};
    }
};

}  // namespace testdata
}  // namespace travel

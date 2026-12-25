// Тесты каталога: маршрут, авиация, отели, трансферы, экскурсии,
// страховки, визы и сам тур.

#include "catalog/Accommodation.hpp"
#include "catalog/AirTransport.hpp"
#include "catalog/Flight.hpp"
#include "catalog/Insurance.hpp"
#include "catalog/Itinerary.hpp"
#include "catalog/Services.hpp"
#include "catalog/Tour.hpp"
#include "catalog/VisaSupport.hpp"
#include "core/Exceptions.hpp"
#include "core/Money.hpp"

#include <gtest/gtest.h>

#include "TestData.hpp"

using namespace travel;

// --- Маршрут ---

namespace {

Itinerary makeItinerary() {
    Itinerary itinerary("Золотое кольцо Красного моря");
    itinerary.addStop(RouteStop(City("Хургада", Country("Египет", "EG", "EGP", {}),
                                     GeoPoint(27.2579, 33.8116), "HRG"),
                                 Date(2027, 5, 1), Date(2027, 5, 5), "пляжный блок"));
    itinerary.addStop(RouteStop(City("Луксор", Country("Египет", "EG", "EGP", {}),
                                     GeoPoint(25.6872, 32.6396), "LXR"),
                                 Date(2027, 5, 5), Date(2027, 5, 8), "поездка к храмам"));
    return itinerary;
}

}  // namespace

TEST(RouteStopTest, NightsCountedFromArrivalToDeparture) {
    const RouteStop stop(City("Хургада", Country("Египет", "EG", "EGP", {}),
                              GeoPoint(27.2579, 33.8116), "HRG"),
                         Date(2027, 5, 1), Date(2027, 5, 8), "неделя у моря");
    EXPECT_EQ(7, stop.nights());
    EXPECT_TRUE(stop.isCityNamed("Хургада"));
    EXPECT_FALSE(stop.isCityNamed("Луксор"));
}

TEST(ItineraryTest, TotalNightsSumAllStops) {
    const Itinerary itinerary = makeItinerary();
    EXPECT_EQ(2, itinerary.stopCount());
    EXPECT_EQ(7, itinerary.totalNights());  // 4 ночи Хургада + 3 ночи Луксор
}

TEST(ItineraryTest, RejectsOutOfOrderStops) {
    Itinerary itinerary = makeItinerary();
    const RouteStop lateStop(City("Каир", Country("Египет", "EG", "EGP", {}),
                                  GeoPoint(30.0444, 31.2357), "CAI"),
                             Date(2027, 4, 20), Date(2027, 4, 25), "раньше прежних");
    EXPECT_THROW(itinerary.addStop(lateStop), InvalidTourDataException);
    EXPECT_EQ(2, itinerary.stopCount());
}

TEST(ItineraryTest, IncludesCityAndLongestStop) {
    const Itinerary itinerary = makeItinerary();
    EXPECT_TRUE(itinerary.includesCity("Луксор"));
    EXPECT_FALSE(itinerary.includesCity("Каир"));
    EXPECT_NE(std::string::npos, itinerary.longestStopDescription().find("Хургада"));
    EXPECT_NE(std::string::npos, itinerary.describe().find("->"));
}

// --- Авиация ---

TEST(AirportTest, ServesNamedCity) {
    const Airport dme("DME", "Домодедово", "Москва", 4);
    EXPECT_TRUE(dme.servesCity("Москва"));
    EXPECT_FALSE(dme.servesCity("Санкт-Петербург"));
}

TEST(AirlineTest, ReliabilityLevels) {
    EXPECT_EQ("отличная", Airline("Люкс", "LX", 96.0, 30).reliabilityLevel());
    EXPECT_EQ("хорошая", Airline("Норма", "NM", 85.0, 30).reliabilityLevel());
    EXPECT_EQ("низкая", Airline("Опоздания", "OP", 70.0, 30).reliabilityLevel());
}

TEST(AirlineTest, RegisterAircraftGrowsFleet) {
    Airline airline("Египетские авиалинии", "MS", 91.5, 45);
    airline.registerAircraftAdded();
    EXPECT_NE(std::string::npos, airline.describe().find("бортов: 46"));
}

TEST(AircraftTest, TotalSeatsFollowConfiguration) {
    const Aircraft aircraft("Boeing 737-800", "RA-73701", 2, 10);
    // Бизнес: 2 ряда по 4 кресла, эконом: 10 рядов по 6 кресел
    EXPECT_EQ(68, aircraft.totalSeats());
    EXPECT_EQ("ABCDEF", Aircraft::rowLetters(SeatClass::Economy));
    EXPECT_EQ("ABCD", Aircraft::rowLetters(SeatClass::Business));
    EXPECT_EQ("ABCD", Aircraft::rowLetters(SeatClass::First));  // первый класс = бизнес
}

TEST(AircraftTest, HasRowInsideConfiguration) {
    const Aircraft aircraft("Boeing 737-800", "RA-73701", 2, 10);
    EXPECT_FALSE(aircraft.hasRow(0));
    EXPECT_TRUE(aircraft.hasRow(1));
    EXPECT_TRUE(aircraft.hasRow(12));
    EXPECT_FALSE(aircraft.hasRow(13));
}

TEST(SeatTest, WindowAndAisleSeats) {
    // Эконом: 6 кресел в ряд A B C | D E F
    const Seat economyWindow(1, 'F', SeatClass::Economy);
    const Seat economyAisle(1, 'C', SeatClass::Economy);
    const Seat economyMiddle(1, 'B', SeatClass::Economy);
    EXPECT_TRUE(economyWindow.isWindowSeat());
    EXPECT_FALSE(economyAisle.isWindowSeat());
    EXPECT_TRUE(economyAisle.isAisleSeat());
    EXPECT_FALSE(economyMiddle.isAisleSeat());
    EXPECT_EQ("1F", economyWindow.label());
    // Бизнес: 4 кресла A B | C D
    const Seat businessWindow(1, 'D', SeatClass::Business);
    const Seat businessAisle(1, 'B', SeatClass::Business);
    EXPECT_TRUE(businessWindow.isWindowSeat());
    EXPECT_TRUE(businessAisle.isAisleSeat());
}

namespace {

class FlightFixture : public ::testing::Test {
protected:
    testdata::TourWorld world;
    Flight flight{world.makeFlight()};  // 68 мест, базовая цена 20 000 руб
};

Flight makePriceFlight(const testdata::TourWorld& world) {
    return Flight("MS-0411", world.airline, world.aircraft, &world.dme, &world.hrg,
                  Date(2027, 5, 2), 10, Date(2027, 5, 2), 15,
                  Money::fromMajor(10000, "RUB"), 20);
}

}  // namespace

TEST_F(FlightFixture, RejectsHoursOutsideDay) {
    EXPECT_THROW(
        Flight("MS-0412", world.airline, world.aircraft, &world.dme, &world.hrg,
               Date(2027, 5, 2), 24, Date(2027, 5, 2), 15, Money::fromMajor(1, "RUB"), 20),
        InvalidTourDataException);
}

TEST_F(FlightFixture, DurationCountsOvernightFlights) {
    const Flight overnight("MS-0413", world.airline, world.aircraft, &world.dme, &world.hrg,
                            Date(2027, 5, 1), 22, Date(2027, 5, 2), 4,
                            Money::fromMajor(20000, "RUB"), 20);
    EXPECT_EQ(6, overnight.durationHours());  // 24 + 4 - 22
    EXPECT_EQ(5, flight.durationHours());      // 14 - 9
}

TEST_F(FlightFixture, ReservesSeatsOfChosenClass) {
    EXPECT_EQ(68, flight.freeSeatsCount());
    EXPECT_EQ("3A", flight.reserveSeat(SeatClass::Economy, true));  // первый эконом у окна
    EXPECT_EQ("3F", flight.reserveSeat(SeatClass::Economy, true)); // вторая сторона ряда
    EXPECT_EQ("3B", flight.reserveSeat(SeatClass::Economy, false));
    EXPECT_EQ("1A", flight.reserveSeat(SeatClass::Business, false));
    EXPECT_EQ(64, flight.freeSeatsCount());
}

TEST_F(FlightFixture, ReleaseSeatReturnsItToSale) {
    flight.reserveSeat(SeatClass::Economy, false);
    flight.releaseSeat("3A");
    EXPECT_EQ(68, flight.freeSeatsCount());
    EXPECT_THROW(flight.releaseSeat("99Z"), InvalidBookingDataException);
}

TEST_F(FlightFixture, PriceGrowsWithOccupancy) {
    Flight priceFlight = makePriceFlight(world);
    EXPECT_EQ(Money::fromMajor(10000, "RUB"), priceFlight.currentPrice());

    for (int seat = 0; seat < 7; ++seat) {
        priceFlight.reserveSeat(SeatClass::Economy, false);  // 10% заполняемости
    }
    EXPECT_EQ(Money::fromMajor(10300, "RUB"), priceFlight.currentPrice());  // +3%

    for (int seat = 7; seat < 20; ++seat) {
        priceFlight.reserveSeat(SeatClass::Economy, false);  // всего 20 мест
    }
    EXPECT_EQ(Money::fromMajor(10600, "RUB"), priceFlight.currentPrice());  // +6%
}

TEST_F(FlightFixture, PriceCappedAndSoldOutFlightRejectsReservation) {
    Flight priceFlight = makePriceFlight(world);
    for (int seat = 0; seat < 60; ++seat) {
        priceFlight.reserveSeat(SeatClass::Economy, false);
    }
    for (int seat = 0; seat < 8; ++seat) {
        priceFlight.reserveSeat(SeatClass::Business, false);
    }
    EXPECT_TRUE(priceFlight.isFullyBooked());
    EXPECT_EQ(Money::fromMajor(13000, "RUB"), priceFlight.currentPrice());  // потолок +30%
    EXPECT_THROW(priceFlight.reserveSeat(SeatClass::Economy, false),
                 SeatNotAvailableException);
}

TEST_F(FlightFixture, DescribeMentionsNumber) {
    EXPECT_NE(std::string::npos, flight.describe().find("MS-0410"));
}

// --- Проживание ---

TEST(MealPlanTest, TotalForDaysAndPersons) {
    const MealPlan plan(MealType::Breakfast, Money::fromMajor(150, "RUB"), false);
    EXPECT_EQ(Money::fromMajor(1500, "RUB"), plan.totalFor(5, 2));
    EXPECT_FALSE(plan.isIncluded());
}

TEST(RoomTest, BooksAndReleases) {
    Room room("201", RoomType::Standard, 2, Money::fromMajor(5000, "RUB"), {"кондиционер"});
    EXPECT_TRUE(room.isAvailable());
    EXPECT_TRUE(room.fitsGuests(2));
    EXPECT_FALSE(room.fitsGuests(3));
    EXPECT_TRUE(room.hasAmenity("кондиционер"));

    room.book();
    EXPECT_FALSE(room.isAvailable());
    EXPECT_THROW(room.book(), RoomNotAvailableException);
    room.release();
    EXPECT_TRUE(room.isAvailable());
}

TEST(RoomTest, PriceForNights) {
    const Room room("201", RoomType::Standard, 2, Money::fromMajor(5000, "RUB"), {});
    EXPECT_EQ(Money::fromMajor(15000, "RUB"), room.priceForNights(3));
}

TEST(HotelTest, StarRatingIsLimited) {
    const Address address = testdata::makeHotelAddress();
    EXPECT_THROW(Hotel("Пентхаус", 6, address), InvalidTourDataException);
    EXPECT_THROW(Hotel("Сарай", 0, address), InvalidTourDataException);
    EXPECT_EQ("4*", Hotel("Лагуна Бич", 4, address).starCategory());
}

TEST(HotelTest, FindsAndBooksFreeRooms) {
    testdata::TourWorld world;
    Hotel& hotel = world.hotel;
    EXPECT_EQ(3, hotel.freeRoomsCount());

    EXPECT_EQ("201", hotel.bookFreeRoom(2));   // первый подходящий стандарт
    EXPECT_EQ("301", hotel.bookFreeRoom(3));   // только семейный вмещает троих
    EXPECT_THROW(hotel.bookFreeRoom(5), RoomNotAvailableException);
    EXPECT_EQ(1, hotel.freeRoomsCount());

    hotel.releaseRoom("301");
    EXPECT_EQ(2, hotel.freeRoomsCount());
}

TEST(HotelTest, GuestRatingsAverage) {
    testdata::TourWorld world;
    Hotel& hotel = world.hotel;
    EXPECT_DOUBLE_EQ(0.0, hotel.averageRating());
    hotel.addRating(5);
    hotel.addRating(4);
    EXPECT_DOUBLE_EQ(4.5, hotel.averageRating());
    EXPECT_THROW(hotel.addRating(0), InvalidReviewDataException);
    EXPECT_THROW(hotel.addRating(6), InvalidReviewDataException);
}

// --- Трансферы и экскурсии ---

TEST(TransferTest, ReservesSeatsWithinCapacity) {
    const Address from = testdata::makeHotelAddress();
    const Address to("Египет", "Хургада", "аэропорт", "терминал 2", "", "84551");
    Transfer transfer(TransferType::Group, from, to, "Mercedes Sprinter",
                      Money::fromMajor(800, "RUB"), 20);
    EXPECT_EQ(20, transfer.freeSeatsCount());
    EXPECT_FALSE(transfer.isPrivate());

    transfer.reserveSeats(5);
    EXPECT_EQ(15, transfer.freeSeatsCount());
    EXPECT_THROW(transfer.reserveSeats(0), TransferFullException);
    EXPECT_THROW(transfer.reserveSeats(16), TransferFullException);
    EXPECT_EQ(Money::fromMajor(3200, "RUB"), transfer.priceForGroup(4));
}

TEST(ExcursionTest, DurationIsLimited) {
    const City city = testdata::makeHurghada();
    const Money price = Money::fromMajor(3500, "RUB");
    EXPECT_THROW(Excursion("Пираты", city, nullptr, Date(2027, 5, 3), 3, price, 15, "коротко"),
                 InvalidTourDataException);
    EXPECT_THROW(Excursion("Пираты", city, nullptr, Date(2027, 5, 3), 13, price, 15, "долго"),
                 InvalidTourDataException);
    EXPECT_NO_THROW(Excursion("Пираты", city, nullptr, Date(2027, 5, 3), 4, price, 15, "морская прогулка"));
}

TEST(ExcursionTest, ReservesAndReleasesGroupSlots) {
    const City city = testdata::makeHurghada();
    Excursion excursion("Пираты", city, nullptr, Date(2027, 5, 3), 4,
                        Money::fromMajor(3500, "RUB"), 15, "морская прогулка");
    EXPECT_TRUE(excursion.hasFreeSlots(15));
    EXPECT_FALSE(excursion.hasFreeSlots(16));

    excursion.reservePlaces(14);
    EXPECT_EQ(14, excursion.bookedParticipants());
    EXPECT_THROW(excursion.reservePlaces(2), ExcursionFullException);
    excursion.reservePlaces(1);  // последнее место
    EXPECT_THROW(excursion.reservePlaces(1), ExcursionFullException);

    excursion.releasePlaces(15);
    EXPECT_EQ(0, excursion.bookedParticipants());
}

TEST(ExcursionTest, GuideIsBookedForTheDay) {
    testdata::TourWorld world;
    Guide guide("Омар", "Хассан", Date(1988, 7, 12),
                ContactInfo("omar@guide.eg", "+201001234567"),
                {"русский", "английский"}, 12, Money::fromMajor(4000, "RUB"));
    const City city = testdata::makeHurghada();
    const Date day(2027, 5, 3);
    Excursion first("Пираты", city, &guide, day, 4, Money::fromMajor(3500, "RUB"), 15, "прогулка");
    EXPECT_EQ("Омар Хассан", first.guideName());
    EXPECT_TRUE(first.isGuidedBy(&guide));
    EXPECT_TRUE(first.isOnDate(day));

    // Дата уже занята у гида, вторая экскурсия в тот же день невозможна
    EXPECT_THROW(Excursion("Ночь в пустыне", city, &guide, day, 5,
                           Money::fromMajor(5000, "RUB"), 10, "джипы"),
                 InvalidTourDataException);
}

TEST(ExcursionTest, GuideNameWithoutGuide) {
    const Excursion excursion("Самостоятельно", testdata::makeHurghada(), nullptr,
                              Date(2027, 5, 3), 4, Money::fromMajor(1000, "RUB"), 10, "прогулка");
    EXPECT_EQ("гид не назначен", excursion.guideName());
}

// --- Страховка ---

namespace {

Insurance makeInsurance() {
    return Insurance("Ингосстрах", Money::fromMajor(3000000, "RUB"),
                     Money::fromMajor(150, "RUB"), true, true, false);
}

}  // namespace

TEST(InsuranceTest, EstimatePriceAppliesAgeFactor) {
    const Insurance insurance = makeInsurance();  // 150 руб в день на человека
    EXPECT_EQ(Money::fromMajor(2100, "RUB"), insurance.estimatePrice(2, 7, 30));   // 150*7*2
    EXPECT_EQ(Money::fromMajor(1680, "RUB"), insurance.estimatePrice(2, 7, 10));   // детский 0.8
    EXPECT_EQ(Money::fromMajor(3150, "RUB"), insurance.estimatePrice(2, 7, 65));   // пожилой 1.5
}

TEST(InsuranceTest, RejectsZeroDays) {
    EXPECT_THROW(makeInsurance().estimatePrice(1, 0, 30), InvalidTourDataException);
}

TEST(InsuranceTest, CoverageFlags) {
    const Insurance insurance = makeInsurance();
    EXPECT_TRUE(insurance.covers(true, true, false));   // медицина и багаж есть
    EXPECT_FALSE(insurance.covers(true, true, true));   // отмены поездки нет
    EXPECT_EQ("медицина, багаж", insurance.coverageDescription());
}

TEST(InsuranceTest, IssuesPolicyForHolder) {
    const Insurance insurance = makeInsurance();
    const InsurancePolicy policy = insurance.issuePolicy(
        "Иван Петров", Date(2027, 5, 1), 7, 36, "INS-0001");
    EXPECT_EQ("INS-0001", policy.number());
    EXPECT_TRUE(policy.isActiveAt(Date(2027, 5, 1)));   // первый день включён
    EXPECT_TRUE(policy.isActiveAt(Date(2027, 5, 7)));   // последний день включён
    EXPECT_FALSE(policy.isActiveAt(Date(2027, 5, 8)));
    EXPECT_EQ(Money::fromMajor(1050, "RUB"), policy.pricePaid());  // 150 * 7 дней
}

TEST(InsurancePolicyTest, TerminateCutsValidity) {
    const Insurance insurance = makeInsurance();
    InsurancePolicy policy = insurance.issuePolicy("Иван Петров", Date(2027, 5, 1), 7, 36, "INS-0002");
    policy.terminate(Date(2027, 5, 3));
    EXPECT_FALSE(policy.isActiveAt(Date(2027, 5, 5)));
    EXPECT_TRUE(policy.isActiveAt(Date(2027, 5, 3)));
}

// --- Визовая заявка ---

TEST(VisaApplicationTest, LifecycleFromDraftToDecision) {
    VisaApplication visa("Египет", "Иван Петров", "7500123456");
    EXPECT_EQ(VisaStatus::Draft, visa.status());
    EXPECT_FALSE(visa.isProcessed());

    visa.submit(Date(2026, 11, 25));
    EXPECT_EQ(VisaStatus::Submitted, visa.status());
    EXPECT_THROW(visa.submit(Date(2026, 12, 1)), TravelException);  // повторно подать нельзя

    visa.approve("виза на 30 дней");
    EXPECT_EQ(VisaStatus::Approved, visa.status());
    EXPECT_TRUE(visa.isProcessed());
    EXPECT_THROW(visa.reject("передумали"), TravelException);  // решение уже принято
}

TEST(VisaApplicationTest, RejectionPath) {
    VisaApplication visa("Египет", "Иван Петров", "7500123456");
    visa.submit(Date(2026, 11, 25));
    visa.reject("не хватает документов");
    EXPECT_EQ(VisaStatus::Rejected, visa.status());
    EXPECT_TRUE(visa.isProcessed());
}

TEST(VisaApplicationTest, DecisionRequiresSubmission) {
    VisaApplication visa("Египет", "Иван Петров", "7500123456");
    EXPECT_THROW(visa.approve("нельзя"), TravelException);
    EXPECT_THROW(visa.reject("нельзя"), TravelException);
}

TEST(VisaApplicationTest, WaitingDaysAndOverdue) {
    VisaApplication visa("Египет", "Иван Петров", "7500123456");
    EXPECT_EQ(0, visa.waitingDaysAt(Date(2026, 12, 25)));  // черновик не ждёт

    visa.submit(Date(2026, 11, 25));
    EXPECT_EQ(30, visa.waitingDaysAt(Date(2026, 12, 25)));
    EXPECT_FALSE(visa.isOverdueAt(Date(2026, 12, 25)));    // ровно 30 дней - не просрочка
    EXPECT_EQ(31, visa.waitingDaysAt(Date(2026, 12, 26)));
    EXPECT_TRUE(visa.isOverdueAt(Date(2026, 12, 26)));
}

// --- Тур ---

namespace {

class TourFixture : public ::testing::Test {
protected:
    testdata::TourWorld world;
    Flight flight{world.makeFlight()};
};

}  // namespace

TEST_F(TourFixture, ValidatesConstructorArguments) {
    const testdata::TourWorld& w = world;
    EXPECT_THROW(Tour("TR-02", "Пустой", w.hurghada, w.departure, 7, w.basePrice, 0,
                      nullptr, nullptr, w.itinerary, w.meals),
                 InvalidTourDataException);  // мест нет
    EXPECT_THROW(Tour("TR-02", "Огромная группа", w.hurghada, w.departure, 7, w.basePrice, 51,
                      nullptr, nullptr, w.itinerary, w.meals),
                 InvalidTourDataException);  // больше максимума группы
    EXPECT_THROW(Tour("TR-02", "Без ночей", w.hurghada, w.departure, 0, w.basePrice, 20,
                      nullptr, nullptr, w.itinerary, w.meals),
                 InvalidTourDataException);  // ночей нет
    EXPECT_THROW(Tour("TR-02", "Бесплатный", w.hurghada, w.departure, 7, Money(0, "RUB"), 20,
                      nullptr, nullptr, w.itinerary, w.meals),
                 InvalidTourDataException);  // цена нулевая
    EXPECT_NO_THROW(Tour("TR-02", "Нормальный", w.hurghada, w.departure, 7, w.basePrice, 20,
                         nullptr, nullptr, w.itinerary, w.meals));
}

TEST_F(TourFixture, OpensSalesWithFreeSeats) {
    Tour tour = world.makeTour(&world.hotel, &flight);
    EXPECT_EQ(TourStatus::OpenForSale, tour.status());
    EXPECT_EQ(20, tour.freeSeats());
    EXPECT_TRUE(tour.isAvailable());
}

TEST_F(TourFixture, ReturnDateIsDeparturePlusNights) {
    const Tour tour = world.makeTour(&world.hotel, &flight);
    EXPECT_EQ(Date(2027, 5, 8), tour.returnDate());  // вылет 1 мая + 7 ночей
}

TEST_F(TourFixture, ReservesAndReleasesSeats) {
    Tour tour = world.makeTour(&world.hotel, &flight);
    tour.reserveSeats(5);
    EXPECT_EQ(15, tour.freeSeats());
    EXPECT_THROW(tour.reserveSeats(16), TourNotAvailableException);
    tour.releaseSeats(5);
    EXPECT_EQ(20, tour.freeSeats());
    tour.releaseSeats(99);  // лишнее возвращение не уводит счётчик в минус
    EXPECT_EQ(20, tour.freeSeats());
}

TEST_F(TourFixture, ClosedTourStaysUnavailable) {
    Tour tour = world.makeTour(&world.hotel, &flight);
    tour.closeSales();
    EXPECT_THROW(tour.reserveSeats(1), TourNotAvailableException);
    EXPECT_FALSE(tour.isAvailable());
    tour.openSales();
    EXPECT_TRUE(tour.isAvailable());
}

TEST_F(TourFixture, HotelInfoComesFromAttachedHotel) {
    const Tour withHotel = world.makeTour(&world.hotel, &flight);
    const Tour bare = world.makeTour();
    EXPECT_EQ(4, withHotel.hotelStars());
    EXPECT_EQ(0, bare.hotelStars());
    EXPECT_DOUBLE_EQ(0.0, bare.hotelRating());

    world.hotel.addRating(5);
    EXPECT_DOUBLE_EQ(5.0, withHotel.hotel()->averageRating());
    EXPECT_DOUBLE_EQ(5.0, withHotel.hotelRating());
}

TEST_F(TourFixture, IncludedExcursionsAndTransfers) {
    Tour tour = world.makeTour(&world.hotel, &flight);
    Excursion excursion("Пираты", world.hurghada, nullptr, Date(2027, 5, 3), 4,
                        Money::fromMajor(3500, "RUB"), 1, "морская прогулка");
    tour.addIncludedExcursion(excursion);
    EXPECT_TRUE(tour.hasIncludedExcursions());

    excursion.reservePlaces(1);  // места кончились
    Excursion full("Полная", world.hurghada, nullptr, Date(2027, 5, 4), 4,
                   Money::fromMajor(100, "RUB"), 1, "тест");
    full.reservePlaces(1);
    EXPECT_THROW(tour.addIncludedExcursion(full), ExcursionFullException);

    const Address address = testdata::makeHotelAddress();
    tour.addTransfer(Transfer(TransferType::Private, address, address, "Sedan",
                              Money::fromMajor(1000, "RUB"), 3));
    EXPECT_NE(std::string::npos, tour.describeFull().find("Sedan"));
    EXPECT_NE(std::string::npos, tour.describe().find("TR-01"));
}

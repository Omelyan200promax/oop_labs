// Тесты бронирования: участники поездки, само бронирование, менеджер,
// поисковый движок и путёвка.

#include "booking/Booking.hpp"
#include "booking/BookingManager.hpp"
#include "booking/SearchEngine.hpp"
#include "booking/TravelVoucher.hpp"
#include "catalog/Services.hpp"
#include "core/Exceptions.hpp"
#include "core/Money.hpp"
#include "finance/Pricing.hpp"
#include "people/Person.hpp"

#include <gtest/gtest.h>

#include "TestData.hpp"

using namespace travel;

// --- Участник поездки ---

TEST(BookingParticipantTest, AgeAndAdulthoodOnDepartureDate) {
    const BookingParticipant adult("Иван Петров", Date(1990, 6, 15), "7500123456");
    const BookingParticipant child("Малыш Петров", Date(2015, 3, 10), "7500654321");

    EXPECT_EQ(36, adult.ageAt(Date(2027, 5, 1)));
    EXPECT_TRUE(adult.isAdultOn(Date(2027, 5, 1)));

    EXPECT_EQ(12, child.ageAt(Date(2027, 5, 1)));
    EXPECT_FALSE(child.isAdultOn(Date(2027, 5, 1)));
    EXPECT_TRUE(child.isAdultOn(Date(2033, 3, 11)));  // к вылету вырастет
}

TEST(BookingParticipantTest, DescribeShowsNameAgePassport) {
    const BookingParticipant participant("Иван Петров", Date(1990, 6, 15), "7500123456");
    const std::string text = participant.describe(Date(2027, 5, 1));
    EXPECT_NE(std::string::npos, text.find("Иван Петров"));
    EXPECT_NE(std::string::npos, text.find("36"));
    EXPECT_NE(std::string::npos, text.find("7500123456"));
}

// --- Бронирование ---

namespace {

class BookingFixture : public ::testing::Test {
protected:
    testdata::TourWorld world;
    Flight flight;
    Tour tour;
    Customer customer;
    SeasonPricing season;
    PriceCalculator calculator{season};

    BookingFixture()
        : flight(world.makeFlight()),
          tour(world.makeTour(&world.hotel, &flight)),
          customer(testdata::makeCustomer()) {
    }
};

}  // namespace

TEST_F(BookingFixture, CalculatesTotalForTwoAdults) {
    // Майский вылет: сезонный коэффициент 1.0, база 100 000, взрослых двое
    Booking booking("BR-0001", &customer, &tour, nullptr, world.makeTwoAdults(),
                    Date(2026, 12, 1));
    booking.recalculateTotal(calculator);
    EXPECT_EQ(Money::fromMajor(200000, "RUB"), booking.totalPrice());
    EXPECT_EQ(2, booking.adultsCount());
    EXPECT_EQ(0, booking.childrenCount());
}

TEST_F(BookingFixture, AddParticipantReservesTourSeat) {
    Booking booking("BR-0001", &customer, &tour, nullptr, world.makeTwoAdults(),
                    Date(2026, 12, 1));
    EXPECT_EQ(20, tour.freeSeats());  // конструктор места не занимает
    booking.addParticipant(BookingParticipant("Малыш Петров", Date(2015, 3, 10), "7500999888"));
    EXPECT_EQ(3, booking.participantCount());
    EXPECT_EQ(19, tour.freeSeats());
}

TEST_F(BookingFixture, BookHotelRoomAndFlightSeats) {
    Booking booking("BR-0001", &customer, &tour, nullptr, world.makeTwoAdults(),
                    Date(2026, 12, 1));
    booking.bookHotelRoom();
    EXPECT_EQ("201", booking.roomNumber());
    booking.reserveFlightSeats(2);
    EXPECT_EQ(66, flight.freeSeatsCount());
}

TEST_F(BookingFixture, RequiresHotelAndFlight) {
    Tour bareTour = world.makeTour();  // без отеля и перелёта
    Booking booking("BR-0001", &customer, &bareTour, nullptr, world.makeTwoAdults(),
                    Date(2026, 12, 1));
    EXPECT_THROW(booking.bookHotelRoom(), InvalidBookingDataException);
    EXPECT_THROW(booking.reserveFlightSeats(1), InvalidBookingDataException);
}

TEST_F(BookingFixture, ConfirmNeedsAdultsInGroup) {
    Booking empty("BR-0001", &customer, &tour, nullptr, {}, Date(2026, 12, 1));
    EXPECT_THROW(empty.confirm(), InvalidBookingDataException);  // группа пуста

    Booking kidsOnly("BR-0002", &customer, &tour, nullptr,
                     {BookingParticipant("Малыш Петров", Date(2015, 3, 10), "7500999888")},
                     Date(2026, 12, 1));
    EXPECT_THROW(kidsOnly.confirm(), InvalidBookingDataException);  // нет взрослых

    Booking normal("BR-0003", &customer, &tour, nullptr, world.makeTwoAdults(),
                   Date(2026, 12, 1));
    normal.confirm();
    EXPECT_EQ(BookingStatus::Confirmed, normal.status());
    EXPECT_THROW(normal.confirm(), InvalidBookingDataException);  // дважды подтверждать нельзя
}

TEST_F(BookingFixture, PaymentAcceptedOnlyAfterConfirmation) {
    Booking booking("BR-0001", &customer, &tour, nullptr, world.makeTwoAdults(),
                    Date(2026, 12, 1));
    booking.recalculateTotal(calculator);
    EXPECT_THROW(booking.registerPayment(Money::fromMajor(1, "RUB")),
                 InvalidBookingDataException);  // ещё новая заявка

    booking.confirm();
    booking.registerPayment(Money::fromMajor(50000, "RUB"));   // частичная оплата
    EXPECT_EQ(BookingStatus::Confirmed, booking.status());
    EXPECT_FALSE(booking.isFullyPaid());

    booking.registerPayment(Money::fromMajor(150000, "RUB"));  // доплата до полной
    EXPECT_EQ(BookingStatus::Paid, booking.status());
    EXPECT_TRUE(booking.isFullyPaid());
}

TEST_F(BookingFixture, PromoCodeAndInsuranceChangeTotal) {
    Booking booking("BR-0001", &customer, &tour, nullptr, world.makeTwoAdults(),
                    Date(2026, 12, 1));
    booking.recalculateTotal(calculator);
    EXPECT_EQ(Money::fromMajor(200000, "RUB"), booking.totalPrice());

    // Страховка на 7 дней по тарифу 150 руб в день
    const Insurance insurance("Ингосстрах", Money::fromMajor(3000000, "RUB"),
                              Money::fromMajor(150, "RUB"), true, true, false);
    booking.attachInsurance(
        insurance.issuePolicy("Иван Петров", Date(2027, 5, 1), 7, 36, "INS-0001"));
    booking.recalculateTotal(calculator);
    EXPECT_EQ(Money::fromMajor(201050, "RUB"), booking.totalPrice());

    // Промокод на 10% применяется поверх страховки
    PromoCode promo("ЛЕТО2027", 10, Date(2026, 1, 1), Date(2027, 12, 31), 1);
    booking.applyPromoCode(promo, Date(2026, 12, 1));
    booking.recalculateTotal(calculator);
    EXPECT_EQ(Money::fromMajor(180945, "RUB"), booking.totalPrice());
}

TEST_F(BookingFixture, ExtraExcursionAddsTickets) {
    Booking booking("BR-0001", &customer, &tour, nullptr, world.makeTwoAdults(),
                    Date(2026, 12, 1));
    Excursion excursion("Пираты", world.hurghada, nullptr, Date(2027, 5, 3), 4,
                        Money::fromMajor(3500, "RUB"), 15, "морская прогулка");
    booking.addExtraExcursion(excursion, 2);
    booking.recalculateTotal(calculator);
    EXPECT_EQ(Money::fromMajor(207000, "RUB"), booking.totalPrice());  // + 2 билета

    EXPECT_THROW(booking.addExtraExcursion(excursion, 14), ExcursionFullException);  // 2 + 14 > 15
}

TEST_F(BookingFixture, CancelReleasesAllResources) {
    // Бронирование создаём через менеджер: он занимает место в туре на каждого участника
    BookingManager manager;
    Booking& booking = manager.createBooking(&customer, &tour, world.makeTwoAdults(), nullptr,
                                             calculator, Date(2026, 12, 1));
    booking.bookHotelRoom();
    booking.reserveFlightSeats(2);
    Excursion excursion("Пираты", world.hurghada, nullptr, Date(2027, 5, 3), 4,
                        Money::fromMajor(3500, "RUB"), 15, "морская прогулка");
    booking.addExtraExcursion(excursion, 2);

    EXPECT_EQ(18, tour.freeSeats());
    EXPECT_EQ(2, world.hotel.freeRoomsCount());
    EXPECT_EQ(66, flight.freeSeatsCount());
    EXPECT_EQ(2, excursion.bookedParticipants());

    booking.cancel("планы изменились");
    EXPECT_EQ(BookingStatus::Cancelled, booking.status());
    EXPECT_EQ(20, tour.freeSeats());
    EXPECT_EQ(3, world.hotel.freeRoomsCount());
    EXPECT_EQ(68, flight.freeSeatsCount());
    EXPECT_EQ(0, excursion.bookedParticipants());

    EXPECT_THROW(booking.cancel("ещё раз"), InvalidBookingDataException);  // уже закрыто
}

TEST_F(BookingFixture, CompletionRequiresPaidStatus) {
    Booking booking("BR-0001", &customer, &tour, nullptr, world.makeTwoAdults(),
                    Date(2026, 12, 1));
    booking.recalculateTotal(calculator);
    EXPECT_THROW(booking.markCompleted(), InvalidBookingDataException);  // ещё новая заявка
    booking.confirm();
    booking.registerPayment(booking.totalPrice());
    booking.markCompleted();
    EXPECT_EQ(BookingStatus::Completed, booking.status());
}

// --- Менеджер бронирований ---

TEST_F(BookingFixture, ManagerNumbersAndReservesSeats) {
    BookingManager manager;
    Booking& first = manager.createBooking(&customer, &tour, world.makeTwoAdults(), nullptr,
                                           calculator, Date(2026, 12, 1));
    Booking& second = manager.createBooking(&customer, &tour, world.makeTwoAdults(), nullptr,
                                            calculator, Date(2026, 12, 2));
    EXPECT_EQ("BR-0001", first.number());
    EXPECT_EQ("BR-0002", second.number());
    EXPECT_EQ(2, manager.bookingsCount());
    EXPECT_EQ(16, tour.freeSeats());
    EXPECT_EQ(Money::fromMajor(200000, "RUB"), first.totalPrice());
}

TEST_F(BookingFixture, ManagerRejectsEmptyGroupAndShortPassport) {
    BookingManager manager;
    EXPECT_THROW(manager.createBooking(&customer, &tour, {}, nullptr, calculator,
                                       Date(2026, 12, 1)),
                 InvalidBookingDataException);

    Customer expiring("Сергей", "Коротков", Date(1990, 1, 1),
                       ContactInfo("sergey@mail.ru", "+79161234568"),
                       Passport("7500999888", "Сергей Коротков", "Россия",
                                Date(2020, 1, 1), Date(2027, 6, 1)),
                       Date(2026, 12, 1), "TU-0099");
    // Паспорт истекает через 24 дня после возвращения, а нужно 180
    EXPECT_THROW(manager.createBooking(&expiring, &tour, world.makeTwoAdults(), nullptr,
                                       calculator, Date(2026, 12, 1)),
                 InvalidBookingDataException);
}

TEST_F(BookingFixture, ManagerRegistersSaleForAgent) {
    BookingManager manager;
    Agent agent("Анна", "Смирнова", Date(1995, 3, 20),
                ContactInfo("anna@agency.ru", "+79160000001"), "EMP-001",
                Date(2020, 3, 10), 10);
    manager.createBooking(&customer, &tour, world.makeTwoAdults(), &agent, calculator,
                          Date(2026, 12, 1));
    EXPECT_EQ(Money::fromMajor(200000, "RUB"), agent.totalSales());
}

TEST_F(BookingFixture, FindBookingThrowsWhenUnknown) {
    BookingManager manager;
    EXPECT_THROW(static_cast<void>(manager.findBooking("BR-9999")), BookingNotFoundException);
    EXPECT_THROW(static_cast<void>(manager.confirmBooking("BR-9999")), BookingNotFoundException);
    EXPECT_THROW(static_cast<void>(manager.cancelBooking("BR-9999", "нет", Date(2026, 12, 1))),
                 BookingNotFoundException);
}

TEST_F(BookingFixture, CancelBookingRefundsByTourPolicy) {
    BookingManager manager;
    Booking& booking = manager.createBooking(&customer, &tour, world.makeTwoAdults(), nullptr,
                                             calculator, Date(2026, 12, 1));
    booking.confirm();
    booking.registerPayment(booking.totalPrice());

    // За 20 дней до выезда отмена бесплатная
    const Money full = manager.cancelBooking("BR-0001", "форс-мажор", Date(2027, 4, 11));
    EXPECT_EQ(Money::fromMajor(200000, "RUB"), full);
    EXPECT_EQ(BookingStatus::Cancelled, booking.status());
}

TEST_F(BookingFixture, CancelBookingCloserToDepartureKeepsPenalty) {
    BookingManager manager;
    Booking& booking = manager.createBooking(&customer, &tour, world.makeTwoAdults(), nullptr,
                                             calculator, Date(2026, 12, 1));
    booking.confirm();
    booking.registerPayment(booking.totalPrice());

    // За 3 дня до выезда штраф 10% + 11 * 5% = 65%, возврат 35%
    const Money refunded = manager.cancelBooking("BR-0001", "опоздал", Date(2027, 4, 28));
    EXPECT_EQ(Money::fromMajor(70000, "RUB"), refunded);

    // В день выезда действует максимальный штраф 90%
    Booking& second = manager.createBooking(&customer, &tour, world.makeTwoAdults(), nullptr,
                                            calculator, Date(2026, 12, 2));
    second.confirm();
    second.registerPayment(second.totalPrice());
    const Money lastDay = manager.cancelBooking("BR-0002", "передумал", Date(2027, 5, 1));
    EXPECT_EQ(Money::fromMajor(20000, "RUB"), lastDay);
}

TEST_F(BookingFixture, BookingsOfCustomerAndStatusCounts) {
    BookingManager manager;
    Booking& first = manager.createBooking(&customer, &tour, world.makeTwoAdults(), nullptr,
                                           calculator, Date(2026, 12, 1));
    Booking& second = manager.createBooking(&customer, &tour, world.makeTwoAdults(), nullptr,
                                            calculator, Date(2026, 12, 2));

    EXPECT_EQ(2, static_cast<int>(manager.bookingsOfCustomer(&customer).size()));

    manager.confirmBooking(first.number());
    EXPECT_EQ(1, manager.countByStatus(BookingStatus::New));
    EXPECT_EQ(1, manager.countByStatus(BookingStatus::Confirmed));

    first.registerPayment(first.totalPrice());
    EXPECT_EQ(BookingStatus::Paid, first.status());
    EXPECT_EQ(Money::fromMajor(200000, "RUB"), manager.paidRevenue());  // только оплаченные

    manager.markBookingCompleted(first.number());
    EXPECT_EQ(BookingStatus::Completed, first.status());
    // Завершить неотправленную заявку нельзя
    EXPECT_THROW(static_cast<void>(manager.markBookingCompleted(second.number())),
                 InvalidBookingDataException);
}

// --- Поиск туров ---

namespace {

class SearchFixture : public ::testing::Test {
protected:
    testdata::TourWorld world;
    Tour cheap{"TR-10", "Эконом", world.hurghada, Date(2027, 6, 1), 5,
               Money::fromMajor(50000, "RUB"), 20, nullptr, nullptr, world.itinerary, world.meals};
    Tour middle{"TR-11", "Стандарт", world.hurghada, Date(2027, 6, 5), 7,
                Money::fromMajor(100000, "RUB"), 20, &world.hotel, nullptr, world.itinerary,
                world.meals};
    Tour premium{"TR-12", "Премиум", world.hurghada, Date(2027, 7, 10), 10,
                 Money::fromMajor(150000, "RUB"), 20, &world.hotel, nullptr, world.itinerary,
                 world.meals};

    std::vector<Tour*> catalog() { return {&cheap, &middle, &premium}; }
};

}  // namespace

TEST_F(SearchFixture, FilterValidatesBoundaries) {
    SearchFilter filter;
    EXPECT_THROW(filter.setNightsRange(5, 3), InvalidTourDataException);   // минимум больше
    EXPECT_THROW(filter.setNightsRange(0, 31), InvalidTourDataException);  // выше максимума
    EXPECT_NO_THROW(filter.setNightsRange(0, 30));
    EXPECT_THROW(filter.setMinHotelStars(6), InvalidTourDataException);
    EXPECT_THROW(filter.setMinHotelStars(0), InvalidTourDataException);
}

TEST_F(SearchFixture, FilterMatchesPriceAndCity) {
    SearchFilter filter;
    filter.setPriceLimit(Money::fromMajor(120000, "RUB"));
    EXPECT_FALSE(filter.matches(premium));
    EXPECT_TRUE(filter.matches(middle));

    SearchFilter cityFilter;
    cityFilter.setCity("Сочи");
    EXPECT_FALSE(cityFilter.matches(cheap));  // Хургада не проходит по городу
    cityFilter.setCity("Хургада");
    EXPECT_TRUE(cityFilter.matches(cheap));
}

TEST_F(SearchFixture, FilterMatchesNightsStarsAndDates) {
    SearchFilter nights;
    nights.setNightsRange(6, 8);
    EXPECT_TRUE(nights.matches(middle));
    EXPECT_FALSE(nights.matches(cheap));
    EXPECT_FALSE(nights.matches(premium));

    SearchFilter stars;
    stars.setMinHotelStars(4);
    EXPECT_FALSE(stars.matches(cheap));   // без отеля тур не проходит
    EXPECT_TRUE(stars.matches(middle));

    SearchFilter window;
    window.setDepartureWindow(DateRange(Date(2027, 5, 1), Date(2027, 5, 31)));
    EXPECT_FALSE(window.matches(cheap));  // вылет 1 июня вне окна
    window.setDepartureWindow(DateRange(Date(2027, 6, 1), Date(2027, 6, 30)));
    EXPECT_TRUE(window.matches(middle));
}

TEST_F(SearchFixture, EngineSortsByPriceAndSkipsUnavailable) {
    TourSearchEngine engine;
    SearchFilter filter;
    std::vector<Tour*> found = engine.search(catalog(), filter);
    ASSERT_EQ(3u, found.size());
    EXPECT_EQ("TR-10", found[0]->number());  // сначала дешёвые
    EXPECT_EQ("TR-12", found[2]->number());

    cheap.closeSales();  // закрытый тур не показывается
    found = engine.search(catalog(), filter);
    ASSERT_EQ(2u, found.size());
    EXPECT_EQ("TR-11", found[0]->number());

    premium.reserveSeats(20);  // распроданный тур тоже исчезает из поиска
    found = engine.search(catalog(), filter);
    ASSERT_EQ(1u, found.size());
    EXPECT_EQ("TR-11", found[0]->number());
}

TEST_F(SearchFixture, EngineLimitsResults) {
    TourSearchEngine engine;
    engine.setResultsLimit(2);
    const std::vector<Tour*> found = engine.search(catalog(), SearchFilter());
    ASSERT_EQ(2u, found.size());
    EXPECT_THROW(engine.setResultsLimit(0), InvalidTourDataException);
}

TEST_F(SearchFixture, CheapestAvailableTour) {
    TourSearchEngine engine;
    EXPECT_EQ(&cheap, engine.cheapest(catalog()));
    cheap.closeSales();
    EXPECT_EQ(&middle, engine.cheapest(catalog()));
}

// --- Путёвка ---

namespace {

Booking& makePaidBooking(BookingManager& manager, Customer& customer, Tour& tour,
                         const PriceCalculator& calculator, const testdata::TourWorld& world) {
    Booking& booking = manager.createBooking(&customer, &tour, world.makeTwoAdults(), nullptr,
                                             calculator, Date(2026, 12, 1));
    booking.confirm();
    booking.registerPayment(booking.totalPrice());
    return booking;
}

}  // namespace

TEST_F(BookingFixture, VoucherOnlyForPaidBooking) {
    BookingManager manager;
    Booking& unpaid = manager.createBooking(&customer, &tour, world.makeTwoAdults(), nullptr,
                                            calculator, Date(2026, 12, 1));
    unpaid.recalculateTotal(calculator);
    EXPECT_THROW(TravelVoucher("VOU-0001", &unpaid, Date(2026, 12, 25)),
                 InvalidBookingDataException);
    EXPECT_THROW(TravelVoucher("VOU-0001", nullptr, Date(2026, 12, 25)),
                 InvalidBookingDataException);

    Booking& paid = makePaidBooking(manager, customer, tour, calculator, world);
    const TravelVoucher voucher("VOU-0001", &paid, Date(2026, 12, 25));
    EXPECT_EQ("VOU-0001", voucher.number());
    EXPECT_EQ(&paid, voucher.booking());
}

TEST_F(BookingFixture, VoucherValidForYearAndMarkedUsed) {
    BookingManager manager;
    Booking& paid = makePaidBooking(manager, customer, tour, calculator, world);
    TravelVoucher voucher("VOU-0001", &paid, Date(2026, 12, 25));

    EXPECT_TRUE(voucher.isValidAt(Date(2027, 12, 25)));   // ровно год
    EXPECT_FALSE(voucher.isValidAt(Date(2027, 12, 26)));  // потом истекает

    voucher.markUsedAt(Date(2027, 5, 2));
    EXPECT_FALSE(voucher.isValidAt(Date(2027, 5, 3)));  // использованная путёвка не действует

    TravelVoucher expired("VOU-0002", &paid, Date(2026, 12, 25));
    EXPECT_THROW(expired.markUsedAt(Date(2028, 1, 1)), InvalidBookingDataException);
    EXPECT_NE(std::string::npos, voucher.describe().find(paid.number()));
}

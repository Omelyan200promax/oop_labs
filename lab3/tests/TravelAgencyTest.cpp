// Сквозные тесты фасада: полное путешествие клиента по системе —
// от регистрации до возврата средств, через все службы агентства.

#include "TravelAgency.hpp"
#include "catalog/Tour.hpp"
#include "core/Exceptions.hpp"
#include "core/Money.hpp"
#include "people/Person.hpp"

#include <gtest/gtest.h>

#include "TestData.hpp"

using namespace travel;

namespace {

class AgencyFixture : public ::testing::Test {
protected:
    testdata::TourWorld world;
    TravelAgency agency{"Кругосветка"};
    CreditCard card{"4111111111111111", "Иван Петров", 12, 2029, "123",
                    Money::fromMajor(500000, "RUB")};
    Customer* customer = nullptr;
    Tour* tour = nullptr;
    Hotel* hotel = nullptr;
    Flight* flight = nullptr;
    Agent* agent = nullptr;
    Insurance* insurance = nullptr;

    void SetUp() override {
        agency.registerNotificationTemplate(NotificationTemplate(
            NotificationService::BOOKING_CONFIRMED_CODE, "Бронирование подтверждено",
            "Здравствуйте, {name}! Ваша заявка подтверждена."));
        agency.registerNotificationTemplate(NotificationTemplate(
            NotificationService::PAYMENT_RECEIVED_CODE, "Оплата получена",
            "Здравствуйте, {name}! Оплата получена."));
        agency.registerNotificationTemplate(NotificationTemplate(
            NotificationService::REFUND_ISSUED_CODE, "Возврат оформлен",
            "Здравствуйте, {name}! Возврат оформлен."));
        agency.registerNotificationTemplate(NotificationTemplate(
            NotificationService::PROMO_ANNOUNCEMENT_CODE, "Горящая акция",
            "Здравствуйте, {name}! Новые скидки сезона."));

        flight = agency.addFlight("MS-0410", world.airline, world.aircraft, &world.dme,
                                  &world.hrg, Date(2027, 5, 1), 9, Date(2027, 5, 1), 14,
                                  Money::fromMajor(20000, "RUB"), 20);
        agent = agency.hireAgent("Анна", "Смирнова", Date(1995, 3, 20),
                                 ContactInfo("anna@agency.ru", "+79160000001"), "EMP-001",
                                 Date(2020, 3, 10), 10);
        hotel = agency.addHotel("Лагуна Бич", 4, testdata::makeHotelAddress());
        hotel->addRoom(Room("201", RoomType::Standard, 2, Money::fromMajor(5000, "RUB"),
                            {"кондиционер"}));
        hotel->addRoom(Room("202", RoomType::Standard, 2, Money::fromMajor(5000, "RUB"),
                            {"кондиционер"}));
        hotel->addRoom(Room("301", RoomType::FamilyRoom, 4, Money::fromMajor(7500, "RUB"),
                            {"вид на море"}));
        tour = agency.addTour("TR-01", "Египет: неделя у Красного моря", world.hurghada,
                              Date(2027, 5, 1), 7, Money::fromMajor(100000, "RUB"), 20, hotel,
                              flight, world.itinerary, world.meals);
        customer = &agency.registerCustomer(
            "Иван", "Петров", Date(1990, 6, 15),
            ContactInfo("ivan.petrov@mail.ru", "+79161234567"),
            Passport("7500123456", "Иван Петров", "Россия", Date(2020, 5, 10),
                     Date(2032, 5, 10)),
            Date(2026, 12, 1));
        insurance = agency.addInsurance("Ингосстрах", Money::fromMajor(3000000, "RUB"),
                                        Money::fromMajor(150, "RUB"), true, true, false);
        Guide* guide = agency.addGuide("Омар", "Хассан", Date(1988, 7, 12),
                                       ContactInfo("omar@guide.eg", "+201001234567"),
                                       {"русский", "английский"}, 12,
                                       Money::fromMajor(4000, "RUB"));
        agency.addExcursion("Пираты", world.hurghada, guide, Date(2027, 5, 3), 4,
                            Money::fromMajor(3500, "RUB"), 15, "морская прогулка на корабле");
    }

    Booking& bookTwoAdults() { return agency.createBooking(*customer, *tour, world.makeTwoAdults()); }

    Customer& registerMaria() {
        return agency.registerCustomer(
            "Мария", "Петрова", Date(1992, 9, 20), ContactInfo("maria@mail.ru", "+79161234568"),
            Passport("7500654321", "Мария Петрова", "Россия", Date(2021, 3, 1), Date(2031, 3, 1)),
            Date(2026, 12, 1));
    }
};

}  // namespace

TEST_F(AgencyFixture, RegistersCustomersWithSequentialCodes) {
    EXPECT_EQ("TU-0001", customer->customerCode());
    Customer& maria = registerMaria();
    EXPECT_EQ("TU-0002", maria.customerCode());
    EXPECT_EQ(2, agency.customersCount());

    EXPECT_EQ(&maria, &agency.findCustomer("Мария", "Петрова"));
    EXPECT_THROW(static_cast<void>(agency.findCustomer("Никто", "Такой")), CustomerNotFoundException);
    EXPECT_THROW(
        static_cast<void>(agency.registerCustomer(
            "Плохой", "Контакт", Date(2000, 1, 1), ContactInfo("сломанный-адрес", "8900"),
            Passport("7500999888", "Плохой Контакт", "Россия", Date(2020, 1, 1),
                     Date(2030, 1, 1)),
            Date(2026, 12, 1))),
        InvalidCustomerDataException);
}

TEST_F(AgencyFixture, KeepsTourCatalogAndFindsByTitle) {
    EXPECT_EQ(1u, agency.allTours().size());
    EXPECT_EQ(tour, &agency.findTour("Египет: неделя у Красного моря"));
    EXPECT_THROW(static_cast<void>(agency.findTour("Нет такого тура")), TourNotFoundException);
}

TEST_F(AgencyFixture, FullBookingLifecycleWithPayment) {
    Booking& booking = bookTwoAdults();
    EXPECT_EQ("BR-0001", booking.number());
    EXPECT_EQ(BookingStatus::New, booking.status());
    // Май: сезонный коэффициент 1.0, двое взрослых, комиссия агента учтена в продаже
    EXPECT_EQ(Money::fromMajor(200000, "RUB"), booking.totalPrice());
    EXPECT_EQ(18, tour->freeSeats());
    EXPECT_EQ("201", booking.roomNumber());  // агентство бронирует комнату само

    agency.confirmBooking("BR-0001");
    EXPECT_EQ(BookingStatus::Confirmed, booking.status());

    const Payment payment = agency.payForBooking("BR-0001", card, Date(2026, 12, 25));
    EXPECT_TRUE(payment.isCompleted());
    EXPECT_EQ(Money::fromMajor(200000, "RUB"), payment.amount());
    EXPECT_EQ(BookingStatus::Paid, booking.status());
    EXPECT_EQ(Money::fromMajor(200000, "RUB"), agent->totalSales());

    // Бонусы: 200 000 руб = 10 000 баллов, это золотой уровень со скидкой 5%
    EXPECT_EQ(LoyaltyAccount::GOLD_DISCOUNT_PERCENT, customer->loyaltyDiscountPercent());

    const TravelVoucher& voucher = agency.issueVoucher("BR-0001", Date(2026, 12, 25));
    EXPECT_EQ("VOU-0001", voucher.number());
    EXPECT_TRUE(voucher.isValidAt(Date(2027, 5, 1)));

    // Статистика видит оплаченную поездку в мае
    EXPECT_EQ(1, agency.statistics().totalBookings());
    EXPECT_EQ(1, agency.statistics().statusCount(BookingStatus::Paid));
    EXPECT_EQ(Money::fromMajor(200000, "RUB"), agency.statistics().totalRevenue());
    EXPECT_EQ(Money::fromMajor(200000, "RUB"), agency.statistics().revenueForMonth("05.2027"));

    // Письма о подтверждении и оплате отправлены клиенту
    EXPECT_GE(agency.notificationHistory().size(), 2u);
}

TEST_F(AgencyFixture, InsuranceIsAddedToBookingPrice) {
    Booking& booking = bookTwoAdults();
    const InsurancePolicy policy = agency.insureBooking("BR-0001", *insurance);
    EXPECT_EQ("INS-0001", policy.number());
    EXPECT_TRUE(policy.isActiveAt(Date(2027, 5, 1)));  // с первого дня поездки
    // 8 дней (7 ночей + день выезда) по 150 руб
    EXPECT_EQ(Money::fromMajor(1200, "RUB"), policy.pricePaid());
    EXPECT_EQ(Money::fromMajor(201200, "RUB"), booking.totalPrice());
}

TEST_F(AgencyFixture, AppliesPromoCodeFromCatalog) {
    Booking& booking = bookTwoAdults();
    agency.addPromoCode(PromoCode("ЛЕТО2027", 10, Date(2026, 1, 1), Date(2027, 12, 31), 1));
    agency.applyPromoToBooking("BR-0001", "ЛЕТО2027", Date(2026, 12, 25));
    EXPECT_EQ(Money::fromMajor(180000, "RUB"), booking.totalPrice());
    EXPECT_THROW(
        static_cast<void>(agency.applyPromoToBooking("BR-0001", "НЕТКОДА", Date(2026, 12, 25))),
        InvalidPromoCodeException);
}

TEST_F(AgencyFixture, AddsPaidExcursionToBooking) {
    Booking& booking = bookTwoAdults();
    agency.addExtraExcursionToBooking("BR-0001", "Пираты", 2);
    EXPECT_EQ(Money::fromMajor(207000, "RUB"), booking.totalPrice());  // + 2 билета
    EXPECT_THROW(
        static_cast<void>(agency.addExtraExcursionToBooking("BR-0001", "Неизвестная", 1)),
        InvalidBookingDataException);
}

TEST_F(AgencyFixture, CancelsPaidBookingEarlyWithFullRefund) {
    Booking& booking = bookTwoAdults();
    agency.confirmBooking("BR-0001");
    agency.payForBooking("BR-0001", card, Date(2026, 12, 25));

    // За 20 дней до выезда действует бесплатное окно отмены
    const Refund refund = agency.cancelBooking("BR-0001", "форс-мажор", Date(2027, 4, 11));
    EXPECT_EQ(Money::fromMajor(200000, "RUB"), refund.amount());
    EXPECT_NE(std::string::npos, refund.describe().find("одобрен"));
    EXPECT_EQ(BookingStatus::Cancelled, booking.status());
    EXPECT_EQ(20, tour->freeSeats());  // места вернулись в продажу
    // Отмена зафиксирована в статистике агентства
    EXPECT_EQ(1, agency.statistics().statusCount(BookingStatus::Cancelled));
    EXPECT_EQ(0, agency.statistics().statusCount(BookingStatus::Paid));
}

TEST_F(AgencyFixture, LateCancellationKeepsPenalty) {
    bookTwoAdults();
    agency.confirmBooking("BR-0001");
    agency.payForBooking("BR-0001", card, Date(2026, 12, 25));

    // За 3 дня до выезда штраф 65%, вернётся 35%
    const Refund refund = agency.cancelBooking("BR-0001", "опоздал с отменой", Date(2027, 4, 28));
    EXPECT_EQ(Money::fromMajor(70000, "RUB"), refund.amount());
}

TEST_F(AgencyFixture, UnpaidBookingCancelGivesZeroRefund) {
    Booking& booking = bookTwoAdults();
    const Refund refund = agency.cancelBooking("BR-0001", "передумал", Date(2026, 12, 26));
    EXPECT_TRUE(refund.amount().isZero());
    EXPECT_EQ(BookingStatus::Cancelled, booking.status());
    EXPECT_THROW(
        static_cast<void>(agency.cancelBooking("BR-9999", "нет такого", Date(2026, 12, 26))),
        BookingNotFoundException);
}

TEST_F(AgencyFixture, RejectsGroupLargerThanFreeSeats) {
    bookTwoAdults();  // заняли 2 из 20 мест
    std::vector<BookingParticipant> big;
    for (int index = 0; index < 19; ++index) {
        big.emplace_back("Турист " + std::to_string(index), Date(1990, 1, 1), "7500123456");
    }
    EXPECT_THROW(static_cast<void>(agency.createBooking(*customer, *tour, big)),
                 TourNotAvailableException);
}

TEST_F(AgencyFixture, VisaOnlyForStrictCountries) {
    VisaApplication& visa = agency.submitVisaApplication(*customer, *tour, Date(2026, 12, 26));
    EXPECT_EQ(VisaStatus::Submitted, visa.status());
    EXPECT_NE(std::string::npos, visa.describe().find("Египет"));

    // Турция безвизовая для россиян — заявка не требуется
    Tour* turkey = agency.addTour(
        "TR-02", "Турция: выходные в Стамбуле",
        City("Стамбул", testdata::makeTurkey(), GeoPoint(41.0082, 28.9784), "IST"),
        Date(2027, 6, 1), 5, Money::fromMajor(80000, "RUB"), 20, nullptr, nullptr,
        world.itinerary, world.meals);
    EXPECT_THROW(
        static_cast<void>(agency.submitVisaApplication(*customer, *turkey, Date(2026, 12, 26))),
        InvalidBookingDataException);
}

TEST_F(AgencyFixture, ReviewsUpdateHotelRating) {
    Review& review = agency.leaveReview(*customer, *tour, 5, "Прекрасный отель и чистое море!",
                                        Date(2027, 5, 10));
    EXPECT_TRUE(review.isPublished());
    EXPECT_DOUBLE_EQ(5.0, tour->hotelRating());
    EXPECT_THROW(
        static_cast<void>(agency.leaveReview(*customer, *tour, 9, "Супер", Date(2027, 5, 11))),
        InvalidReviewDataException);
}

TEST_F(AgencyFixture, InvoiceMirrorsBookingState) {
    bookTwoAdults();
    const Invoice unpaid = agency.issueInvoiceFor("BR-0001");
    EXPECT_EQ("INV-BR-0001", unpaid.number());
    EXPECT_FALSE(unpaid.isPaid());
    EXPECT_EQ(Money::fromMajor(200000, "RUB"), unpaid.total());

    agency.confirmBooking("BR-0001");
    agency.payForBooking("BR-0001", card, Date(2026, 12, 25));
    const Invoice paid = agency.issueInvoiceFor("BR-0001");
    EXPECT_TRUE(paid.isPaid());
}

TEST_F(AgencyFixture, SearchesToursByFilter) {
    SearchFilter filter;
    filter.setCity("Хургада");
    filter.setNightsRange(5, 10);
    filter.setPriceLimit(Money::fromMajor(150000, "RUB"));
    const std::vector<Tour*> found = agency.searchTours(filter);
    ASSERT_EQ(1u, found.size());
    EXPECT_EQ(tour, found.front());

    filter.setCity("Сочи");
    EXPECT_TRUE(agency.searchTours(filter).empty());
}

TEST_F(AgencyFixture, ConvertsTourPriceWithCommission) {
    // 100 000 RUB -> 3 200 BYN -> 1 000 USD, минус комиссия 1.5% = 985.00 USD
    EXPECT_EQ(Money(98500, "USD"), agency.convertTourPrice(*tour, "USD"));
    EXPECT_THROW(static_cast<void>(agency.convertTourPrice(*tour, "XXX")),
                 CurrencyConversionException);
}

TEST_F(AgencyFixture, BroadcastsPromoToAllCustomers) {
    registerMaria();
    const PromoCode promo("ЛЕТО2027", 10, Date(2026, 1, 1), Date(2027, 12, 31), 100);
    EXPECT_EQ(2, agency.broadcastPromo(promo));
    EXPECT_EQ(2u, agency.notificationHistory().size());
}

TEST_F(AgencyFixture, ReportsAndPaymentSummary) {
    bookTwoAdults();
    agency.confirmBooking("BR-0001");
    agency.payForBooking("BR-0001", card, Date(2026, 12, 25));

    EXPECT_NE(std::string::npos, agency.paymentSummary().find("комиссия"));
    EXPECT_NE(std::string::npos, agency.revenueReport().find("200 000.00 RUB"));
    EXPECT_NE(std::string::npos, agency.popularToursReport().find("Египет"));
    EXPECT_NE(std::string::npos, agency.statusSummaryReport().find("Оплаченные: 1"));
    EXPECT_EQ("Кругосветка", agency.name());
}

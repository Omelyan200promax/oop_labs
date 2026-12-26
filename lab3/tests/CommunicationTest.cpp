// Тесты коммуникаций: шаблоны писем, уведомления, служба рассылки,
// отзывы клиентов, статистика бронирований и отчёты.

#include "booking/Booking.hpp"
#include "communication/Notifications.hpp"
#include "communication/Reporting.hpp"
#include "communication/Reviews.hpp"
#include "core/Date.hpp"
#include "core/Exceptions.hpp"
#include "core/Money.hpp"
#include "finance/Pricing.hpp"
#include "people/Person.hpp"

#include <gtest/gtest.h>

#include "TestData.hpp"

using namespace travel;

// --- Шаблоны и сообщения ---

TEST(NotificationTemplateTest, RenderSubstitutesNameAndAppendsDetails) {
    const NotificationTemplate letter("GREETING", "Приветствие",
                                       "Здравствуйте, {name}! Добро пожаловать.");
    const std::string text = letter.render("Иван", "Ваш тур готов");
    EXPECT_NE(std::string::npos, text.find("Здравствуйте, Иван!"));
    EXPECT_EQ(std::string::npos, text.find("{name}"));  // плейсхолдер заменён
    EXPECT_NE(std::string::npos, text.find("Ваш тур готов"));
    EXPECT_EQ("GREETING: Приветствие", letter.describe());
}

TEST(EmailNotificationTest, SendChecksAddress) {
    EmailNotification good("ivan.petrov@mail.ru", "Поездка оплачена", "Спасибо за оплату!");
    EXPECT_TRUE(good.send());
    EXPECT_NE(std::string::npos, good.describe().find("отправлено"));

    EmailNotification bad("iv@@mail", "Поездка оплачена", "Спасибо за оплату!");
    EXPECT_FALSE(bad.send());
    EXPECT_NE(std::string::npos, bad.describe().find("не отправлено"));
}

TEST(SmsNotificationTest, SendChecksPhone) {
    SmsNotification good("+79161234567", "Рейс MS-0410 вылетает 2027-05-01");
    EXPECT_TRUE(good.send());

    SmsNotification bad("89161234567", "Рейс отменён");
    EXPECT_FALSE(bad.send());
    EXPECT_NE(std::string::npos, bad.describe().find("не отправлено"));
}

// --- Служба уведомлений и статистика ---

namespace {

class CommunicationFixture : public ::testing::Test {
protected:
    testdata::TourWorld world;
    Flight flight;
    Tour tour;
    Customer customer;
    SeasonPricing season;
    PriceCalculator calculator{season};

    CommunicationFixture()
        : flight(world.makeFlight()),
          tour(world.makeTour(&world.hotel, &flight)),
          customer(testdata::makeCustomer()) {
    }

    Booking makeBooking(const std::string& number) {
        Booking booking(number, &customer, &tour, nullptr, world.makeTwoAdults(),
                        Date(2026, 12, 1));
        booking.recalculateTotal(calculator);
        return booking;
    }
};

}  // namespace

TEST_F(CommunicationFixture, NotifyBookingEventWritesToHistory) {
    NotificationService service;
    service.registerTemplate(NotificationTemplate(
        NotificationService::BOOKING_CONFIRMED_CODE, "Бронирование подтверждено",
        "Здравствуйте, {name}! Ваша заявка принята."));

    const Booking booking = makeBooking("BR-0001");
    service.notifyBookingEvent(booking, NotificationService::BOOKING_CONFIRMED_CODE,
                               "состав группы проверен");
    ASSERT_EQ(1u, service.history().size());
    EXPECT_NE(std::string::npos, service.history().front().find("ivan.petrov@mail.ru"));

    // Письмо по неизвестному коду шаблона не отправляется
    service.notifyBookingEvent(booking, "UNKNOWN_CODE", "что-то");
    EXPECT_EQ(1u, service.history().size());
}

TEST_F(CommunicationFixture, BroadcastPromoSendsOnlyToValidAddresses) {
    NotificationService service;
    service.registerTemplate(NotificationTemplate(
        NotificationService::PROMO_ANNOUNCEMENT_CODE, "Горящая акция",
        "Здравствуйте, {name}! Скидки на лето."));

    Customer good = testdata::makeCustomer();  // корректная почта
    Customer broken("Мария", "Поверова", Date(1992, 9, 20), ContactInfo("maria", "+79161234568"),
                    testdata::makePassport(), Date(2026, 12, 1), "TU-0002");

    const PromoCode promo("ЛЕТО2027", 10, Date(2026, 1, 1), Date(2027, 12, 31), 100);
    EXPECT_EQ(1, service.broadcastPromo(promo, {&good, &broken}));
    EXPECT_EQ(2u, service.history().size());  // обе попытки остались в журнале

    service.clearHistory();
    EXPECT_TRUE(service.history().empty());
}

TEST_F(CommunicationFixture, StatisticsCountsStatusesAndRevenue) {
    Booking first = makeBooking("BR-0001");
    Booking second = makeBooking("BR-0002");
    Booking third = makeBooking("BR-0003");

    BookingStatistics statistics;
    // при создании все заявки числятся новыми
    for (Booking* booking : {&first, &second, &third}) {
        statistics.recordBooking(*booking);
    }

    first.confirm();
    first.registerPayment(first.totalPrice());
    second.cancel("передумал");
    statistics.recordPayment(first);         // первая: новая -> оплаченная
    statistics.recordCancellation(second);    // вторая: новая -> отменённая

    EXPECT_EQ(3, statistics.totalBookings());
    EXPECT_EQ(1, statistics.statusCount(BookingStatus::New));       // третья осталась новой
    EXPECT_EQ(1, statistics.statusCount(BookingStatus::Paid));
    EXPECT_EQ(1, statistics.statusCount(BookingStatus::Cancelled));
    EXPECT_EQ(Money::fromMajor(200000, "RUB"), statistics.totalRevenue());
    EXPECT_EQ(Money::fromMajor(200000, "RUB"), statistics.revenueForMonth("05.2027"));
    EXPECT_EQ(Money(0, "RUB"), statistics.revenueForMonth("06.2027"));
}

TEST_F(CommunicationFixture, TopToursSortByBookingCount) {
    Tour other("TR-02", "Турция: Стамбул",
                City("Стамбул", testdata::makeTurkey(), GeoPoint(41.0082, 28.9784), "IST"),
                Date(2027, 6, 1), 5, Money::fromMajor(80000, "RUB"), 20, nullptr, nullptr,
                world.itinerary, world.meals);
    Booking first = makeBooking("BR-0001");
    Booking second = makeBooking("BR-0002");
    Booking otherBooking("BR-0003", &customer, &other, nullptr, world.makeTwoAdults(),
                          Date(2026, 12, 1));
    otherBooking.recalculateTotal(calculator);

    BookingStatistics statistics;
    statistics.recordBooking(first);
    statistics.recordBooking(second);
    statistics.recordBooking(otherBooking);

    EXPECT_EQ("Египет: неделя у Красного моря", statistics.mostPopularTourTitle());
    const std::vector<std::pair<std::string, int>> rating = statistics.topTours(2);
    ASSERT_EQ(2u, rating.size());
    EXPECT_EQ("Египет: неделя у Красного моря", rating[0].first);
    EXPECT_EQ(2, rating[0].second);
    EXPECT_EQ("Турция: Стамбул", rating[1].first);
    EXPECT_EQ(1, rating[1].second);
    EXPECT_EQ(2u, statistics.topTours(10).size());  // не больше, чем есть записей
}

TEST_F(CommunicationFixture, ReportsContainCollectedData) {
    Booking booking = makeBooking("BR-0001");

    BookingStatistics statistics;
    statistics.recordBooking(booking);  // при создании - новая заявка
    booking.confirm();
    booking.registerPayment(booking.totalPrice());
    statistics.recordPayment(booking);  // после оплаты - оплаченная

    const ReportGenerator generator;
    const std::string revenue = generator.revenueReport(statistics);
    EXPECT_NE(std::string::npos, revenue.find("Всего бронирований: 1"));
    EXPECT_NE(std::string::npos, revenue.find("200 000.00 RUB"));

    const std::string popular = generator.popularToursReport(statistics, 3);
    EXPECT_NE(std::string::npos, popular.find("Египет: неделя у Красного моря"));

    const std::string statuses = generator.statusSummaryReport(statistics);
    EXPECT_NE(std::string::npos, statuses.find("Оплаченные: 1"));
    EXPECT_NE(std::string::npos, statuses.find("Отменённые: 0"));
}

TEST(ReportGeneratorTest, EmptyStatisticsReports) {
    const BookingStatistics empty;
    const ReportGenerator generator;
    EXPECT_EQ("нет данных", empty.mostPopularTourTitle());
    EXPECT_NE(std::string::npos,
              generator.popularToursReport(empty, 3).find("Бронирований пока не было"));
}

// --- Отзывы ---

TEST(ReviewTest, CreateValidatesRatingAndTextLength) {
    const Date date(2027, 5, 10);
    EXPECT_THROW(Review::create("Иван", 0, "Нормально съездили", date),
                 InvalidReviewDataException);  // оценка ниже шкалы
    EXPECT_THROW(Review::create("Иван", 6, "Нормально съездили", date),
                 InvalidReviewDataException);  // оценка выше шкалы
    EXPECT_THROW(Review::create("Иван", 5, "abc", date),
                 InvalidReviewDataException);  // короче 10 байтов
    EXPECT_THROW(Review::create("Иван", 5, std::string(501, 'o'), date),
                 InvalidReviewDataException);  // текст длиннее 500 символов
    EXPECT_NO_THROW(Review::create("Иван", 5, std::string(500, 'o'), date));  // ровно 500
}

TEST(ReviewTest, PublishAndPositive) {
    Review review = Review::create("Иван Петров", 5, "Прекрасный отдых, море тёплое!",
                                    Date(2027, 5, 10));
    EXPECT_FALSE(review.isPublished());  // до публикации скрыт
    EXPECT_TRUE(review.isPositive());

    review.publish();
    EXPECT_TRUE(review.isPublished());

    const Review critical = Review::create("Пётр Сидоров", 3, "Были сложности с заселением",
                                           Date(2027, 5, 11));
    EXPECT_FALSE(critical.isPositive());  // похвалой считается от 4 баллов
}

TEST(ReviewTest, EditTextRevalidates) {
    Review review = Review::create("Иван Петров", 5, "Прекрасный отдых, море тёплое!",
                                   Date(2027, 5, 10));
    review.editText("Всё было просто замечательно");
    EXPECT_EQ(std::string::npos, review.describe().find("море тёплое"));
    EXPECT_THROW(review.editText("abc"), InvalidReviewDataException);  // новый текст короткий
}

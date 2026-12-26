// Тесты блока людей: бонусный счёт, турист, агент и гид.

#include "core/Exceptions.hpp"
#include "core/Money.hpp"
#include "people/LoyaltyProgram.hpp"
#include "people/Person.hpp"

#include <gtest/gtest.h>

#include "TestData.hpp"

using namespace travel;

// --- Бонусный счёт ---

TEST(LoyaltyAccountTest, StartsEmptyAtBaseTier) {
    const LoyaltyAccount account;
    EXPECT_EQ(0, account.points());
    EXPECT_EQ(0, account.totalEarned());
    EXPECT_EQ("Базовый", account.tierName());
    EXPECT_EQ(0, account.discountPercent());
}

TEST(LoyaltyAccountTest, EarnsFivePointsPerHundredRubles) {
    LoyaltyAccount account;
    // 12 500 руб: 125 полных соток по 5 баллов = 625 баллов
    EXPECT_EQ(625, account.earnFrom(Money::fromMajor(12500, "RUB")));
    EXPECT_EQ(625, account.points());
    EXPECT_EQ(625, account.totalEarned());
    // Ноль и неполная сотка не дают баллов
    EXPECT_EQ(0, account.earnFrom(Money::fromMajor(99, "RUB")));
    EXPECT_EQ(625, account.points());
}

TEST(LoyaltyAccountTest, TiersGrowWithTotalEarnedPoints) {
    LoyaltyAccount silver;
    silver.earnFrom(Money::fromMajor(20000, "RUB"));  // 1000 баллов
    EXPECT_EQ("Серебряный", silver.tierName());
    EXPECT_EQ(LoyaltyAccount::SILVER_DISCOUNT_PERCENT, silver.discountPercent());

    LoyaltyAccount gold;
    gold.earnFrom(Money::fromMajor(100000, "RUB"));  // 5000 баллов
    EXPECT_EQ("Золотой", gold.tierName());
    EXPECT_EQ(LoyaltyAccount::GOLD_DISCOUNT_PERCENT, gold.discountPercent());

    LoyaltyAccount platinum;
    platinum.earnFrom(Money::fromMajor(300000, "RUB"));  // 15000 баллов
    EXPECT_EQ("Платиновый", platinum.tierName());
    EXPECT_EQ(LoyaltyAccount::PLATINUM_DISCOUNT_PERCENT, platinum.discountPercent());
}

TEST(LoyaltyAccountTest, PointsToNextTier) {
    LoyaltyAccount account;
    EXPECT_EQ(LoyaltyAccount::SILVER_THRESHOLD, account.pointsToNextTier());

    account.earnFrom(Money::fromMajor(20000, "RUB"));  // 1000 баллов, серебро
    EXPECT_EQ(LoyaltyAccount::GOLD_THRESHOLD - 1000, account.pointsToNextTier());

    account.earnFrom(Money::fromMajor(300000, "RUB"));  // стало 16000, платина
    EXPECT_EQ(0, account.pointsToNextTier());
}

TEST(LoyaltyAccountTest, RedeemSpendsPointsButKeepsTier) {
    LoyaltyAccount account;
    account.earnFrom(Money::fromMajor(20000, "RUB"));  // 1000 баллов, серебро
    account.redeem(600);
    EXPECT_EQ(400, account.points());
    // Уровень зависит от накопленного за всё время, а не от остатка
    EXPECT_EQ("Серебряный", account.tierName());
}

TEST(LoyaltyAccountTest, RedeemMoreThanBalanceThrows) {
    LoyaltyAccount account;
    account.earnFrom(Money::fromMajor(20000, "RUB"));  // 1000 баллов
    EXPECT_THROW(account.redeem(1001), InsufficientFundsException);
    EXPECT_EQ(1000, account.points());
}

// --- Турист ---

TEST(CustomerTest, FullNameAndRoleDescription) {
    const Customer customer = testdata::makeCustomer();
    EXPECT_EQ("Иван Петров", customer.fullName());
    EXPECT_EQ("Турист Иван Петров, код TU-0001", customer.roleDescription());
    EXPECT_EQ("TU-0001", customer.customerCode());
    EXPECT_EQ("ivan.petrov@mail.ru", customer.contact().email());
}

TEST(CustomerTest, AgeInFullYears) {
    const Customer customer = testdata::makeCustomer();  // рождение 1990-06-15
    EXPECT_EQ(36, customer.ageAt(Date(2027, 5, 1)));     // день рождения ещё впереди
    EXPECT_EQ(37, customer.ageAt(Date(2027, 6, 15)));    // ровно в день рождения
    EXPECT_EQ(36, customer.ageAt(Date(2027, 6, 14)));    // за день до него
}

TEST(CustomerTest, AdulthoodAtEighteen) {
    const Customer customer = testdata::makeCustomer();
    EXPECT_TRUE(customer.isAdultAt(Date(2027, 5, 1)));

    const Customer minor("Пётр", "Сидоров", Date(2009, 6, 1), testdata::makeContact(),
                         testdata::makePassport(), Date(2026, 12, 1), "TU-0002");
    EXPECT_FALSE(minor.isAdultAt(Date(2027, 5, 1)));  // 17 лет
    EXPECT_TRUE(minor.isAdultAt(Date(2027, 6, 2)));   // 18 лет
}

TEST(CustomerTest, PassportValidityDelegatesToPassport) {
    const Customer customer = testdata::makeCustomer();  // паспорт до 2032-05-10
    EXPECT_TRUE(customer.hasValidPassportForTrip(Date(2027, 5, 8)));
    EXPECT_FALSE(customer.hasValidPassportForTrip(Date(2032, 5, 1)));  // запас меньше полугода
}

TEST(CustomerTest, NeedsVisaDependsOnCitizenship) {
    const Customer customer = testdata::makeCustomer();  // гражданство «Россия»
    EXPECT_TRUE(customer.needsVisaFor(testdata::makeEgypt()));   // Египет без виз не пускает
    EXPECT_FALSE(customer.needsVisaFor(testdata::makeTurkey()));  // Турция безвизовая
}

TEST(CustomerTest, EarnsAndRedeemsLoyaltyPoints) {
    Customer customer = testdata::makeCustomer();
    EXPECT_EQ(0, customer.loyaltyDiscountPercent());

    const int earned = customer.earnLoyaltyFrom(Money::fromMajor(20000, "RUB"));
    EXPECT_EQ(1000, earned);
    EXPECT_EQ(LoyaltyAccount::SILVER_DISCOUNT_PERCENT, customer.loyaltyDiscountPercent());

    customer.redeemLoyaltyPoints(1000);
    EXPECT_THROW(customer.redeemLoyaltyPoints(1), InsufficientFundsException);
}

// --- Агент ---

namespace {

Agent makeAgent(int commissionPercent) {
    return Agent("Анна", "Смирнова", Date(1995, 3, 20),
                 ContactInfo("anna@agency.ru", "+79160000001"), "EMP-001",
                 Date(2020, 3, 10), commissionPercent);
}

}  // namespace

TEST(AgentTest, RoleDescriptionMentionsEmployeeNumber) {
    const Agent agent = makeAgent(10);
    EXPECT_EQ("Агент Анна Смирнова, табельный номер EMP-001", agent.roleDescription());
}

TEST(AgentTest, CommissionPercentIsLimited) {
    EXPECT_NO_THROW(makeAgent(1));
    EXPECT_NO_THROW(makeAgent(15));
    EXPECT_THROW(makeAgent(0), InvalidCustomerDataException);
    EXPECT_THROW(makeAgent(16), InvalidCustomerDataException);
}

TEST(AgentTest, RegistersSales) {
    Agent agent = makeAgent(10);
    agent.registerSale(Money::fromMajor(120000, "RUB"));
    agent.registerSale(Money::fromMajor(30000, "RUB"));
    EXPECT_EQ(Money::fromMajor(150000, "RUB"), agent.totalSales());
}

TEST(AgentTest, CommissionForAmount) {
    const Agent agent = makeAgent(10);
    EXPECT_EQ(Money::fromMajor(10000, "RUB"), agent.commissionFor(Money::fromMajor(100000, "RUB")));
}

TEST(AgentTest, ExperienceInFullYears) {
    const Agent agent = makeAgent(10);  // нанята 2020-03-10
    EXPECT_EQ(6, agent.experienceYearsAt(Date(2026, 12, 25)));
    EXPECT_EQ(5, agent.experienceYearsAt(Date(2026, 2, 1)));  // март ещё не наступил
}

TEST(AgentTest, SeniorAfterFiveYears) {
    const Agent agent = makeAgent(10);  // нанята 2020-03-10
    EXPECT_FALSE(agent.isSeniorAt(Date(2024, 1, 1)));  // 3 года
    EXPECT_TRUE(agent.isSeniorAt(Date(2026, 12, 25)));  // 6 лет
}

// --- Гид ---

namespace {

Guide makeGuide() {
    return Guide("Омар", "Хассан", Date(1988, 7, 12),
                 ContactInfo("omar@guide.eg", "+201001234567"),
                 {"русский", "английский", "арабский"}, 12, Money::fromMajor(4000, "RUB"));
}

}  // namespace

TEST(GuideTest, RoleDescriptionMentionsExperience) {
    const Guide guide = makeGuide();
    EXPECT_EQ("Гид Омар Хассан, стаж 12 г.", guide.roleDescription());
}

TEST(GuideTest, SpeaksListedLanguages) {
    const Guide guide = makeGuide();
    EXPECT_TRUE(guide.speaksLanguage("русский"));
    EXPECT_FALSE(guide.speaksLanguage("французский"));
}

TEST(GuideTest, CalendarHoldsOneExcursionPerDay) {
    Guide guide = makeGuide();
    const Date excursionDay(2027, 5, 3);
    EXPECT_TRUE(guide.isAvailableOn(excursionDay));
    EXPECT_TRUE(guide.assignExcursion("Пираты", excursionDay));
    EXPECT_FALSE(guide.isAvailableOn(excursionDay));
    EXPECT_FALSE(guide.assignExcursion("Ночь в пустыне", excursionDay));
    EXPECT_TRUE(guide.assignExcursion("Ночь в пустыне", Date(2027, 5, 4)));
}

TEST(GuideTest, PaymentForWorkDays) {
    const Guide guide = makeGuide();
    EXPECT_EQ(Money::fromMajor(12000, "RUB"), guide.paymentForDays(3));
}

TEST(GuideTest, BusyDatesTextListsExcursions) {
    Guide guide = makeGuide();
    guide.assignExcursion("Пираты", Date(2027, 5, 3));
    const std::string text = guide.busyDatesText();
    EXPECT_NE(std::string::npos, text.find("2027-05-03"));
    EXPECT_NE(std::string::npos, text.find("Пираты"));
}

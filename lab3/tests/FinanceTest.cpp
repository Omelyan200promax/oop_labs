// Тесты финансового блока: промокоды, сезонные коэффициенты, калькулятор
// цены, правила отмены, банковские карты и счета, процессинг платежей.

#include "catalog/Insurance.hpp"
#include "catalog/Tour.hpp"
#include "core/Date.hpp"
#include "core/Exceptions.hpp"
#include "core/Money.hpp"
#include "finance/CancellationPolicy.hpp"
#include "finance/Finance.hpp"
#include "finance/Payments.hpp"
#include "finance/Pricing.hpp"
#include "people/Person.hpp"

#include <gtest/gtest.h>

#include "TestData.hpp"

using namespace travel;

// --- Промокод ---

TEST(PromoCodeTest, DiscountPercentIsLimited) {
    const Date from(2026, 1, 1);
    const Date to(2027, 12, 31);
    EXPECT_NO_THROW(PromoCode("ЛЕТО2027", 1, from, to, 1));
    EXPECT_NO_THROW(PromoCode("ЗИМА2027", 50, from, to, 1));
    EXPECT_THROW(PromoCode("ПУСТО", 0, from, to, 1), InvalidPromoCodeException);
    EXPECT_THROW(PromoCode("ЖАДНЫЙ", 51, from, to, 1), InvalidPromoCodeException);
}

TEST(PromoCodeTest, ValidOnlyInsideDatesAndUses) {
    PromoCode promo("ЛЕТО2027", 10, Date(2026, 6, 1), Date(2026, 8, 31), 1);
    EXPECT_TRUE(promo.isValidAt(Date(2026, 6, 1)));   // первый день действия
    EXPECT_TRUE(promo.isValidAt(Date(2026, 8, 31)));
    EXPECT_FALSE(promo.isValidAt(Date(2026, 9, 1)));  // срок вышел
    EXPECT_FALSE(promo.isValidAt(Date(2026, 5, 31)));

    promo.apply(Date(2026, 7, 1));  // единственную активацию использовали
    EXPECT_EQ(0, promo.remainingUses());
    EXPECT_FALSE(promo.isValidAt(Date(2026, 7, 2)));
}

TEST(PromoCodeTest, ApplyConsumesUsesAndThrowsWhenExhausted) {
    PromoCode promo("ДВОЙНОЙ", 5, Date(2026, 1, 1), Date(2027, 12, 31), 2);
    EXPECT_NO_THROW(promo.apply(Date(2026, 12, 1)));
    EXPECT_NO_THROW(promo.apply(Date(2026, 12, 2)));
    EXPECT_THROW(promo.apply(Date(2026, 12, 3)), InvalidPromoCodeException);  // лимит исчерпан
    EXPECT_THROW(PromoCode("ПРОСРОЧЕН", 5, Date(2026, 1, 1), Date(2026, 1, 31), 5)
                     .apply(Date(2026, 12, 1)),
                 InvalidPromoCodeException);  // вне срока
}

// --- Сезонные коэффициенты ---

TEST(SeasonPricingTest, DefaultTableKnowsHighAndLowSeasons) {
    const SeasonPricing season;
    EXPECT_DOUBLE_EQ(1.2, season.multiplierFor(1));   // январь
    EXPECT_DOUBLE_EQ(0.9, season.multiplierFor(3));   // март, межсезонье
    EXPECT_DOUBLE_EQ(1.0, season.multiplierFor(5));   // май
    EXPECT_DOUBLE_EQ(1.2, season.multiplierFor(7));   // июль, разгар лета
    EXPECT_EQ(1, season.highestSeasonMonth());        // первый максимум - январь
}

TEST(SeasonPricingTest, MonthValidation) {
    const SeasonPricing season;
    EXPECT_THROW(static_cast<void>(season.multiplierFor(0)), InvalidTourDataException);
    EXPECT_THROW(static_cast<void>(season.multiplierFor(13)), InvalidTourDataException);
    SeasonPricing editable;
    EXPECT_THROW(static_cast<void>(editable.setMultiplier(0, 1.0)), InvalidTourDataException);
    EXPECT_THROW(static_cast<void>(editable.setMultiplier(13, 1.0)), InvalidTourDataException);
}

TEST(SeasonPricingTest, SetMultiplierClampsBottomAndMovesPeak) {
    SeasonPricing season;
    season.setMultiplier(3, 0.2);  // ниже минимума - прижимается к 0.5
    EXPECT_DOUBLE_EQ(SeasonPricing::MIN_MULTIPLIER, season.multiplierFor(3));
    season.setMultiplier(7, 2.0);
    EXPECT_EQ(7, season.highestSeasonMonth());
}

// --- Калькулятор цены ---

namespace {

class PricingFixture : public ::testing::Test {
protected:
    testdata::TourWorld world;
    Tour tour{world.makeTour()};          // май, база 100 000 руб, 20 мест
    Customer customer{testdata::makeCustomer()};
    SeasonPricing season;
    PriceCalculator calculator{season};
};

}  // namespace

TEST_F(PricingFixture, PriceForAdultsInNeutralSeason) {
    EXPECT_EQ(Money::fromMajor(200000, "RUB"), calculator.tourPrice(tour, 2, 0));
    EXPECT_EQ(Money::fromMajor(100000, "RUB"), calculator.tourPrice(tour, 1, 0));
}

TEST_F(PricingFixture, ChildDiscountAndGroupDiscountStack) {
    // 2 взрослых по 100 000 и 2 ребёнка по 70 000 = 340 000, минус 5% группе = 323 000
    EXPECT_EQ(Money::fromMajor(323000, "RUB"), calculator.tourPrice(tour, 2, 2));
    // Группа меньше четырёх без скидки: 1 взрослый + 2 ребёнка = 240 000
    EXPECT_EQ(Money::fromMajor(240000, "RUB"), calculator.tourPrice(tour, 1, 2));
}

TEST_F(PricingFixture, HighSeasonMakesTourPricier) {
    Tour julyTour("TR-07", "Июльская жара", world.hurghada, Date(2027, 7, 1), 7,
                  world.basePrice, 20, nullptr, nullptr, world.itinerary, world.meals);
    EXPECT_EQ(Money::fromMajor(240000, "RUB"), calculator.tourPrice(julyTour, 2, 0));  // ×1.2
}

TEST_F(PricingFixture, CustomMultiplierOverridesSeason) {
    season.setMultiplier(5, 0.9);
    EXPECT_EQ(Money::fromMajor(180000, "RUB"), calculator.tourPrice(tour, 2, 0));
}

TEST_F(PricingFixture, GroupMustHaveAdultsAndFitIntoSeats) {
    EXPECT_THROW(static_cast<void>(calculator.tourPrice(tour, 0, 3)), InvalidTourDataException);
    EXPECT_THROW(static_cast<void>(calculator.tourPrice(tour, 18, 3)), InvalidTourDataException);  // 21 > 20 мест
    EXPECT_NO_THROW(static_cast<void>(calculator.tourPrice(tour, 18, 2)));  // ровно 20 туристов
}

TEST_F(PricingFixture, LoyaltyDiscountFollowsCustomerTier) {
    customer.earnLoyaltyFrom(Money::fromMajor(100000, "RUB"));  // 5000 баллов, золотой уровень
    const Money discounted = calculator.applyLoyaltyDiscount(Money::fromMajor(200000, "RUB"),
                                                              customer);
    EXPECT_EQ(Money::fromMajor(190000, "RUB"), discounted);  // золотой уровень = 5%
}

TEST_F(PricingFixture, PromoDiscountConsumesPromoUse) {
    PromoCode promo("ЛЕТО2027", 10, Date(2026, 1, 1), Date(2027, 12, 31), 1);
    const Money discounted =
        calculator.applyPromoDiscount(Money::fromMajor(200000, "RUB"), promo, Date(2026, 12, 1));
    EXPECT_EQ(Money::fromMajor(180000, "RUB"), discounted);
    EXPECT_EQ(0, promo.remainingUses());
}

// --- Правила отмены ---

TEST(CancellationPolicyTest, FreeCancellationWindow) {
    const CancellationPolicy policy;  // 14 дней, 5%/сутки, от 10% до 90%
    const Date start(2027, 5, 1);
    EXPECT_TRUE(policy.canFreeCancel(Date(2027, 4, 17), start));  // ровно 14 дней
    EXPECT_EQ(0, policy.penaltyPercentFor(Date(2027, 4, 17), start));
    EXPECT_TRUE(policy.canFreeCancel(Date(2027, 3, 1), start));
    EXPECT_EQ(0, policy.penaltyPercentFor(Date(2027, 3, 1), start));
}

TEST(CancellationPolicyTest, PenaltyGrowsAsDepartureNears) {
    const CancellationPolicy policy;
    const Date start(2027, 5, 1);
    EXPECT_EQ(15, policy.penaltyPercentFor(Date(2027, 4, 18), start));  // 13 дней: 10 + 5
    EXPECT_EQ(30, policy.penaltyPercentFor(Date(2027, 4, 21), start));  // 10 дней: 10 + 20
    EXPECT_EQ(65, policy.penaltyPercentFor(Date(2027, 4, 28), start));  // 3 дня: 10 + 55
    EXPECT_EQ(75, policy.penaltyPercentFor(Date(2027, 4, 30), start));  // 1 день: 10 + 65
    EXPECT_EQ(90, policy.penaltyPercentFor(Date(2027, 5, 1), start));   // день выезда: максимум
}

TEST(CancellationPolicyTest, RefundSubtractsPenalty) {
    const CancellationPolicy policy;
    const Date start(2027, 5, 1);
    // За 3 дня штраф 65%, с 200 000 руб вернётся 70 000
    EXPECT_EQ(Money::fromMajor(70000, "RUB"),
              policy.refundAmountFor(Money::fromMajor(200000, "RUB"), Date(2027, 4, 28), start));
    EXPECT_EQ(Money::fromMajor(200000, "RUB"),
              policy.refundAmountFor(Money::fromMajor(200000, "RUB"), Date(2027, 4, 1), start));
}

TEST(CancellationPolicyTest, CustomPolicyThresholds) {
    const CancellationPolicy policy(7, 10, 20, 100);
    const Date start(2027, 5, 1);
    EXPECT_TRUE(policy.canFreeCancel(Date(2027, 4, 24), start));  // ровно 7 дней
    EXPECT_EQ(0, policy.penaltyPercentFor(Date(2027, 4, 24), start));
    EXPECT_EQ(30, policy.penaltyPercentFor(Date(2027, 4, 25), start));  // 6 дней: 20 + 10
    EXPECT_EQ(80, policy.penaltyPercentFor(Date(2027, 4, 30), start));  // 1 день: 20 + 60
    EXPECT_EQ(100, policy.penaltyPercentFor(Date(2027, 5, 1), start));  // день выезда: 100
}

// --- Банковская карта ---

namespace {

CreditCard makeCard(const Money& balance) {
    return CreditCard("4111111111111111", "Иван Петров", 12, 2029, "123", balance);
}

}  // namespace

TEST(CreditCardTest, LuhnCheck) {
    EXPECT_TRUE(CreditCard::luhnCheck("4111111111111111"));
    EXPECT_TRUE(CreditCard::luhnCheck("4222222222222"));
    EXPECT_FALSE(CreditCard::luhnCheck("4111111111111112"));   // изменена последняя цифра
    EXPECT_FALSE(CreditCard::luhnCheck("4111-1111-1111-1111")); // нецифровые символы
}

TEST(CreditCardTest, ConstructorValidatesCardData) {
    EXPECT_NO_THROW(makeCard(Money::fromMajor(1000, "RUB")));
    EXPECT_THROW(CreditCard("4111111111111112", "Иван Петров", 12, 2029, "123",
                            Money::fromMajor(1000, "RUB")),
                 InvalidCardDataException);  // не проходит Луна
    EXPECT_THROW(CreditCard("41111111", "Иван Петров", 12, 2029, "123",
                            Money::fromMajor(1000, "RUB")),
                 InvalidCardDataException);  // короткий номер
    EXPECT_THROW(CreditCard("4111111111111111", "Иван Петров", 13, 2029, "123",
                            Money::fromMajor(1000, "RUB")),
                 InvalidCardDataException);  // месяц вне года
    EXPECT_THROW(CreditCard("4111111111111111", "Иван Петров", 12, 2029, "12",
                            Money::fromMajor(1000, "RUB")),
                 InvalidCardDataException);  // короткий CVV
}

TEST(CreditCardTest, ExpiryLastsTillEndOfMonth) {
    const CreditCard card = makeCard(Money::fromMajor(1000, "RUB"));  // до 12/2029
    EXPECT_FALSE(card.isExpiredAt(Date(2029, 12, 31)));  // последний день месяца
    EXPECT_TRUE(card.isExpiredAt(Date(2030, 1, 1)));
}

TEST(CreditCardTest, ChargeAndTopUpBalance) {
    CreditCard card = makeCard(Money::fromMajor(10000, "RUB"));
    card.charge(Money::fromMajor(2500, "RUB"));
    // Остаток проверяем поведением: списание 7 500 проходит, а 7 501 - уже нет
    EXPECT_NO_THROW(card.charge(Money::fromMajor(7500, "RUB")));
    EXPECT_THROW(card.charge(Money::fromMajor(1, "RUB")), InsufficientFundsException);
    card.topUp(Money::fromMajor(500, "RUB"));
    EXPECT_NO_THROW(card.charge(Money::fromMajor(500, "RUB")));
    EXPECT_NE(std::string::npos, card.describe().find("0.00 RUB"));
}

TEST(CreditCardTest, ChargeRejectsWrongCurrencyAndShortage) {
    CreditCard card = makeCard(Money::fromMajor(100, "RUB"));
    EXPECT_THROW(card.charge(Money::fromMajor(50, "USD")), InvalidCardDataException);
    EXPECT_THROW(card.charge(Money::fromMajor(200, "RUB")), InsufficientFundsException);
    card.topUp(Money::fromMajor(100, "RUB"));
    card.charge(Money::fromMajor(200, "RUB"));  // теперь хватает
}

TEST(CreditCardTest, HolderAndMaskedNumber) {
    const CreditCard card = makeCard(Money::fromMajor(100, "RUB"));
    EXPECT_TRUE(card.belongsTo("Иван Петров"));
    EXPECT_FALSE(card.belongsTo("Мария Петрова"));
    EXPECT_EQ("4111 **** **** 1111", card.maskedNumber());
}

// --- Банковский счёт ---

TEST(BankAccountTest, IbanChecksum) {
    EXPECT_TRUE(BankAccount::ibanChecksumValid("DE89370400440532013000"));
    EXPECT_TRUE(BankAccount::ibanChecksumValid("GB29NWBK60161331926819"));
    EXPECT_FALSE(BankAccount::ibanChecksumValid("DE89370400440532013001"));  // битая контрольная
    EXPECT_FALSE(BankAccount::ibanChecksumValid("DE89 3704"));               // короткий и с пробелом
}

TEST(BankAccountTest, ConstructorRejectsBadIban) {
    EXPECT_NO_THROW(BankAccount("DE89370400440532013000", "Сбербанк", "Иван Петров",
                                Money::fromMajor(1000, "RUB")));
    EXPECT_THROW(BankAccount("DE89370400440532013001", "Сбербанк", "Иван Петров",
                             Money::fromMajor(1000, "RUB")),
                 InvalidCardDataException);
}

TEST(BankAccountTest, WithdrawAndDeposit) {
    BankAccount account("DE89370400440532013000", "Сбербанк", "Иван Петров",
                        Money::fromMajor(1000, "RUB"));
    EXPECT_TRUE(account.hasFunds(Money::fromMajor(1000, "RUB")));  // равная сумма доступна
    account.withdraw(Money::fromMajor(700, "RUB"));
    EXPECT_FALSE(account.hasFunds(Money::fromMajor(700, "RUB")));
    EXPECT_THROW(account.withdraw(Money::fromMajor(400, "RUB")), InsufficientFundsException);
    account.deposit(Money::fromMajor(100, "RUB"));
    account.withdraw(Money::fromMajor(400, "RUB"));  // теперь остаток позволяет
}

TEST(BankAccountTest, DescribeMasksIban) {
    const BankAccount account("DE89370400440532013000", "Сбербанк", "Иван Петров",
                              Money::fromMajor(1000, "RUB"));
    EXPECT_NE(std::string::npos, account.describe().find("DE89...3000"));
}

// --- Счёт на оплату ---

TEST(InvoiceTest, TotalsItems) {
    Invoice invoice("INV-0001", Date(2027, 5, 1), Date(2027, 5, 4));
    EXPECT_EQ(Money(0, "BYN"), invoice.total());  // пустой счёт
    invoice.addItem("Тур на двоих", Money::fromMajor(200000, "RUB"));
    invoice.addItem("Страховка", Money::fromMajor(1050, "RUB"));
    EXPECT_EQ(Money::fromMajor(201050, "RUB"), invoice.total());
}

TEST(InvoiceTest, OverdueOnlyWhenUnpaid) {
    Invoice invoice("INV-0001", Date(2027, 5, 1), Date(2027, 5, 4));
    EXPECT_FALSE(invoice.isOverdueAt(Date(2027, 5, 4)));  // срок ещё не вышел
    EXPECT_TRUE(invoice.isOverdueAt(Date(2027, 5, 5)));  // просрочен
    invoice.markPaid();
    EXPECT_FALSE(invoice.isOverdueAt(Date(2027, 5, 5)));  // оплаченный не просрочен
    EXPECT_TRUE(invoice.isPaid());
}

// --- Платежи и процессинг ---

TEST(PaymentTest, LifecycleOfStatuses) {
    Payment payment("PAY-1", Money::fromMajor(200000, "RUB"), PaymentMethod::Card,
                    Date(2027, 5, 1), "оплата BR-0001");
    EXPECT_FALSE(payment.isCompleted());
    EXPECT_EQ(PaymentStatus::Pending, payment.status());

    payment.complete();
    EXPECT_TRUE(payment.isCompleted());
    EXPECT_EQ(PaymentStatus::Completed, payment.status());

    payment.markRefunded();
    EXPECT_EQ(PaymentStatus::Refunded, payment.status());

    Payment failed("PAY-2", Money::fromMajor(1, "RUB"), PaymentMethod::Cash,
                   Date(2027, 5, 1), "наличные в офисе");
    failed.fail("нет сдачи");
    EXPECT_EQ(PaymentStatus::Failed, failed.status());
    EXPECT_NE(std::string::npos, failed.describe().find("нет сдачи"));
}

TEST(PaymentProcessorTest, PayWithCardChargesBalance) {
    PaymentProcessor processor;
    CreditCard card = makeCard(Money::fromMajor(300000, "RUB"));

    const Payment payment = processor.payWithCard(card, Money::fromMajor(200000, "RUB"),
                                                  Date(2027, 5, 1), "оплата BR-0001");
    EXPECT_TRUE(payment.isCompleted());
    EXPECT_EQ("PAY-1", payment.number());
    EXPECT_EQ(1, processor.transactionsCount());
    // Остаток карты не проверяется напрямую, но второе списание покажет его
    EXPECT_NO_THROW(card.charge(Money::fromMajor(100000, "RUB")));  // ровно весь остаток
    EXPECT_THROW(card.charge(Money::fromMajor(1, "RUB")), InsufficientFundsException);
}

TEST(PaymentProcessorTest, PaymentRejectsShortageAndBadAmounts) {
    PaymentProcessor processor;
    CreditCard poorCard = makeCard(Money::fromMajor(100, "RUB"));
    EXPECT_THROW(
        static_cast<void>(processor.payWithCard(poorCard, Money::fromMajor(200, "RUB"),
                                                Date(2027, 5, 1), "не хватает")),
        InsufficientFundsException);

    CreditCard richCard = makeCard(Money::fromMajor(10000000, "RUB"));
    EXPECT_THROW(
        static_cast<void>(processor.payWithCard(richCard, Money(0, "RUB"), Date(2027, 5, 1), "ноль")),
        PaymentFailedException);
    EXPECT_THROW(
        static_cast<void>(processor.payWithCard(richCard, Money::fromMajor(6000000, "RUB"),
                                                Date(2027, 5, 1), "выше лимита")),
        PaymentFailedException);  // лимит процессинга 5 млн руб
}

TEST(PaymentProcessorTest, PayFromAccountWithdraws) {
    PaymentProcessor processor;
    BankAccount account("DE89370400440532013000", "Сбербанк", "Иван Петров",
                        Money::fromMajor(300000, "RUB"));
    const Payment payment = processor.payFromAccount(account, Money::fromMajor(250000, "RUB"),
                                                     Date(2027, 5, 1), "оплата с счёта");
    EXPECT_TRUE(payment.isCompleted());
    EXPECT_EQ(PaymentMethod::BankTransfer, payment.method());
    EXPECT_THROW(
        static_cast<void>(account.withdraw(Money::fromMajor(50001, "RUB"))),
        InsufficientFundsException);  // на счёте осталось ровно 50 000
}

TEST(PaymentProcessorTest, RefundOnlyForCompletedPaymentWithinAmount) {
    PaymentProcessor processor;
    Payment payment("PAY-1", Money::fromMajor(200000, "RUB"), PaymentMethod::Card,
                    Date(2027, 5, 1), "оплата");
    EXPECT_THROW(
        static_cast<void>(processor.refundPayment(payment, Money::fromMajor(200000, "RUB"),
                                                  Date(2027, 5, 2), "возврат")),
        RefundNotAllowedException);  // платёж ещё не проведён

    payment.complete();
    EXPECT_THROW(
        static_cast<void>(processor.refundPayment(payment, Money::fromMajor(200001, "RUB"),
                                                  Date(2027, 5, 2), "возврат")),
        RefundNotAllowedException);  // возврат больше платежа

    const Refund refund = processor.refundPayment(payment, Money::fromMajor(70000, "RUB"),
                                                  Date(2027, 5, 2), "отмена поездки");
    EXPECT_EQ(Money::fromMajor(70000, "RUB"), refund.amount());
    EXPECT_NE(std::string::npos, refund.describe().find("одобрен"));
    EXPECT_EQ(1, processor.transactionsCount());  // возврат записан в журнал
}

TEST(PaymentProcessorTest, CommissionIsOneAndHalfPercent) {
    const PaymentProcessor processor;
    EXPECT_EQ(Money::fromMajor(3000, "RUB"), processor.commissionFor(Money::fromMajor(200000, "RUB")));
    EXPECT_NE(std::string::npos, processor.describe().find("комиссия"));
}

// Тесты базового блока: даты, деньги, конвертер валют, география и документы.

#include "core/Date.hpp"
#include "core/DateRange.hpp"
#include "core/Documents.hpp"
#include "core/Exceptions.hpp"
#include "core/GeoLocation.hpp"
#include "core/Money.hpp"

#include <gtest/gtest.h>

#include "TestData.hpp"

using namespace travel;

// --- Дата ---

TEST(DateTest, CreatesValidDate) {
    const Date date(2027, 5, 1);
    EXPECT_EQ(2027, date.year());
    EXPECT_EQ(5, date.month());
    EXPECT_EQ(1, date.day());
}

TEST(DateTest, AcceptsLeapDayInLeapYear) {
    EXPECT_NO_THROW(Date(2024, 2, 29));
    EXPECT_NO_THROW(Date(2000, 2, 29));
}

TEST(DateTest, RejectsImpossibleDates) {
    EXPECT_THROW(Date(2023, 2, 29), InvalidDateException);   // год невисокосный
    EXPECT_THROW(Date(1900, 2, 29), InvalidDateException);    // сотый год не високосный
    EXPECT_THROW(Date(2027, 13, 1), InvalidDateException);    // месяц вне года
    EXPECT_THROW(Date(2027, 0, 1), InvalidDateException);
    EXPECT_THROW(Date(2027, 4, 31), InvalidDateException);     // в апреле 30 дней
    EXPECT_THROW(Date(1899, 1, 1), InvalidDateException);      // ниже рабочего диапазона
    EXPECT_THROW(Date(2201, 1, 1), InvalidDateException);      // выше рабочего диапазона
}

TEST(DateTest, IsLeapYearFollowsGregorianCalendar) {
    EXPECT_TRUE(Date::isLeapYear(2024));
    EXPECT_TRUE(Date::isLeapYear(2000));
    EXPECT_FALSE(Date::isLeapYear(2023));
    EXPECT_FALSE(Date::isLeapYear(1900));
}

TEST(DateTest, DaysInMonthKnowsAboutLeapYears) {
    EXPECT_EQ(31, Date::daysInMonth(2027, 1));
    EXPECT_EQ(30, Date::daysInMonth(2027, 4));
    EXPECT_EQ(28, Date::daysInMonth(2023, 2));
    EXPECT_EQ(29, Date::daysInMonth(2024, 2));
    EXPECT_EQ(0, Date::daysInMonth(2027, 13));
}

TEST(DateTest, FromStringParsesIsoFormat) {
    const Date date = Date::fromString("2027-05-01");
    EXPECT_EQ(Date(2027, 5, 1), date);
    EXPECT_EQ(Date(2027, 12, 31), Date::fromString("2027-12-31"));
}

TEST(DateTest, FromStringRejectsBrokenInput) {
    EXPECT_THROW(Date::fromString("01.05.2027"), InvalidDateException);  // не тот формат
    EXPECT_THROW(Date::fromString("2027-5-1"), InvalidDateException);    // нет ведущих нулей
    EXPECT_THROW(Date::fromString("2027-05-011"), InvalidDateException); // лишний символ
    EXPECT_THROW(Date::fromString("abcd-ef-gh"), InvalidDateException);  // не числа
    EXPECT_THROW(Date::fromString("2027-13-01"), InvalidDateException);  // месяц не существует
}

TEST(DateTest, ToStringPadsWithZeros) {
    EXPECT_EQ("2027-05-01", Date(2027, 5, 1).toString());
    EXPECT_EQ("2027-12-31", Date(2027, 12, 31).toString());
}

TEST(DateTest, TodayIsInsideAllowedRange) {
    const Date today = Date::today();
    EXPECT_GE(today.year(), Date::MIN_ALLOWED_YEAR);
    EXPECT_LE(today.year(), Date::MAX_ALLOWED_YEAR);
    EXPECT_NO_THROW(Date(today.year(), today.month(), today.day()));
}

TEST(DateTest, ComparesDatesCorrectly) {
    const Date early(2027, 5, 1);
    const Date late(2027, 5, 10);
    EXPECT_TRUE(early.isBefore(late));
    EXPECT_TRUE(late.isAfter(early));
    EXPECT_FALSE(early.isBefore(early));
    EXPECT_FALSE(early.isAfter(early));
    EXPECT_TRUE(early < late);
    EXPECT_TRUE(early == Date(2027, 5, 1));
    EXPECT_FALSE(early == late);
}

TEST(DateTest, IsBetweenIncludesBothBoundaries) {
    const Date from(2027, 5, 1);
    const Date to(2027, 5, 10);
    EXPECT_TRUE(Date(2027, 5, 1).isBetween(from, to));
    EXPECT_TRUE(Date(2027, 5, 10).isBetween(from, to));
    EXPECT_TRUE(Date(2027, 5, 5).isBetween(from, to));
    EXPECT_FALSE(Date(2027, 4, 30).isBetween(from, to));
    EXPECT_FALSE(Date(2027, 5, 11).isBetween(from, to));
}

TEST(DateTest, DaysBetweenIsAbsolute) {
    EXPECT_EQ(9, Date(2027, 5, 1).daysBetween(Date(2027, 5, 10)));
    EXPECT_EQ(9, Date(2027, 5, 10).daysBetween(Date(2027, 5, 1)));
    EXPECT_EQ(0, Date(2027, 5, 1).daysBetween(Date(2027, 5, 1)));
}

TEST(DateTest, DaysBetweenCrossesMonthBoundary) {
    // В невисокосном 2027 году между 31 января и 1 марта ровно 29 дней
    EXPECT_EQ(29, Date(2027, 1, 31).daysBetween(Date(2027, 3, 1)));
    EXPECT_EQ(365, Date(2027, 1, 1).daysBetween(Date(2028, 1, 1)));
}

TEST(DateTest, AddDaysRollsOverMonthBoundary) {
    EXPECT_EQ(Date(2027, 3, 2), Date(2027, 2, 27).addDays(3));
    EXPECT_EQ(Date(2028, 1, 4), Date(2027, 12, 30).addDays(5));
    EXPECT_EQ(Date(2024, 2, 29), Date(2024, 2, 27).addDays(2));
    EXPECT_EQ(Date(2027, 5, 1), Date(2027, 5, 1).addDays(0));
}

// --- Диапазон дат ---

TEST(DateRangeTest, RejectsInvertedRange) {
    EXPECT_THROW(DateRange(Date(2027, 5, 10), Date(2027, 5, 1)), InvalidDateException);
    EXPECT_NO_THROW(DateRange(Date(2027, 5, 1), Date(2027, 5, 1)));
}

TEST(DateRangeTest, ContainsIncludesBothBoundaries) {
    const DateRange range(Date(2027, 5, 1), Date(2027, 5, 10));
    EXPECT_TRUE(range.contains(Date(2027, 5, 1)));
    EXPECT_TRUE(range.contains(Date(2027, 5, 10)));
    EXPECT_TRUE(range.contains(Date(2027, 5, 5)));
    EXPECT_FALSE(range.contains(Date(2027, 4, 30)));
    EXPECT_FALSE(range.contains(Date(2027, 5, 11)));
}

TEST(DateRangeTest, OverlapsDetectsIntersectionAndTouch) {
    const DateRange may(Date(2027, 5, 1), Date(2027, 5, 10));
    EXPECT_TRUE(may.overlaps(DateRange(Date(2027, 5, 5), Date(2027, 5, 20))));
    EXPECT_TRUE(may.overlaps(DateRange(Date(2027, 4, 25), Date(2027, 5, 2))));
    EXPECT_TRUE(may.overlaps(DateRange(Date(2027, 5, 10), Date(2027, 5, 20))));  // касание
    EXPECT_FALSE(may.overlaps(DateRange(Date(2027, 5, 11), Date(2027, 5, 20))));
}

TEST(DateRangeTest, DurationDaysCountsFromStartToEnd) {
    const DateRange range(Date(2027, 5, 1), Date(2027, 5, 10));
    EXPECT_EQ(9, range.durationDays());
}

TEST(DateRangeTest, StartsAfterChecksOnlyBeginning) {
    const DateRange range(Date(2027, 5, 1), Date(2027, 5, 10));
    EXPECT_TRUE(range.startsAfter(Date(2027, 4, 20)));
    EXPECT_FALSE(range.startsAfter(Date(2027, 5, 1)));
    EXPECT_FALSE(range.startsAfter(Date(2027, 5, 15)));
}

TEST(DateRangeTest, ToStringUsesColon) {
    const DateRange range(Date(2027, 5, 1), Date(2027, 5, 10));
    EXPECT_EQ("2027-05-01 : 2027-05-10", range.toString());
}

// --- Деньги ---

TEST(MoneyTest, StoresMinorUnitsAndCurrency) {
    EXPECT_EQ(15000, Money::fromMajor(150, "RUB").minorUnits());
    EXPECT_EQ("RUB", Money(1, "RUB").currencyCode());
    EXPECT_EQ(-250, Money(-250, "RUB").minorUnits());
}

TEST(MoneyTest, RejectsInvalidCurrencyCode) {
    EXPECT_THROW(Money(100, "rub"), CurrencyConversionException);   // строчные буквы
    EXPECT_THROW(Money(100, "RUBX"), CurrencyConversionException);   // длина не три буквы
    EXPECT_THROW(Money(100, ""), CurrencyConversionException);
    EXPECT_THROW(Money(100, "R8B"), CurrencyConversionException);
}

TEST(MoneyTest, AddsAndSubtractsSameCurrency) {
    const Money first = Money::fromMajor(120, "RUB");
    const Money second = Money::fromMajor(30, "RUB");
    EXPECT_EQ(Money::fromMajor(150, "RUB"), first.add(second));
    EXPECT_EQ(Money::fromMajor(90, "RUB"), first.subtract(second));
}

TEST(MoneyTest, RejectsArithmeticAcrossCurrencies) {
    const Money rub = Money::fromMajor(100, "RUB");
    const Money usd = Money::fromMajor(1, "USD");
    EXPECT_THROW(rub.add(usd), CurrencyConversionException);
    EXPECT_THROW(rub.subtract(usd), CurrencyConversionException);
}

TEST(MoneyTest, ChecksNegativeAndZero) {
    EXPECT_TRUE(Money(-1, "RUB").isNegative());
    EXPECT_FALSE(Money(0, "RUB").isNegative());
    EXPECT_TRUE(Money(0, "RUB").isZero());
    EXPECT_FALSE(Money(1, "RUB").isZero());
}

TEST(MoneyTest, ComparesAmountsOfSameCurrency) {
    EXPECT_TRUE(Money::fromMajor(99, "RUB") < Money::fromMajor(100, "RUB"));
    EXPECT_FALSE(Money::fromMajor(100, "RUB") < Money::fromMajor(100, "RUB"));
    EXPECT_THROW(static_cast<void>(Money(1, "RUB") < Money(1, "USD")),
                 CurrencyConversionException);
}

TEST(MoneyTest, MultipliesByIntegerFactor) {
    EXPECT_EQ(Money::fromMajor(3450, "RUB"), Money::fromMajor(1150, "RUB").multipliedBy(3));
}

TEST(MoneyTest, MultipliesByFractionalFactorWithRounding) {
    // 100.00 RUB с сезонной наценкой 3%: 10000 * 1.03 = 10300 минорных единиц
    EXPECT_EQ(Money::fromMajor(103, "RUB"), Money::fromMajor(100, "RUB").multipliedBy(1.03));
}

TEST(MoneyTest, PercentageOfRoundsToNearestMinorUnit) {
    EXPECT_EQ(Money(1500, "RUB"), Money(10000, "RUB").percentageOf(15.0));
    EXPECT_EQ(Money::fromMajor(50, "RUB"), Money::fromMajor(1000, "RUB").percentageOf(5.0));
}

TEST(MoneyTest, WithDiscountPercentSubtractsShare) {
    EXPECT_EQ(Money::fromMajor(700, "RUB"), Money::fromMajor(1000, "RUB").withDiscountPercent(30.0));
    EXPECT_EQ(Money::fromMajor(1000, "RUB"), Money::fromMajor(1000, "RUB").withDiscountPercent(0.0));
}

TEST(MoneyTest, ToStringGroupsDigitsAndKeepsTwoDecimals) {
    EXPECT_EQ("1 234 567.89 RUB", Money(123456789, "RUB").toString());
    EXPECT_EQ("0.00 RUB", Money(0, "RUB").toString());
    EXPECT_EQ("-1.50 RUB", Money(-150, "RUB").toString());
    EXPECT_EQ("12.00 USD", Money(1200, "USD").toString());
}

// --- Конвертер валют ---

TEST(CurrencyConverterTest, HasDefaultRates) {
    const CurrencyConverter converter;
    EXPECT_TRUE(converter.hasRate("BYN"));
    EXPECT_TRUE(converter.hasRate("RUB"));
    EXPECT_TRUE(converter.hasRate("USD"));
    EXPECT_TRUE(converter.hasRate("EUR"));
    EXPECT_FALSE(converter.hasRate("AED"));
}

TEST(CurrencyConverterTest, SameCurrencyConversionKeepsAmount) {
    const CurrencyConverter converter;
    const Money rub = Money::fromMajor(500, "RUB");
    EXPECT_EQ(rub, converter.convert(rub, "RUB"));
}

TEST(CurrencyConverterTest, ConvertsDollarsToRublesThroughByn) {
    // 100 USD -> 320 BYN -> 10 000 RUB, за вычетом комиссии 1.5% = 9 850.00
    const CurrencyConverter converter;
    const Money converted = converter.convert(Money::fromMajor(100, "USD"), "RUB");
    EXPECT_EQ(Money(985000, "RUB"), converted);
}

TEST(CurrencyConverterTest, ConvertsDollarsToEurosThroughByn) {
    // 100 USD -> 320 BYN -> 91.43 EUR, минус комиссия = 90.06 EUR
    const CurrencyConverter converter;
    const Money converted = converter.convert(Money::fromMajor(100, "USD"), "EUR");
    EXPECT_EQ(Money(9006, "EUR"), converted);
}

TEST(CurrencyConverterTest, RejectsUnknownCurrency) {
    const CurrencyConverter converter;
    EXPECT_THROW(converter.convert(Money::fromMajor(100, "USD"), "AED"),
                 CurrencyConversionException);
    EXPECT_THROW(converter.convert(Money::fromMajor(100, "AED"), "RUB"),
                 CurrencyConversionException);
}

TEST(CurrencyConverterTest, AddRateEnablesNewCurrency) {
    CurrencyConverter converter;
    converter.addRate("AED", 25.0);
    EXPECT_TRUE(converter.hasRate("AED"));
    // 1000 RUB -> 32 BYN -> 1.28 AED, минус комиссия = 1.26 AED
    EXPECT_EQ(Money(126, "AED"), converter.convert(Money::fromMajor(1000, "RUB"), "AED"));
}

// --- География ---

TEST(GeoPointTest, ResetsImpossibleCoordinates) {
    const GeoPoint broken(120.0, 300.0);
    EXPECT_DOUBLE_EQ(0.0, broken.latitude());
    EXPECT_DOUBLE_EQ(0.0, broken.longitude());
}

TEST(GeoPointTest, DistanceToItselfIsZero) {
    const GeoPoint moscow(55.7558, 37.6173);
    EXPECT_DOUBLE_EQ(0.0, moscow.distanceTo(moscow));
}

TEST(GeoPointTest, OneDegreeAlongEquatorIsAbout111Km) {
    EXPECT_NEAR(111.19, GeoPoint(0.0, 0.0).distanceTo(GeoPoint(0.0, 1.0)), 0.05);
}

TEST(GeoPointTest, MoscowToSaintPetersburgDistance) {
    const double distance = GeoPoint(55.7558, 37.6173).distanceTo(GeoPoint(59.9375, 30.3139));
    EXPECT_NEAR(634.0, distance, 10.0);
}

TEST(GeoPointTest, IsNearUsesRadiusInKm) {
    const GeoPoint moscow(55.7558, 37.6173);
    const GeoPoint podolsk(55.4312, 37.5457);  // примерно 36 км от Москвы
    EXPECT_TRUE(moscow.isNear(podolsk, 50.0));
    EXPECT_FALSE(moscow.isNear(podolsk, 10.0));
}

TEST(GeoPointTest, MinskReferencePointIsFixed) {
    EXPECT_NEAR(53.9006, MINSK_REFERENCE.latitude(), 1e-9);
    EXPECT_NEAR(27.5590, MINSK_REFERENCE.longitude(), 1e-9);
}

TEST(RoundedDistanceTest, RoundsToNearestKilometer) {
    EXPECT_EQ(112, roundedDistanceKm(111.6));
    EXPECT_EQ(111, roundedDistanceKm(111.4));
    EXPECT_EQ(0, roundedDistanceKm(0.0));
}

TEST(CountryTest, RequiresVisaOnlyForForeignCitizenships) {
    const Country turkey = testdata::makeTurkey();
    EXPECT_FALSE(turkey.requiresVisaFor("Россия"));
    EXPECT_TRUE(turkey.requiresVisaFor("Казахстан"));
}

TEST(CountryTest, DescribeMentionsVisaFreeList) {
    EXPECT_NE(std::string::npos, testdata::makeTurkey().describe().find("TR"));
    const Country closed = testdata::makeEgypt();
    EXPECT_NE(std::string::npos, closed.describe().find("безвизового въезда нет"));
}

TEST(CityTest, DistanceBetweenCitiesFollowsCoordinates) {
    const City moscow("Москва", Country("Россия", "RU", "RUB", {"Россия"}),
                      GeoPoint(55.7558, 37.6173), "SVO");
    const City spb("Санкт-Петербург", Country("Россия", "RU", "RUB", {"Россия"}),
                   GeoPoint(59.9375, 30.3139), "LED");
    EXPECT_NEAR(634.0, moscow.distanceTo(spb), 10.0);
}

TEST(CityTest, SameCountryComparesByIsoCode) {
    const Country russia("Россия", "RU", "RUB", {"Россия"});
    const Country russiaCopy("Российская Федерация", "RU", "RUB", {"Россия"});
    const City moscow("Москва", russia, GeoPoint(55.7558, 37.6173), "SVO");
    const City spb("Санкт-Петербург", russiaCopy, GeoPoint(59.9375, 30.3139), "LED");
    const City hurghada = testdata::makeHurghada();
    EXPECT_TRUE(moscow.isSameCountry(spb));      // код страны совпадает
    EXPECT_FALSE(moscow.isSameCountry(hurghada));
}

TEST(CityTest, DescribeJoinsNameAndCountry) {
    const City hurghada = testdata::makeHurghada();
    EXPECT_EQ("Хургада, Египет", hurghada.describe());
}

// --- Документы ---

TEST(PassportTest, IsValidUntilExpiryDay) {
    const Passport passport("7500123456", "Иван Петров", "Россия",
                            Date(2020, 5, 10), Date(2032, 5, 10));
    EXPECT_TRUE(passport.isValidAt(Date(2032, 5, 10)));
    EXPECT_FALSE(passport.isValidAt(Date(2032, 5, 11)));
}

TEST(PassportTest, DaysLeftAtCountsUntilExpiry) {
    const Passport passport("7500123456", "Иван Петров", "Россия",
                            Date(2020, 5, 10), Date(2032, 5, 10));
    EXPECT_EQ(30, passport.daysLeftAt(Date(2032, 4, 10)));
    EXPECT_EQ(9, passport.daysLeftAt(Date(2032, 5, 1)));
    EXPECT_EQ(0, passport.daysLeftAt(Date(2032, 5, 10)));
}

TEST(PassportTest, TripNeedsHalfYearPassportMargin) {
    const Passport passport("7500123456", "Иван Петров", "Россия",
                            Date(2020, 5, 10), Date(2027, 12, 31));
    EXPECT_TRUE(passport.isValidForTrip(Date(2027, 7, 4)));    // ровно 180 дней запаса
    EXPECT_FALSE(passport.isValidForTrip(Date(2027, 7, 5)));   // запаса 179 дней мало
    EXPECT_FALSE(passport.isValidForTrip(Date(2028, 6, 1)));  // поездка после истечения
}

TEST(PassportTest, DescribeMasksNumber) {
    const Passport passport("7500123456", "Иван Петров", "Россия",
                            Date(2020, 5, 10), Date(2032, 5, 10));
    const std::string text = passport.describe();
    EXPECT_NE(std::string::npos, text.find("7500****"));
    EXPECT_EQ(std::string::npos, text.find("7500123456"));
}

TEST(ContactInfoTest, ValidatesEmail) {
    EXPECT_TRUE(ContactInfo::isValidEmail("ivan.petrov@mail.ru"));
    EXPECT_TRUE(ContactInfo::isValidEmail("abc@sub.domain.org"));
    EXPECT_FALSE(ContactInfo::isValidEmail("ab@x.ru"));       // короткая локальная часть
    EXPECT_FALSE(ContactInfo::isValidEmail("abc@domain"));     // нет точки в домене
    EXPECT_FALSE(ContactInfo::isValidEmail("abc@.ru"));        // точка в начале домена
    EXPECT_FALSE(ContactInfo::isValidEmail("abc@ru."));        // точка в конце домена
    EXPECT_FALSE(ContactInfo::isValidEmail("abc mail@x.ru"));  // пробел в адресе
    EXPECT_FALSE(ContactInfo::isValidEmail("abcmail.ru"));     // нет собаки
}

TEST(ContactInfoTest, ValidatesPhone) {
    EXPECT_TRUE(ContactInfo::isValidPhone("+79161234567"));
    EXPECT_TRUE(ContactInfo::isValidPhone("+7 916 123 45 67"));
    EXPECT_TRUE(ContactInfo::isValidPhone("+1234567890"));     // ровно 10 цифр
    EXPECT_FALSE(ContactInfo::isValidPhone("79161234567"));    // нет плюса
    EXPECT_FALSE(ContactInfo::isValidPhone("+7(916)1234567")); // скобки запрещены
    EXPECT_FALSE(ContactInfo::isValidPhone("+1234567890123")); // 13 цифр
    EXPECT_FALSE(ContactInfo::isValidPhone("+791612345"));     // всего 9 цифр
}

TEST(ContactInfoTest, DescribeJoinsEmailAndPhone) {
    const ContactInfo contact("ivan@mail.ru", "+79161234567");
    EXPECT_EQ("ivan@mail.ru, +79161234567", contact.describe());
}

TEST(AddressTest, FullAddressIncludesApartment) {
    const Address address("Россия", "Москва", "ул. Ленина", "10", "5", "101000");
    EXPECT_EQ("101000, Россия, г. Москва, ул. Ленина, д. 10, кв. 5", address.fullAddress());
}

TEST(AddressTest, FullAddressOmitsEmptyApartment) {
    const Address address("Египет", "Хургада", "ул. Корниш", "12", "", "84551");
    EXPECT_EQ(std::string::npos, address.fullAddress().find("кв."));
}

TEST(AddressTest, SameBuildingIgnoresApartment) {
    const Address first("Россия", "Москва", "ул. Ленина", "10", "5", "101000");
    const Address second("Россия", "Москва", "ул. Ленина", "10", "77", "101000");
    const Address other("Россия", "Москва", "ул. Ленина", "12", "5", "101000");
    EXPECT_TRUE(first.isSameBuilding(second));
    EXPECT_FALSE(first.isSameBuilding(other));
}

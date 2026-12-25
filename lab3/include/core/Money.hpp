#pragma once

#include <map>
#include <string>

#include "core/Exceptions.hpp"

namespace travel {

/**
 * @brief Денежная сумма в минорных единицах валюты (копейках, центах).
 *
 * Сумма хранится целым числом, чтобы не накапливать ошибки округления.
 * Арифметика с разными валютами запрещена и приводит к исключению.
 */
class Money {
public:
    /** Число минорных единиц в одной основной единице валюты. */
    static constexpr int MINOR_PER_MAJOR = 100;
    /** Длина корректного буквенного кода валюты. */
    static constexpr int CURRENCY_CODE_LENGTH = 3;

    /**
     * @brief Создаёт сумму из минорных единиц.
     * @param minorUnits Количество минорных единиц, может быть отрицательным.
     * @param currencyCode Трёхбуквенный код валюты, например BYN или USD.
     * @throw CurrencyConversionException если код валюты некорректен.
     */
    Money(long long minorUnits, const std::string& currencyCode);

    /**
     * @brief Создаёт сумму из основных единиц валюты.
     * @param majorUnits Количество основных единиц, например белорусских рублей.
     * @param currencyCode Трёхбуквенный код валюты.
     */
    static Money fromMajor(long long majorUnits, const std::string& currencyCode);

    long long minorUnits() const { return minorUnits_; }
    const std::string& currencyCode() const { return currencyCode_; }

    /** @brief Складывает суммы одной валюты. */
    Money add(const Money& other) const;

    /** @brief Вычитает сумму той же валюты. */
    Money subtract(const Money& other) const;

    /** @brief Проверяет отрицательность суммы. */
    bool isNegative() const;

    /** @brief Проверяет, что сумма равна нулю. */
    bool isZero() const;

    /** @brief Сравнивает суммы на равенство значений и валют. */
    bool operator==(const Money& other) const;

    /** @brief Проверяет, что сумма меньше другой суммы той же валюты. */
    bool operator<(const Money& other) const;

    /**
     * @brief Умножает сумму на целочисленный множитель.
     * @param factor Множитель, например число туристов.
     */
    Money multipliedBy(int factor) const;

    /**
     * @brief Умножает сумму на дробный коэффициент с округлением.
     * @param factor Коэффициент, например сезонный.
     */
    Money multipliedBy(double factor) const;

    /** @brief Возвращает процент от суммы, округлённый до минорных единиц. */
    Money percentageOf(double percent) const;

    /**
     * @brief Уменьшает сумму на заданный процент.
     * @param percent Процент скидки, от нуля до ста.
     */
    Money withDiscountPercent(double percent) const;

    /** @brief Возвращает сумму строкой с разделителями разрядов. */
    std::string toString() const;

private:
    void ensureSameCurrency(const Money& other) const;

    long long minorUnits_;
    std::string currencyCode_;
};

/**
 * @brief Конвертер валют с таблицей курсов и комиссией.
 *
 * Курсы хранятся по принципу «сколько белорусских рублей в одной единице валюты».
 * Пересчёт идёт через BYN, поэтому все добавленные валюты
 * автоматически конвертируются между собой.
 */
class CurrencyConverter {
public:
    /** Комиссия конвертера по умолчанию, в процентах. */
    static constexpr double DEFAULT_COMMISSION_PERCENT = 1.5;

    CurrencyConverter();

    /** @brief Добавляет или обновляет курс валюты к белорусскому рублю. */
    void addRate(const std::string& currencyCode, double bynsPerUnit);

    /** @brief Проверяет наличие курса для валюты. */
    bool hasRate(const std::string& currencyCode) const;

    /**
     * @brief Переводит сумму в другую валюту по текущим курсам.
     * @param source Исходная сумма.
     * @param targetCode Целевой код валюты.
     * @return Сумма в целевой валюте за вычетом комиссии.
     * @throw CurrencyConversionException если курс не найден.
     */
    Money convert(const Money& source, const std::string& targetCode) const;

    /** @brief Возвращает строку со всеми курсами, удобно для отчётов. */
    std::string describe() const;

private:
    std::map<std::string, double> ratesToByn_;
    double commissionPercent_;
};

}

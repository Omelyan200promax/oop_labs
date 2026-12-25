#pragma once

#include <string>
#include <vector>

#include "core/Date.hpp"
#include "core/Money.hpp"

namespace travel {

/**
 * @brief Банковская карта с проверкой номера по алгоритму Луна.
 */
class CreditCard {
public:
    /** Границы длины номера карты. */
    static constexpr int MIN_NUMBER_LENGTH = 13;
    static constexpr int MAX_NUMBER_LENGTH = 19;
    /** Длина кода проверки на обратной стороне. */
    static constexpr int CVV_LENGTH = 3;

    CreditCard(const std::string& number, const std::string& holderName, int expiryMonth,
               int expiryYear, const std::string& cvv, const Money& balance);

    /**
     * @brief Проверяет номер карты алгоритмом Луна.
     * @param number Номер карты цифрами.
     */
    static bool luhnCheck(const std::string& number);

    /** @brief Проверяет, что карта не просрочена на дату. */
    bool isExpiredAt(const Date& date) const;

    /**
     * @brief Списывает сумму с карты.
     * @param amount Сумма списания, в валюте карты.
     * @throw InvalidCardDataException если валюта не совпадает с картой.
     * @throw InsufficientFundsException если денег на карте не хватает.
     */
    void charge(const Money& amount);

    /** @brief Пополняет карту, например возвратом средств. */
    void topUp(const Money& amount);

    /** @brief Проверяет, что карта оформлена на названного держателя. */
    bool belongsTo(const std::string& name) const;

    /** @brief Возвращает замаскированный номер вида 4276 **** **** 3336. */
    std::string maskedNumber() const;

    /** @brief Возвращает holderName и замаскированный номер. */
    std::string describe() const;

private:
    std::string number_;
    std::string holderName_;
    int expiryMonth_;
    int expiryYear_;
    std::string cvv_;
    Money balance_;
};

/**
 * @brief Банковский счёт с проверкой IBAN и переводами.
 */
class BankAccount {
public:
    /** Минимальная и максимальная длина IBAN. */
    static constexpr int MIN_IBAN_LENGTH = 15;
    static constexpr int MAX_IBAN_LENGTH = 31;

    BankAccount(const std::string& iban, const std::string& bankName, const std::string& ownerName,
                const Money& balance);

    /**
     * @brief Проверяет контрольную сумму IBAN, остаток деления на 97.
     * @param iban Номер счёта с кодом страны и проверочными цифрами.
     */
    static bool ibanChecksumValid(const std::string& iban);

    /**
     * @brief Списывает сумму со счёта.
     * @param amount Сумма списания.
     * @throw InsufficientFundsException если остатка не хватает.
     */
    void withdraw(const Money& amount);

    /** @brief Зачисляет сумму на счёт. */
    void deposit(const Money& amount);

    /** @brief Проверяет, что остатка хватает на сумму. */
    bool hasFunds(const Money& amount) const;

    /** @brief Возвращает счёт с замаскированным номером. */
    std::string describe() const;

private:
    std::string iban_;
    std::string bankName_;
    std::string ownerName_;
    Money balance_;
};

/**
 * @brief Строка счёта: наименование услуги и сумма.
 */
class InvoiceItem {
public:
    InvoiceItem(const std::string& description, const Money& amount);

    const std::string& description() const { return description_; }
    const Money& amount() const { return amount_; }

    /** @brief Возвращает строку вида: перелёт, 24 000.00 BYN. */
    std::string describe() const;

private:
    std::string description_;
    Money amount_;
};

/**
 * @brief Счёт на оплату с позициями и сроком оплаты.
 */
class Invoice {
public:
    /** Срок оплаты счёта по умолчанию, в днях от выписки. */
    static constexpr int DEFAULT_DUE_DAYS = 3;

    Invoice(const std::string& number, const Date& issueDate, const Date& dueDate);

    const std::string& number() const { return number_; }

    /** @brief Добавляет позицию в счёт. */
    void addItem(const std::string& description, const Money& amount);

    /** @brief Считает итоговую сумму счёта по всем позициям. */
    Money total() const;

    /** @brief Помечает счёт оплаченным. */
    void markPaid();

    /** @brief Проверяет, что счёт уже оплачен. */
    bool isPaid() const { return paid_; }

    /** @brief Проверяет, что срок оплаты счёта истёк, а счёт не оплачен. */
    bool isOverdueAt(const Date& date) const;

    /** @brief Возвращает счёт списком позиций с итогом. */
    std::string describe() const;

private:
    std::string number_;
    Date issueDate_;
    Date dueDate_;
    bool paid_;
    std::vector<InvoiceItem> items_;
};

}

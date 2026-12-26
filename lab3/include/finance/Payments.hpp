#pragma once

#include <string>
#include <vector>

#include "core/Date.hpp"
#include "finance/Finance.hpp"
#include "core/Money.hpp"

namespace travel {

/** @brief Способ оплаты. */
enum class PaymentMethod {
    Card,
    BankTransfer,
    Cash,
    LoyaltyPoints
};

/** @brief Возвращает русское название способа оплаты. */
std::string paymentMethodName(PaymentMethod method);

/** @brief Состояние платежа. */
enum class PaymentStatus {
    Pending,
    Completed,
    Failed,
    Refunded
};

/** @brief Возвращает русское название состояния платежа. */
std::string paymentStatusName(PaymentStatus status);

/** @brief Состояние возврата средств. */
enum class RefundStatus {
    Requested,
    Approved,
    Rejected
};

/** @brief Возвращает русское название состояния возврата. */
std::string refundStatusName(RefundStatus status);

/**
 * @brief Платёж: сумма, способ, состояние и дата.
 */
class Payment {
public:
    Payment(const std::string& number, const Money& amount, PaymentMethod method,
            const Date& paymentDate, const std::string& note);

    const std::string& number() const { return number_; }
    const Money& amount() const { return amount_; }
    PaymentMethod method() const { return method_; }
    PaymentStatus status() const { return status_; }

    /** @brief Переводит платёж из ожидания в успешно проведённый. */
    void complete();

    /**
     * @brief Отмечает платёж проваленным с причиной.
     * @param reason Причина отказа процессинга.
     */
    void fail(const std::string& reason);

    /** @brief Отмечает, что по платежу сделан возврат средств. */
    void markRefunded();

    /** @brief Проверяет, что платёж успешно прошёл. */
    bool isCompleted() const;

    /** @brief Возвращает описание платежа с состоянием. */
    std::string describe() const;

private:
    std::string number_;
    Money amount_;
    PaymentMethod method_;
    PaymentStatus status_;
    Date paymentDate_;
    std::string note_;
    std::string failReason_;
};

/**
 * @brief Запись журнала операций процессинга платежей.
 */
class PaymentTransaction {
public:
    PaymentTransaction(const std::string& number, PaymentMethod method, const Money& amount,
                       const Date& operationDate, const std::string& note, bool isRefund);

    const std::string& number() const { return number_; }

    /** @brief Проверяет, что запись описывает возврат, а не оплату. */
    bool isRefund() const { return isRefund_; }

    /** @brief Возвращает описание операции журнала. */
    std::string describe() const;

private:
    std::string number_;
    PaymentMethod method_;
    Money amount_;
    Date operationDate_;
    std::string note_;
    bool isRefund_;
};

/**
 * @brief Возврат средств по платежу с причиной и решением.
 */
class Refund {
public:
    Refund(const std::string& paymentNumber, const Money& amount, const std::string& reason,
           const Date& requestedAt);

    const Money& amount() const { return amount_; }

    /** @brief Одобряет возврат к перечислению. */
    void approve();

    /** @brief Отклоняет возврат. */
    void reject();

    /** @brief Возвращает описание возврата с состоянием. */
    std::string describe() const;

private:
    std::string paymentNumber_;
    Money amount_;
    std::string reason_;
    RefundStatus status_;
    Date requestedAt_;
};

/**
 * @brief Процессинг платежей: карты, счета, комиссия и журнал.
 */
class PaymentProcessor {
public:
    /** Комиссия процессинга по умолчанию, в процентах. */
    static constexpr double DEFAULT_COMMISSION_PERCENT = 1.5;
    /** Максимальная сумма одного платежа, в основных единицах валюты. */
    static constexpr long long MAX_PAYMENT_MAJOR_UNITS = 5000000;

    PaymentProcessor();

    /**
     * @brief Проводит оплату с банковской карты.
     * @param card Карта, с которой списываем.
     * @param amount Сумма платежа.
     * @param date Дата платежа.
     * @param note Назначение платежа.
     * @return Успешно завершённый платёж.
     * @throw PaymentFailedException если сумма превышает лимит.
     * @throw InsufficientFundsException если на карте не хватает денег.
     */
    Payment payWithCard(CreditCard& card, const Money& amount, const Date& date,
                       const std::string& note);

    /**
     * @brief Проводит оплату списанием со счёта.
     * @param account Счёт плательщика.
     * @param amount Сумма платежа.
     * @param date Дата платежа.
     * @param note Назначение платежа.
     * @return Успешно завершённый платёж.
     * @throw PaymentFailedException если сумма превышает лимит.
     * @throw InsufficientFundsException если на счёте не хватает денег.
     */
    Payment payFromAccount(BankAccount& account, const Money& amount, const Date& date,
                           const std::string& note);

    /**
     * @brief Оформляет возврат по ранее пройденному платежу.
     * @param payment Платёж, по которому возвращаем деньги.
     * @param amount Сумма возврата.
     * @param date Дата решения.
     * @param reason Причина возврата.
     * @return Одобренный возврат.
     * @throw RefundNotAllowedException если платёж не пройден или сумма больше платежа.
     */
    Refund refundPayment(const Payment& payment, const Money& amount, const Date& date,
                         const std::string& reason);

    /** @brief Считает комиссию процессинга с суммы. */
    Money commissionFor(const Money& amount) const;

    /** @brief Возвращает число операций в журнале. */
    int transactionsCount() const { return static_cast<int>(transactions_.size()); }

    /** @brief Возвращает сводку по комиссии и числу операций. */
    std::string describe() const;

private:
    /**
     * @brief Заводит платёж и записывает операцию в журнал.
     *
     * Общая часть для оплаты картой и со счёта.
     */
    Payment registerPayment(const Money& amount, PaymentMethod method, const Date& date,
                            const std::string& note);

    double commissionPercent_;
    int nextPaymentNumber_;
    std::vector<PaymentTransaction> transactions_;
};

}

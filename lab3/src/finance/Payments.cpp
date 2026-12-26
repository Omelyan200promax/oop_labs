#include "finance/Payments.hpp"

#include <sstream>

#include "core/Exceptions.hpp"

namespace travel {

std::string paymentMethodName(PaymentMethod method) {
    switch (method) {
        case PaymentMethod::Card:
            return "карта";
        case PaymentMethod::BankTransfer:
            return "со счёта";
        case PaymentMethod::LoyaltyPoints:
            return "бонусные баллы";
        default:
            return "наличные";
    }
}

std::string paymentStatusName(PaymentStatus status) {
    switch (status) {
        case PaymentStatus::Completed:
            return "проведён";
        case PaymentStatus::Failed:
            return "не прошёл";
        case PaymentStatus::Refunded:
            return "возвращён";
        default:
            return "ожидает";
    }
}

std::string refundStatusName(RefundStatus status) {
    switch (status) {
        case RefundStatus::Approved:
            return "одобрен";
        case RefundStatus::Rejected:
            return "отклонён";
        default:
            return "на рассмотрении";
    }
}

Payment::Payment(const std::string& number, const Money& amount, PaymentMethod method,
                 const Date& paymentDate, const std::string& note)
    : number_(number),
      amount_(amount),
      method_(method),
      status_(PaymentStatus::Pending),
      paymentDate_(paymentDate),
      note_(note) {
}

void Payment::complete() {
    status_ = PaymentStatus::Completed;
}

void Payment::fail(const std::string& reason) {
    status_ = PaymentStatus::Failed;
    failReason_ = reason;
}

void Payment::markRefunded() {
    status_ = PaymentStatus::Refunded;
}

bool Payment::isCompleted() const {
    return status_ == PaymentStatus::Completed;
}

std::string Payment::describe() const {
    std::ostringstream stream;
    stream << "Платёж " << number_ << ": " << amount_.toString() << ", "
           << paymentMethodName(method_) << ", " << paymentDate_.toString() << ", "
           << paymentStatusName(status_) << ", " << note_;
    if (!failReason_.empty()) {
        stream << " (причина: " << failReason_ << ")";
    }
    return stream.str();
}

PaymentTransaction::PaymentTransaction(const std::string& number, PaymentMethod method,
                                       const Money& amount, const Date& operationDate,
                                       const std::string& note, bool isRefund)
    : number_(number),
      method_(method),
      amount_(amount),
      operationDate_(operationDate),
      note_(note),
      isRefund_(isRefund) {
}

std::string PaymentTransaction::describe() const {
    std::ostringstream stream;
    stream << number_ << ": " << (isRefund_ ? "возврат " : "оплата ") << amount_.toString() << " ("
           << paymentMethodName(method_) << "), " << operationDate_.toString() << ", " << note_;
    return stream.str();
}

Refund::Refund(const std::string& paymentNumber, const Money& amount, const std::string& reason,
               const Date& requestedAt)
    : paymentNumber_(paymentNumber),
      amount_(amount),
      reason_(reason),
      status_(RefundStatus::Requested),
      requestedAt_(requestedAt) {
}

void Refund::approve() {
    status_ = RefundStatus::Approved;
}

void Refund::reject() {
    status_ = RefundStatus::Rejected;
}

std::string Refund::describe() const {
    std::ostringstream stream;
    stream << "Возврат по платежу " << paymentNumber_ << ": " << amount_.toString() << ", "
           << refundStatusName(status_) << ", причина: " << reason_;
    return stream.str();
}

PaymentProcessor::PaymentProcessor()
    : commissionPercent_(DEFAULT_COMMISSION_PERCENT), nextPaymentNumber_(1) {
}

Payment PaymentProcessor::payWithCard(CreditCard& card, const Money& amount, const Date& date,
                                       const std::string& note) {
    Payment payment = registerPayment(amount, PaymentMethod::Card, date, note);
    // Списание с карты выполняет сам класс карты, включая проверку остатка
    card.charge(amount);
    payment.complete();
    return payment;
}

Payment PaymentProcessor::payFromAccount(BankAccount& account, const Money& amount,
                                         const Date& date, const std::string& note) {
    Payment payment = registerPayment(amount, PaymentMethod::BankTransfer, date, note);
    account.withdraw(amount);
    payment.complete();
    return payment;
}

Refund PaymentProcessor::refundPayment(const Payment& payment, const Money& amount,
                                       const Date& date, const std::string& reason) {
    if (!payment.isCompleted()) {
        throw RefundNotAllowedException("возврат возможен только по проведённому платежу");
    }
    if (payment.amount().currencyCode() != amount.currencyCode() ||
        payment.amount() < amount) {
        throw RefundNotAllowedException("сумма возврата больше суммы платежа");
    }
    Refund refund(payment.number(), amount, reason, date);
    refund.approve();
    transactions_.emplace_back("TR-" + std::to_string(transactions_.size() + 1),
                               payment.method(), amount, date, "возврат: " + reason, true);
    return refund;
}

Money PaymentProcessor::commissionFor(const Money& amount) const {
    return amount.percentageOf(commissionPercent_);
}

std::string PaymentProcessor::describe() const {
    std::ostringstream stream;
    stream << "Процессинг: комиссия " << commissionPercent_ << "%, операций в журнале: "
           << transactions_.size();
    return stream.str();
}

Payment PaymentProcessor::registerPayment(const Money& amount, PaymentMethod method,
                                          const Date& date, const std::string& note) {
    if (amount.isNegative() || amount.isZero()) {
        throw PaymentFailedException("сумма платежа должна быть положительной");
    }
    const bool exceedsLimit =
        amount.minorUnits() / Money::MINOR_PER_MAJOR > MAX_PAYMENT_MAJOR_UNITS;
    if (exceedsLimit) {
        throw PaymentFailedException("сумма платежа превышает лимит процессинга");
    }
    const std::string paymentNumber = "PAY-" + std::to_string(nextPaymentNumber_++);
    transactions_.emplace_back("TR-" + std::to_string(transactions_.size() + 1), method, amount,
                               date, note, false);
    return Payment(paymentNumber, amount, method, date, note);
}

}

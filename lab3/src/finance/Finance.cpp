#include "finance/Finance.hpp"

#include <cctype>
#include <sstream>

#include "core/Exceptions.hpp"

namespace travel {

namespace {

// Последний месяц года для проверки срока действия карты
constexpr int DECEMBER = 12;

}

CreditCard::CreditCard(const std::string& number, const std::string& holderName, int expiryMonth,
                       int expiryYear, const std::string& cvv, const Money& balance)
    : number_(number), holderName_(holderName), expiryMonth_(expiryMonth),
      expiryYear_(expiryYear), cvv_(cvv), balance_(balance) {
    const bool numberOk = number_.length() >= MIN_NUMBER_LENGTH &&
                          number_.length() <= MAX_NUMBER_LENGTH && luhnCheck(number_);
    const bool monthOk = expiryMonth_ >= 1 && expiryMonth_ <= DECEMBER;
    const bool cvvOk = cvv_.length() == CVV_LENGTH;
    if (!numberOk || !monthOk || !cvvOk) {
        throw InvalidCardDataException("неверный номер, месяц или CVV карты");
    }
}

bool CreditCard::luhnCheck(const std::string& number) {
    // Алгоритм Луна: удваиваем каждую вторую цифру с конца,
    // сумма всех цифр должна делиться на десять
    int sum = 0;
    bool doubleDigit = false;
    for (auto it = number.rbegin(); it != number.rend(); ++it) {
        if (!std::isdigit(static_cast<unsigned char>(*it))) {
            return false;
        }
        int digit = *it - '0';
        if (doubleDigit) {
            digit *= 2;
            if (digit > 9) {
                digit -= 9;
            }
        }
        sum += digit;
        doubleDigit = !doubleDigit;
    }
    return sum % 10 == 0;
}

bool CreditCard::isExpiredAt(const Date& date) const {
    // Карта действует до последнего дня указанного месяца
    const int lastDay = Date::daysInMonth(expiryYear_, expiryMonth_);
    const Date expiryEnd(expiryYear_, expiryMonth_, lastDay);
    return date.isAfter(expiryEnd);
}

void CreditCard::charge(const Money& amount) {
    if (amount.currencyCode() != balance_.currencyCode()) {
        throw InvalidCardDataException("валюта списания не совпадает с валютой карты");
    }
    if (balance_ < amount) {
        throw InsufficientFundsException("на карте " + balance_.toString() + ", требуется " +
                                         amount.toString());
    }
    balance_ = balance_.subtract(amount);
}

void CreditCard::topUp(const Money& amount) {
    balance_ = balance_.add(amount);
}

bool CreditCard::belongsTo(const std::string& name) const {
    return holderName_ == name;
}

std::string CreditCard::maskedNumber() const {
    // Показываем только первые четыре и последние четыре цифры
    std::string masked = number_.substr(0, 4) + " **** **** " + number_.substr(number_.length() - 4);
    return masked;
}

std::string CreditCard::describe() const {
    return "Карта " + maskedNumber() + ", держатель: " + holderName_ + ", остаток: " +
           balance_.toString();
}

BankAccount::BankAccount(const std::string& iban, const std::string& bankName,
                         const std::string& ownerName, const Money& balance)
    : iban_(iban), bankName_(bankName), ownerName_(ownerName), balance_(balance) {
    const bool ibanOk = iban_.length() >= MIN_IBAN_LENGTH && iban_.length() <= MAX_IBAN_LENGTH &&
                        ibanChecksumValid(iban_);
    if (!ibanOk) {
        throw InvalidCardDataException("IBAN не проходит проверку контрольной суммы");
    }
}

bool BankAccount::ibanChecksumValid(const std::string& iban) {
    // Проверка IBAN: переносим код страны и контрольные цифры в конец,
    // заменяем буквы числами и проверяем делимость на 97
    std::string rearranged = iban.substr(4) + iban.substr(0, 4);
    long remainder = 0;
    for (const char symbol : rearranged) {
        if (std::isdigit(static_cast<unsigned char>(symbol))) {
            remainder = (remainder * 10 + (symbol - '0')) % 97;
        } else if (std::isupper(static_cast<unsigned char>(symbol))) {
            remainder = (remainder * 100 + (symbol - 'A' + 10)) % 97;
        } else {
            return false;
        }
    }
    return remainder == 1;
}

void BankAccount::withdraw(const Money& amount) {
    if (!hasFunds(amount)) {
        throw InsufficientFundsException("на счёте " + balance_.toString() + ", требуется " +
                                         amount.toString());
    }
    balance_ = balance_.subtract(amount);
}

void BankAccount::deposit(const Money& amount) {
    balance_ = balance_.add(amount);
}

bool BankAccount::hasFunds(const Money& amount) const {
    // Баланс должен быть не меньше суммы списания, равные суммы тоже доступны
    return !(balance_ < amount);
}

std::string BankAccount::describe() const {
    // В открытом выводе оставляем только начало и хвост номера счёта
    const std::string masked = iban_.substr(0, 4) + "..." + iban_.substr(iban_.length() - 4);
    return "Счёт " + masked + " в " + bankName_ + ", владелец: " + ownerName_ + ", остаток: " +
           balance_.toString();
}

InvoiceItem::InvoiceItem(const std::string& description, const Money& amount)
    : description_(description), amount_(amount) {
}

std::string InvoiceItem::describe() const {
    return description_ + ": " + amount_.toString();
}

Invoice::Invoice(const std::string& number, const Date& issueDate, const Date& dueDate)
    : number_(number), issueDate_(issueDate), dueDate_(dueDate), paid_(false) {
}

void Invoice::addItem(const std::string& description, const Money& amount) {
    items_.emplace_back(description, amount);
}

Money Invoice::total() const {
    if (items_.empty()) {
        return Money(0, "BYN");
    }
    Money sum = items_.front().amount();
    for (size_t index = 1; index < items_.size(); ++index) {
        sum = sum.add(items_[index].amount());
    }
    return sum;
}

void Invoice::markPaid() {
    paid_ = true;
}

bool Invoice::isOverdueAt(const Date& date) const {
    return !paid_ && date.isAfter(dueDate_);
}

std::string Invoice::describe() const {
    std::ostringstream stream;
    stream << "Счёт " << number_ << " от " << issueDate_.toString() << ", оплатить до "
           << dueDate_.toString() << ", позиций: " << items_.size() << ", итог: "
           << total().toString() << (paid_ ? ", оплачен" : ", ждёт оплаты");
    return stream.str();
}

}

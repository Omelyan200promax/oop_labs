#include "communication/Notifications.hpp"

#include <sstream>

#include "people/Person.hpp"
#include "catalog/Tour.hpp"

namespace travel {

const std::string NotificationService::BOOKING_CONFIRMED_CODE = "BOOKING_CONFIRMED";
const std::string NotificationService::PAYMENT_RECEIVED_CODE = "PAYMENT_RECEIVED";
const std::string NotificationService::REFUND_ISSUED_CODE = "REFUND_ISSUED";
const std::string NotificationService::PROMO_ANNOUNCEMENT_CODE = "PROMO_ANNOUNCEMENT";

std::string notificationStatusName(NotificationStatus status) {
    switch (status) {
        case NotificationStatus::Sent:
            return "отправлено";
        case NotificationStatus::Failed:
            return "не отправлено";
        default:
            return "в очереди";
    }
}

NotificationTemplate::NotificationTemplate(const std::string& code, const std::string& subject,
                                            const std::string& body)
    : code_(code), subject_(subject), body_(body) {
}

std::string NotificationTemplate::render(const std::string& recipientName,
                                         const std::string& details) const {
    std::string text = body_;
    const std::string placeholder = "{name}";
    const size_t placeholderPosition = text.find(placeholder);
    if (placeholderPosition != std::string::npos) {
        text.replace(placeholderPosition, placeholder.length(), recipientName);
    }
    text += "\n" + details;
    return text;
}

std::string NotificationTemplate::describe() const {
    return code_ + ": " + subject_;
}

EmailNotification::EmailNotification(const std::string& to, const std::string& subject,
                                     const std::string& body)
    : to_(to), subject_(subject), body_(body), status_(NotificationStatus::Queued) {
}

bool EmailNotification::send() {
    // Письмо уходит только на корректный адрес, иначе помечаем провалом
    if (!ContactInfo::isValidEmail(to_)) {
        status_ = NotificationStatus::Failed;
        return false;
    }
    status_ = NotificationStatus::Sent;
    return true;
}

std::string EmailNotification::describe() const {
    return "Письмо " + to_ + ", тема: " + subject_ + ", " + notificationStatusName(status_);
}

SmsNotification::SmsNotification(const std::string& phone, const std::string& text)
    : phone_(phone), text_(text), status_(NotificationStatus::Queued) {
}

bool SmsNotification::send() {
    if (!ContactInfo::isValidPhone(phone_)) {
        status_ = NotificationStatus::Failed;
        return false;
    }
    status_ = NotificationStatus::Sent;
    return true;
}

std::string SmsNotification::describe() const {
    return "СМС на " + phone_ + ": " + text_ + ", " + notificationStatusName(status_);
}

void NotificationService::registerTemplate(const NotificationTemplate& templateToRegister) {
    // insert_or_assign не требует конструктора по умолчанию у шаблона
    templates_.insert_or_assign(templateToRegister.code(), templateToRegister);
}

void NotificationService::notifyBookingEvent(const Booking& booking,
                                             const std::string& templateCode,
                                             const std::string& details) {
    const NotificationTemplate* letterTemplate = findTemplate(templateCode);
    if (letterTemplate == nullptr) {
        return;
    }
    const Customer* customer = booking.customer();
    EmailNotification letter(customer->contact().email(),
                             letterTemplate->subject() + ": " + booking.number(),
                             letterTemplate->render(customer->fullName(), details));
    letter.send();
    history_.push_back(letter.describe());
}

int NotificationService::broadcastPromo(const PromoCode& promo,
                                        const std::vector<Customer*>& customers) {
    const NotificationTemplate* letterTemplate = findTemplate(PROMO_ANNOUNCEMENT_CODE);
    if (letterTemplate == nullptr) {
        return 0;
    }
    int sentCount = 0;
    for (const Customer* customer : customers) {
        EmailNotification letter(customer->contact().email(), letterTemplate->subject(),
                                 letterTemplate->render(customer->fullName(), promo.describe()));
        if (letter.send()) {
            ++sentCount;
        }
        history_.push_back(letter.describe());
    }
    return sentCount;
}

void NotificationService::clearHistory() {
    history_.clear();
}

const NotificationTemplate* NotificationService::findTemplate(const std::string& code) const {
    const auto templateIterator = templates_.find(code);
    return templateIterator == templates_.end() ? nullptr : &templateIterator->second;
}

}

#pragma once

#include <map>
#include <string>
#include <vector>

#include "booking/Booking.hpp"
#include "core/Money.hpp"
#include "finance/Pricing.hpp"

namespace travel {

class Customer;

/** @brief Состояние отправки уведомления. */
enum class NotificationStatus {
    Queued,
    Sent,
    Failed
};

/** @brief Возвращает русское название состояния уведомления. */
std::string notificationStatusName(NotificationStatus status);

/**
 * @brief Шаблон письма с подстановкой имени клиента.
 *
 * В тексте шаблона плейсхолдер {name} заменяется на имя получателя.
 */
class NotificationTemplate {
public:
    NotificationTemplate(const std::string& code, const std::string& subject,
                         const std::string& body);

    const std::string& code() const { return code_; }
    const std::string& subject() const { return subject_; }

    /**
     * @brief Заполняет шаблон данными получателя.
     * @param recipientName Имя клиента, подставляется вместо плейсхолдера.
     * @param details Дополнительная информация, добавляется в конец письма.
     * @return Готовый текст письма.
     */
    std::string render(const std::string& recipientName, const std::string& details) const;

    /** @brief Возвращает код и тему шаблона. */
    std::string describe() const;

private:
    std::string code_;
    std::string subject_;
    std::string body_;
};

/**
 * @brief Письмо на почту клиента с темой и текстом.
 */
class EmailNotification {
public:
    EmailNotification(const std::string& to, const std::string& subject, const std::string& body);

    const std::string& to() const { return to_; }

    /**
     * @brief Отправляет письмо, проверив адрес получателя.
     * @return true, если адрес корректен и письмо ушло.
     */
    bool send();

    /** @brief Возвращает адрес, тему и состояние письма. */
    std::string describe() const;

private:
    std::string to_;
    std::string subject_;
    std::string body_;
    NotificationStatus status_;
};

/**
 * @brief СМС-сообщение клиенту о событии поездки.
 */
class SmsNotification {
public:
    SmsNotification(const std::string& phone, const std::string& text);

    /**
     * @brief Отправляет сообщение, проверив номер телефона.
     * @return true, если номер корректен и сообщение ушло.
     */
    bool send();

    /** @brief Возвращает номер и состояние сообщения. */
    std::string describe() const;

private:
    std::string phone_;
    std::string text_;
    NotificationStatus status_;
};

/**
 * @brief Служба рассылки уведомлений о событиях бронирования.
 *
 * Хранит библиотеку шаблонов и журнал отправленных сообщений.
 */
class NotificationService {
public:
    /** Коды стандартных шаблонов, регистрируются при старте системы. */
    static const std::string BOOKING_CONFIRMED_CODE;
    static const std::string PAYMENT_RECEIVED_CODE;
    static const std::string REFUND_ISSUED_CODE;
    static const std::string PROMO_ANNOUNCEMENT_CODE;

    /** @brief Регистрирует шаблон в библиотеке службы. */
    void registerTemplate(const NotificationTemplate& templateToRegister);

    /**
     * @brief Отправляет письмо клиенту бронирования.
     * @param booking Бронирование, по которому произошло событие.
     * @param templateCode Код шаблона письма.
     * @param details Дополнительная информация о событии.
     */
    void notifyBookingEvent(const Booking& booking, const std::string& templateCode,
                            const std::string& details);

    /**
     * @brief Рассылает всем клиентам анонс промокода.
     * @param promo Анонсируемый промокод.
     * @param customers Список клиентов агентства.
     * @return Число успешно отправленных писем.
     */
    int broadcastPromo(const PromoCode& promo, const std::vector<Customer*>& customers);

    /** @brief Возвращает журнал отправленных писем. */
    const std::vector<std::string>& history() const { return history_; }

    /** @brief Очищает журнал уведомлений. */
    void clearHistory();

private:
    /** @brief Ищет шаблон по коду или возвращает нулевой указатель. */
    const NotificationTemplate* findTemplate(const std::string& code) const;

    std::map<std::string, NotificationTemplate> templates_;
    std::vector<std::string> history_;
};

}

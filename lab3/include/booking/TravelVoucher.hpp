#pragma once

#include <string>

#include "booking/Booking.hpp"
#include "core/Date.hpp"

namespace travel {

/**
 * @brief Путёвка: итоговый документ, выдаваемый после полной оплаты.
 *
 * Путёвка подтверждает право группы на поездку и действует
 * ограниченное время после выдачи.
 */
class TravelVoucher {
public:
    /** Срок действия путёвки после выдачи, в днях. */
    static constexpr int DEFAULT_VALID_DAYS = 365;

    /**
     * @brief Выдаёт путёвку по бронированию.
     * @param number Номер путёвки.
     * @param booking Оплаченное бронирование.
     * @param issueDate Дата выдачи.
     */
    TravelVoucher(const std::string& number, const Booking* booking, const Date& issueDate);

    const std::string& number() const { return number_; }
    const Booking* booking() const { return booking_; }

    /** @brief Проверяет, что путёвка действует на указанную дату. */
    bool isValidAt(const Date& date) const;

    /**
     * @brief Отмечает путёвку использованной по факту поездки.
     * @param useDate Дата использования.
     * @throw InvalidBookingDataException если срок действия уже вышел.
     */
    void markUsedAt(const Date& useDate);

    /** @brief Возвращает описание путёвки с номером брони и сроком. */
    std::string describe() const;

private:
    std::string number_;
    const Booking* booking_;
    Date issueDate_;
    Date validUntil_;
    bool used_;
};

}

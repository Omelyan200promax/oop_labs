#pragma once

#include <memory>
#include <string>
#include <vector>

#include "booking/Booking.hpp"
#include "core/Date.hpp"
#include "core/Money.hpp"

namespace travel {

class Customer;
class Tour;

/**
 * @brief Менеджер бронирований: нумерует, хранит и меняет статусы.
 *
 * Все бронирования агентства живут в менеджере, остальные службы
 * получают их по номеру или списком по клиенту.
 */
class BookingManager {
public:
    BookingManager();

    /**
     * @brief Создаёт бронирование и считает его стоимость.
     * @param customer Клиент поездки.
     * @param tour Выбранный тур.
     * @param participants Состав группы туристов.
     * @param agent Агент сделки, может быть нулевым.
     * @param calculator Калькулятор цен.
     * @param creationDate Дата создания заявки.
     * @return Ссылка на созданное бронирование.
     * @throw InvalidBookingDataException если паспорт клиента не годится
     *        или группа составлена неправильно.
     * @throw TourNotAvailableException если в туре нет мест.
     */
    Booking& createBooking(Customer* customer, Tour* tour,
                          const std::vector<BookingParticipant>& participants, Agent* agent,
                          const PriceCalculator& calculator, const Date& creationDate);

    /**
     * @brief Отменяет бронирование и считает возврат по правилам тура.
     * @param bookingNumber Номер бронирования.
     * @param reason Причина отмены.
     * @param cancellationDate Дата отмены.
     * @return Сумма возврата по политике отмены тура.
     * @throw BookingNotFoundException если номер не найден.
     * @throw InvalidBookingDataException если бронирование уже закрыто.
     */
    Money cancelBooking(const std::string& bookingNumber, const std::string& reason,
                        const Date& cancellationDate);

    /**
     * @brief Подтверждает бронирование.
     * @throw BookingNotFoundException если номер не найден.
     */
    Booking& confirmBooking(const std::string& bookingNumber);

    /**
     * @brief Помечает поездку завершённой.
     * @throw BookingNotFoundException если номер не найден.
     */
    Booking& markBookingCompleted(const std::string& bookingNumber);

    /**
     * @brief Находит бронирование по номеру.
     * @throw BookingNotFoundException если номер не найден.
     */
    Booking& findBooking(const std::string& bookingNumber);

    /** @brief Возвращает все бронирования клиента. */
    std::vector<Booking*> bookingsOfCustomer(const Customer* customer) const;

    /** @brief Считает число бронирований в указанном статусе. */
    int countByStatus(BookingStatus status) const;

    /** @brief Считает суммарную выручку по оплаченным бронированиям. */
    Money paidRevenue() const;

    /** @brief Возвращает число всех бронирований. */
    int bookingsCount() const { return static_cast<int>(bookings_.size()); }

private:
    std::string nextBookingNumber();

    std::vector<std::unique_ptr<Booking>> bookings_;
    int nextBookingNumber_;
};

}

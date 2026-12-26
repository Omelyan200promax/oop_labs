#pragma once

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "core/Date.hpp"
#include "catalog/Insurance.hpp"
#include "core/Money.hpp"
#include "finance/Payments.hpp"
#include "finance/Pricing.hpp"

namespace travel {

class Agent;
class Customer;
class Excursion;
class Tour;

/** @brief Состояние бронирования. */
enum class BookingStatus {
    New,
    Confirmed,
    Paid,
    Cancelled,
    Completed
};

/** @brief Возвращает русское название состояния бронирования. */
std::string bookingStatusName(BookingStatus status);

/**
 * @brief Участник поездки: имя, дата рождения и данные паспорта.
 *
 * Взрослость участника определяется по возрасту на дату вылета,
 * детям автоматически применяется понижающий коэффициент цены.
 */
class BookingParticipant {
public:
    BookingParticipant(const std::string& fullName, const Date& birthDate,
                       const std::string& passportNumber);

    const std::string& fullName() const { return fullName_; }

    /** @brief Считает возраст участника на указанную дату. */
    int ageAt(const Date& onDate) const;

    /** @brief Проверяет, что участник совершеннолетний на указанную дату. */
    bool isAdultOn(const Date& onDate) const;

    /** @brief Возвращает имя, возраст и паспорт участника строкой. */
    std::string describe(const Date& onDate) const;

private:
    std::string fullName_;
    Date birthDate_;
    std::string passportNumber_;
};

/**
 * @brief Бронирование тура группой туристов.
 *
 * Хранит состав группы, выбранные услуги и полную стоимость,
 * переводит бронирование по статусам от заявки до завершения поездки.
 */
class Booking {
public:
    /**
     * @brief Создаёт бронирование со статусом новой заявки.
     * @param number Номер бронирования.
     * @param customer Клиент, оформивший поездку.
     * @param tour Выбранный тур.
     * @param agent Агент, ведущий сделку, может быть нулевым.
     * @param participants Состав группы.
     * @param creationDate Дата создания заявки.
     */
    Booking(const std::string& number, Customer* customer, Tour* tour, Agent* agent,
            const std::vector<BookingParticipant>& participants, const Date& creationDate);

    const std::string& number() const { return number_; }
    Customer* customer() const { return customer_; }
    Tour* tour() const { return tour_; }
    BookingStatus status() const { return status_; }
    const Money& totalPrice() const { return totalPrice_; }
    const Money& paidAmount() const { return paidAmount_; }
    const std::string& roomNumber() const { return roomNumber_; }

    /** @brief Возвращает число участников группы. */
    int participantCount() const { return static_cast<int>(participants_.size()); }

    /** @brief Считает число взрослых участников на дату вылета. */
    int adultsCount() const;

    /** @brief Считает число участников-детей на дату вылета. */
    int childrenCount() const;

    /**
     * @brief Добавляет участника в группу и бронирует место в туре.
     * @param participant Новый участник.
     * @throw TourNotAvailableException если места в туре кончились.
     */
    void addParticipant(const BookingParticipant& participant);

    /**
     * @brief Бронирует комнату в отеле тура под группу.
     * @throw InvalidBookingDataException если у тура нет отеля.
     * @throw RoomNotAvailableException если подходящих комнат нет.
     */
    void bookHotelRoom();

    /**
     * @brief Занимает места в эконом-классе на рейсе тура.
     * @param seatCount Число мест, по одному на участника.
     * @throw InvalidBookingDataException если у тура нет перелёта.
     * @throw SeatNotAvailableException если мест на рейсе не хватает.
     */
    void reserveFlightSeats(int seatCount);

    /**
     * @brief Прикрепляет страховку к бронированию.
     * @param policy Оформленный на клиента полис.
     */
    void attachInsurance(const InsurancePolicy& policy);

    /**
     * @brief Применяет промокод к бронированию.
     * @param promo Промокод со скидкой.
     * @param activationDate Дата активации.
     * @throw InvalidPromoCodeException если промокод не действует.
     */
    void applyPromoCode(PromoCode& promo, const Date& activationDate);

    /**
     * @brief Добавляет дополнительную экскурсию за отдельную плату.
     * @param excursion Выбранная экскурсия.
     * @param ticketCount Число билетов.
     * @throw ExcursionFullException если мест на экскурсии нет.
     */
    void addExtraExcursion(Excursion& excursion, int ticketCount);

    /**
     * @brief Прикрепляет пройденный платёж к бронированию.
     * @param payment Платёж из процессинга.
     */
    void attachPayment(const Payment& payment);

    /**
     * @brief Возвращает платёж по бронированию, если он уже прошёл.
     *
     * Используется при оформлении возврата средств.
     */
    const Payment* payment() const;

    /**
     * @brief Пересчитывает полную стоимость поездки.
     * @param calculator Калькулятор цен с сезонной таблицей.
     */
    void recalculateTotal(const PriceCalculator& calculator);

    /**
     * @brief Подтверждает бронирование после проверки состава.
     * @throw InvalidBookingDataException если группа пуста или без взрослых.
     */
    void confirm();

    /**
     * @brief Регистрирует оплату по бронированию.
     * @param amount Внесённая сумма.
     * @throw InvalidBookingDataException если бронирование не подтверждено.
     */
    void registerPayment(const Money& amount);

    /** @brief Проверяет, полностью ли оплачена поездка. */
    bool isFullyPaid() const;

    /**
     * @brief Отменяет бронирование и возвращает ресурсы.
     *
     * Освобождаются места в туре, на рейсе, комната в отеле и
     * билеты на дополнительные экскурсии.
     * @param reason Причина отмены.
     * @throw InvalidBookingDataException если бронирование уже закрыто.
     */
    void cancel(const std::string& reason);

    /** @brief Помечает поездку завершённой после возвращения. */
    void markCompleted();

    /** @brief Возвращает краткую сводку по бронированию. */
    std::string describe() const;

private:
    /** @brief Считает стоимость выбранных дополнительных экскурсий. */
    Money extraExcursionsCost() const;

    /** @brief Освобождает все ресурсы, занятые бронированием. */
    void releaseResources();

    std::string number_;
    Customer* customer_;
    Tour* tour_;
    Agent* agent_;
    std::vector<BookingParticipant> participants_;
    std::vector<std::pair<Excursion*, int>> extraExcursions_;
    std::optional<InsurancePolicy> insurance_;
    std::optional<PromoCode> promo_;
    std::optional<Payment> payment_;
    std::string roomNumber_;
    std::vector<std::string> flightSeatLabels_;
    BookingStatus status_;
    Date creationDate_;
    Money totalPrice_;
    Money paidAmount_;
    std::string cancellationReason_;
};

}

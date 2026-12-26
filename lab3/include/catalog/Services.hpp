#pragma once

#include <string>
#include <vector>

#include "core/Date.hpp"
#include "core/Documents.hpp"
#include "core/GeoLocation.hpp"
#include "core/Money.hpp"

namespace travel {

class Guide;

/** @brief Тип трансфера до отеля. */
enum class TransferType {
    Private,
    Group,
    PublicTransport
};

/** @brief Возвращает русское название типа трансфера. */
std::string transferTypeName(TransferType type);

/**
 * @brief Трансфер: доставка туристов между аэропортом и отелем.
 */
class Transfer {
public:
    /** Минимальное число мест, которое имеет смысл бронировать. */
    static constexpr int MIN_SEATS_TO_RESERVE = 1;

    Transfer(TransferType type, const Address& from, const Address& to,
             const std::string& vehicleModel, const Money& pricePerSeat, int totalSeats);

    TransferType type() const { return type_; }

    /** @brief Проверяет, что трансфер индивидуальный, а не групповой. */
    bool isPrivate() const;

    /** @brief Возвращает число свободных мест в трансфере. */
    int freeSeatsCount() const;

    /**
     * @brief Бронирует места в трансфере.
     * @param seatCount Сколько мест нужно.
     * @throw TransferFullException если свободных мест не хватает.
     */
    void reserveSeats(int seatCount);

    /**
     * @brief Считает стоимость трансфера на группу.
     * @param persons Число пассажиров.
     */
    Money priceForGroup(int persons) const;

    /** @brief Возвращает описание маршрута трансфера с ценой. */
    std::string describe() const;

private:
    TransferType type_;
    Address from_;
    Address to_;
    std::string vehicleModel_;
    Money pricePerSeat_;
    int totalSeats_;
    int bookedSeats_;
};

/**
 * @brief Экскурсия с гидом, датой проведения и лимитом группы.
 */
class Excursion {
public:
    /** Нормальная и максимальная длительность экскурсии, в часах. */
    static constexpr int NORMAL_DURATION_HOURS = 4;
    static constexpr int MAX_DURATION_HOURS = 12;

    /**
     * @brief Создаёт экскурсию и ставит её в календарь гида.
     * @param title Название экскурсии.
     * @param city Город проведения.
     * @param guide Гид, который проведёт экскурсию.
     * @param scheduleDate Дата проведения.
     * @param durationHours Длительность в часах.
     * @param pricePerPerson Цена за человека.
     * @param maxParticipants Лимит группы.
     * @param description Краткое описание программы.
     */
    Excursion(const std::string& title, const City& city, Guide* guide, const Date& scheduleDate,
              int durationHours, const Money& pricePerPerson, int maxParticipants,
              const std::string& description);

    const std::string& title() const { return title_; }
    const Date& scheduleDate() const { return scheduleDate_; }
    const Money& pricePerPerson() const { return pricePerPerson_; }
    int bookedParticipants() const { return bookedParticipants_; }

    /** @brief Проверяет, что в группе есть место на указанное число людей. */
    bool hasFreeSlots(int personCount) const;

    /** @brief Проверяет, что экскурсия проходит в названную дату. */
    bool isOnDate(const Date& date) const;

    /**
     * @brief Бронирует места в группе экскурсии.
     * @param personCount Сколько мест нужно.
     * @throw ExcursionFullException если мест не хватает.
     */
    void reservePlaces(int personCount);

    /** @brief Возвращает занятые места обратно в продажу. */
    void releasePlaces(int personCount);

    /** @brief Возвращает имя гида, ведущего экскурсию. */
    std::string guideName() const;

    /** @brief Проверяет, что экскурсию ведёт указанный гид. */
    bool isGuidedBy(const Guide* guide) const;

    /** @brief Возвращает описание экскурсии с ценой и местами. */
    std::string describe() const;

private:
    std::string title_;
    City city_;
    Guide* guide_;
    Date scheduleDate_;
    int durationHours_;
    Money pricePerPerson_;
    int maxParticipants_;
    int bookedParticipants_;
    std::string description_;
};

}

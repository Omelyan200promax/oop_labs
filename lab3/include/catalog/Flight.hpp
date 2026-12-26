#pragma once

#include <string>
#include <vector>

#include "catalog/AirTransport.hpp"
#include "core/Date.hpp"
#include "core/Money.hpp"

namespace travel {

class Airport;

/**
 * @brief Рейс с компоновкой мест и динамической ценой.
 *
 * Места создаются из компоновки борта при создании рейса. Цена билета
 * растёт ступенями по мере заполняемости салона.
 */
class Flight {
public:
    /** Шаг роста цены, в процентах от базовой. */
    static constexpr int PRICE_STEP_PERCENT = 3;
    /** Каждые столько процентов заполнения салона цена растёт на один шаг. */
    static constexpr int OCCUPANCY_STEP_PERCENT = 10;
    /** Потолок роста цены относительно базовой, в процентах. */
    static constexpr int MAX_PRICE_INCREASE_PERCENT = 30;
    /** Часов в сутках, для расчёта длительности перелёта. */
    static constexpr int HOURS_PER_DAY = 24;
    /** Полный процент, используется в расчёте заполняемости. */
    static constexpr int FULL_PERCENT = 100;

    /**
     * @brief Создаёт рейс и раскладывает места по компоновке борта.
     * @param number Номер рейса, например AL-101.
     * @param airline Авиакомпания-перевозчик.
     * @param aircraft Борт с компоновкой салона.
     * @param origin Аэропорт вылета.
     * @param destination Аэропорт прилёта.
     * @param departureDate Дата вылета.
     * @param departureHour Час вылета.
     * @param arrivalDate Дата прилёта, может отличаться при ночном перелёте.
     * @param arrivalHour Час прилёта.
     * @param basePrice Базовая цена билета в эконом-классе.
     * @param freeBaggageKg Норма бесплатного багажа.
     */
    Flight(const std::string& number, const Airline& airline, const Aircraft& aircraft,
           const Airport* origin, const Airport* destination, const Date& departureDate,
           int departureHour, const Date& arrivalDate, int arrivalHour, const Money& basePrice,
           int freeBaggageKg);

    const std::string& number() const { return number_; }
    const Date& departureDate() const { return departureDate_; }
    const Money& basePrice() const { return basePrice_; }

    /** @brief Считает длительность перелёта в часах с учётом ночного перехода. */
    int durationHours() const;

    /** @brief Возвращает число свободных мест на рейсе. */
    int freeSeatsCount() const;

    /** @brief Проверяет полную распроданность рейса. */
    bool isFullyBooked() const;

    /**
     * @brief Бронирует свободное место нужного класса.
     * @param seatClass Требуемый класс обслуживания.
     * @param preferWindow Приоритет места у иллюминатора.
     * @return Метка занятого места, например 12A.
     * @throw SeatNotAvailableException если мест класса нет.
     */
    std::string reserveSeat(SeatClass seatClass, bool preferWindow);

    /**
     * @brief Освобождает место по метке.
     * @param seatLabel Метка вида 12A.
     * @throw InvalidBookingDataException если место не найдено.
     */
    void releaseSeat(const std::string& seatLabel);

    /**
     * @brief Возвращает текущую цену эконом-места с наценкой за заполняемость.
     */
    Money currentPrice() const;

    /** @brief Возвращает сводку по рейсу с ценой и свободными местами. */
    std::string describe() const;

private:
    /**
     * @brief Ищет свободное место класса, при желании только у окна.
     * @return Указатель на место или nullptr, если подходящих нет.
     */
    Seat* findFreeSeat(SeatClass seatClass, bool windowOnly);

    std::string number_;
    Airline airline_;
    Aircraft aircraft_;
    const Airport* origin_;
    const Airport* destination_;
    Date departureDate_;
    int departureHour_;
    Date arrivalDate_;
    int arrivalHour_;
    Money basePrice_;
    int freeBaggageKg_;
    std::vector<Seat> seats_;
};

}

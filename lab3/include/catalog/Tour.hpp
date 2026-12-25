#pragma once

#include <string>
#include <vector>

#include "catalog/Accommodation.hpp"
#include "finance/CancellationPolicy.hpp"
#include "core/Date.hpp"
#include "core/GeoLocation.hpp"
#include "catalog/Itinerary.hpp"
#include "core/Money.hpp"
#include "catalog/Services.hpp"

namespace travel {

class Flight;
class Hotel;
class SearchFilter;

/** @brief Состояние продаж тура. */
enum class TourStatus {
    Draft,
    OpenForSale,
    Closed
};

/** @brief Возвращает русское название состояния продаж тура. */
std::string tourStatusName(TourStatus status);/**
 * @brief Тур: направление, отель, перелёт, маршрут, питание и места.
 *
 * Центральный класс каталога: тур связывает вместе всё, из чего
 * складывается поездка, хранит число свободных мест и правила отмены.
 */
class Tour {
public:
    /** Максимальное число туристов в одной группе тура. */
    static constexpr int MAX_GROUP_SIZE = 50;

    /**
     * @brief Создаёт тур и открывает его продажи.
     * @param number Номер тура в каталоге, например TR-01.
     * @param title Название тура для каталога.
     * @param destination Город направления.
     * @param departureDate Дата вылета.
     * @param nights Число ночей тура.
     * @param basePricePerPerson Базовая цена за взрослого, без сезонности.
     * @param seatsTotal Общее число мест в группе.
     * @param hotel Отель проживания.
     * @param flight Перелёт до места отдыха.
     * @param itinerary Маршрут поездки.
     * @param mealPlan План питания.
     */
    Tour(const std::string& number, const std::string& title, const City& destination,
         const Date& departureDate, int nights, const Money& basePricePerPerson, int seatsTotal,
         Hotel* hotel, Flight* flight, const Itinerary& itinerary, const MealPlan& mealPlan);

    const std::string& number() const { return number_; }
    const std::string& title() const { return title_; }
    const City& destination() const { return destination_; }
    const Date& departureDate() const { return departureDate_; }
    int nights() const { return nights_; }
    const Money& basePricePerPerson() const { return basePricePerPerson_; }
    TourStatus status() const { return status_; }
    const CancellationPolicy& cancellationPolicy() const { return cancellationPolicy_; }

    /** @brief Проверяет, что к туру привязан отель. */
    bool hasHotel() const { return hotel_ != nullptr; }

    /** @brief Возвращает отель проживания тура. */
    Hotel* hotel() const { return hotel_; }

    /** @brief Возвращает перелёт тура. */
    Flight* flight() const { return flight_; }

    /** @brief Возвращает звёздность отеля или ноль, если отель не назначен. */
    int hotelStars() const;

    /** @brief Возвращает рейтинг отеля или ноль, если отель не назначен. */
    double hotelRating() const;

    /** @brief Дата возвращения: вылет плюс все ночи тура. */
    Date returnDate() const;

    /** @brief Возвращает число свободных мест в туре. */
    int freeSeats() const;

    /** @brief Проверяет, что в туре ещё есть места. */
    bool isAvailable() const;

    /** @brief Открывает продажи тура. */
    void openSales();

    /** @brief Закрывает продажи тура. */
    void closeSales();

    /**
     * @brief Резервирует места в туре под бронирование.
     * @param seatCount Число туристов.
     * @throw TourNotAvailableException если мест не хватает или тур закрыт.
     */
    void reserveSeats(int seatCount);

    /** @brief Возвращает зарезервированные места в продажу. */
    void releaseSeats(int seatCount);

    /**
     * @brief Проверяет соответствие тура критериям поиска.
     * @param filter Фильтр, собранный пользователем.
     * @return true, если тур подходит под все заданные условия.
     */
    bool matches(const SearchFilter& filter) const;

    /** @brief Добавляет экскурсию в стоимость тура. */
    void addIncludedExcursion(Excursion& excursion);

    /** @brief Добавляет трансфер в пакет тура. */
    void addTransfer(const Transfer& transfer);

    /** @brief Проверяет, есть ли в туре включённые экскурсии. */
    bool hasIncludedExcursions() const;

    /** @brief Возвращает сводку по туру для каталога. */
    std::string describe() const;

    /** @brief Возвращает подробную карточку тура со всем составом поездки. */
    std::string describeFull() const;

private:
    /** @brief Проверяет, что места можно резервировать. */
    void ensureSalesOpen() const;

    std::string number_;
    std::string title_;
    City destination_;
    Date departureDate_;
    int nights_;
    Money basePricePerPerson_;
    int seatsTotal_;
    int seatsBooked_;
    TourStatus status_;
    Hotel* hotel_;
    Flight* flight_;
    Itinerary itinerary_;
    MealPlan mealPlan_;
    std::vector<Excursion*> includedExcursions_;
    std::vector<Transfer> transfers_;
    CancellationPolicy cancellationPolicy_;
};

}

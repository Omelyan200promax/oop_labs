#pragma once

#include <string>
#include <vector>

#include "core/Documents.hpp"
#include "core/Money.hpp"

namespace travel {

/** @brief Тип питания в туре. */
enum class MealType {
    NoMeals,
    Breakfast,
    HalfBoard,
    AllInclusive
};

/** @brief Возвращает русское название типа питания. */
std::string mealTypeName(MealType type);

/** @brief Тип номера отеля. */
enum class RoomType {
    Standard,
    Deluxe,
    Suite,
    FamilyRoom
};

/** @brief Возвращает русское название типа номера. */
std::string roomTypeName(RoomType type);

/** @brief Состояние номера: свободен, забронирован, на обслуживании. */
enum class RoomStatus {
    Free,
    Booked,
    Maintenance
};

/** @brief Возвращает русское название состояния номера. */
std::string roomStatusName(RoomStatus status);

/**
 * @brief План питания: тип и цена за день на человека.
 */
class MealPlan {
public:
    MealPlan(MealType type, const Money& pricePerDayPerPerson, bool includedIntoTour);

    MealType type() const { return type_; }

    /** @brief Проверяет, входит ли питание в стоимость тура. */
    bool isIncluded() const { return includedIntoTour_; }

    /**
     * @brief Считает стоимость питания на весь срок.
     * @param days Число дней питания.
     * @param persons Число туристов.
     */
    Money totalFor(int days, int persons) const;

    /** @brief Возвращает описание плана питания с ценой. */
    std::string describe() const;

private:
    MealType type_;
    Money pricePerDayPerPerson_;
    bool includedIntoTour_;
};

/**
 * @brief Номер отеля с вместимостью, ценой за ночь и удобствами.
 */
class Room {
public:
    Room(const std::string& number, RoomType roomType, int capacity,
         const Money& pricePerNight, const std::vector<std::string>& amenities);

    const std::string& number() const { return number_; }
    RoomType roomType() const { return roomType_; }
    RoomStatus status() const { return status_; }

    /** @brief Проверяет, что номер свободен. */
    bool isAvailable() const;

    /** @brief Проверяет наличие удобства, например кондиционера. */
    bool hasAmenity(const std::string& amenity) const;

    /** @brief Проверяет, что номер вмещает столько гостей. */
    bool fitsGuests(int guests) const;

    /**
     * @brief Бронирует номер.
     * @throw RoomNotAvailableException если номер занят или на обслуживании.
     */
    void book();

    /** @brief Возвращает номер в свободные. */
    void release();

    /** @brief Считает стоимость проживания на несколько ночей. */
    Money priceForNights(int nights) const;

    /** @brief Возвращает описание номера с ценой и удобствами. */
    std::string describe() const;

private:
    std::string number_;
    RoomType roomType_;
    int capacity_;
    Money pricePerNight_;
    std::vector<std::string> amenities_;
    RoomStatus status_;
};

/**
 * @brief Отель с номерным фондом, звёздностью и рейтингом гостей.
 */
class Hotel {
public:
    /** Минимальная и максимальная звёздность отеля. */
    static constexpr int MIN_STARS = 1;
    static constexpr int MAX_STARS = 5;
    /** Границы шкалы оценки гостей. */
    static constexpr int MIN_RATING = 1;
    static constexpr int MAX_RATING = 5;

    Hotel(const std::string& name, int stars, const Address& address);

    const std::string& name() const { return name_; }
    int stars() const { return stars_; }
    const Address& address() const { return address_; }

    /** @brief Добавляет номер в фонд отеля. */
    void addRoom(const Room& room);

    /** @brief Возвращает число свободных номеров. */
    int freeRoomsCount() const;

    /**
     * @brief Ищет свободный номер под число гостей.
     * @param guests Число гостей, которых надо разместить.
     * @return Указатель на номер или nullptr, если подходящих нет.
     */
    const Room* findFreeRoom(int guests) const;

    /**
     * @brief Бронирует любой свободный номер под число гостей.
     * @param guests Число гостей.
     * @return Номер забронированной комнаты.
     * @throw RoomNotAvailableException если подходящих номеров нет.
     */
    std::string bookFreeRoom(int guests);

    /**
     * @brief Освобождает номер по его номеру.
     * @param roomNumber Номер комнаты, например 205.
     */
    void releaseRoom(const std::string& roomNumber);

    /**
     * @brief Добавляет оценку гостя в рейтинг отеля.
     * @param rating Оценка от единицы до пяти.
     * @throw InvalidReviewDataException если оценка вне шкалы.
     */
    void addRating(int rating);

    /** @brief Возвращает среднюю оценку гостей или ноль без оценок. */
    double averageRating() const;

    /** @brief Возвращает категорию отеля с звёздами, например 5*. */
    std::string starCategory() const;

    /** @brief Возвращает справку об отеле с фондом и рейтингом. */
    std::string describe() const;

private:
    /** @brief Ищет свободный номер под число гостей для бронирования. */
    Room* findFreeRoomFor(int guests);

    std::string name_;
    int stars_;
    Address address_;
    std::vector<Room> rooms_;
    int ratingSum_;
    int ratingCount_;
};

}

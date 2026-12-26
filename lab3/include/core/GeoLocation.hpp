#pragma once

#include <string>
#include <vector>

namespace travel {

/**
 * @brief Точка на карте в географических координатах.
 *
 * Расстояние между точками считается по формуле гаверсинусов,
 * как это принято в системах поиска направлений.
 */
class GeoPoint {
public:
    /** Средний радиус Земли в километрах. */
    static constexpr double EARTH_RADIUS_KM = 6371.0;
    /** Множитель перевода градусов в радианы. */
    static constexpr double DEGREES_TO_RADIANS = 3.14159265358979323846 / 180.0;

    GeoPoint(double latitude, double longitude);

    double latitude() const { return latitude_; }
    double longitude() const { return longitude_; }

    /**
     * @brief Считает расстояние до другой точки по большому кругу.
     * @param other Вторая точка.
     * @return Расстояние в километрах.
     */
    double distanceTo(const GeoPoint& other) const;

    /** @brief Проверяет, что точка попадает в круг заданного радиуса. */
    bool isNear(const GeoPoint& other, double radiusKm) const;

private:
    double latitude_;
    double longitude_;
};

/**
 * @brief Страна с правилами въезда и валютой.
 *
 * Список гражданств с безвизовым въездом нужен, чтобы система могла
 * подсказать туристу, потребуется ли виза.
 */
class Country {
public:
    Country(const std::string& name, const std::string& isoCode,
            const std::string& currencyCode, const std::vector<std::string>& visaFreeCitizenships);

    const std::string& name() const { return name_; }
    const std::string& isoCode() const { return isoCode_; }
    const std::string& currencyCode() const { return currencyCode_; }

    /**
     * @brief Проверяет, нужна ли туристу виза для въезда в страну.
     * @param citizenship Гражданство туриста строкой, как записано в паспорте.
     * @return true, если виза требуется.
     */
    bool requiresVisaFor(const std::string& citizenship) const;

    /** @brief Возвращает краткое описание страны для каталога. */
    std::string describe() const;

private:
    std::string name_;
    std::string isoCode_;
    std::string currencyCode_;
    std::vector<std::string> visaFreeCitizenships_;
};

/**
 * @brief Город направления с координатами и кодом аэропорта.
 */
class City {
public:
    City(const std::string& name, const Country& country, const GeoPoint& position,
         const std::string& airportCode);

    const std::string& name() const { return name_; }
    const Country& country() const { return country_; }
    const std::string& airportCode() const { return airportCode_; }

    /**
     * @brief Считает расстояние до другого города по координатам.
     * @param other Второй город.
     * @return Расстояние в километрах.
     */
    double distanceTo(const City& other) const;

    /** @brief Проверяет, что города находятся в одной стране. */
    bool isSameCountry(const City& other) const;

    /** @brief Возвращает название города вместе со страной. */
    std::string describe() const;

private:
    std::string name_;
    Country country_;
    GeoPoint position_;
    std::string airportCode_;
};

/** Точка отсчёта для оценки дальности направления, координаты Минска. */
extern const GeoPoint MINSK_REFERENCE;

/** @brief Округляет расстояние до целых километров для вывода. */
int roundedDistanceKm(double distanceKm);

}

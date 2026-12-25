#pragma once

#include <string>

namespace travel {

/**
 * @brief Аэропорт с кодом ИАТА и городом расположения.
 */
class Airport {
public:
    /** Длина кода ИАТА, три латинские буквы. */
    static constexpr int IATA_CODE_LENGTH = 3;

    Airport(const std::string& code, const std::string& name, const std::string& cityName,
            int terminalCount);

    const std::string& code() const { return code_; }
    const std::string& name() const { return name_; }

    /** @brief Проверяет, что аэропорт обслуживает названный город. */
    bool servesCity(const std::string& cityName) const;

    /** @brief Возвращает код, название и город аэропорта. */
    std::string describe() const;

private:
    std::string code_;
    std::string name_;
    std::string cityName_;
    int terminalCount_;
};

/**
 * @brief Авиакомпания с показателем пунктуальности и размером флота.
 */
class Airline {
public:
    /** Порог пунктуальности, ниже которого рейсы ненадёжны, в процентах. */
    static constexpr int POOR_ON_TIME_PERCENT = 80;
    /** Порог пунктуальности отличной авиакомпании, в процентах. */
    static constexpr int EXCELLENT_ON_TIME_PERCENT = 95;

    Airline(const std::string& name, const std::string& code, double onTimePercent,
            int aircraftCount);

    const std::string& name() const { return name_; }
    const std::string& code() const { return code_; }

    /** @brief Возвращает оценку надёжности: отлично, хорошо или низкая. */
    std::string reliabilityLevel() const;

    /** @brief Учитывает постановку нового борта во флот. */
    void registerAircraftAdded();

    /** @brief Возвращает краткую справку об авиакомпании. */
    std::string describe() const;

private:
    std::string name_;
    std::string code_;
    double onTimePercent_;
    int aircraftCount_;
};

/** @brief Класс места на борту: эконом, бизнес или первый. */
enum class SeatClass {
    Economy,
    Business,
    First
};

/** @brief Возвращает русское название класса места. */
std::string seatClassName(SeatClass seatClass);

/**
 * @brief Воздушное судно: модель, компоновка рядов по классам.
 */
class Aircraft {
public:
    Aircraft(const std::string& model, const std::string& registrationNumber, int businessRows,
             int economyRows);

    const std::string& model() const { return model_; }

    /** @brief Возвращает число бизнес-рядов в компоновке. */
    int businessRows() const { return businessRows_; }

    /** @brief Возвращает число эконом-рядов в компоновке. */
    int economyRows() const { return economyRows_; }

    /**
     * @brief Возвращает строку букв кресел ряда для класса обслуживания.
     * @param seatClass Класс, для которого нужны буквы.
     */
    static std::string rowLetters(SeatClass seatClass);

    /** @brief Возвращает общее число мест на борту по компоновке. */
    int totalSeats() const;

    /** @brief Проверяет, что ряд существует в компоновке. */
    bool hasRow(int row) const;

    /** @brief Возвращает описание компоновки салона. */
    std::string configurationDescription() const;

    /** @brief Возвращает модель и бортовой номер судна. */
    std::string describe() const;

private:
    std::string model_;
    std::string registrationNumber_;
    int businessRows_;
    int economyRows_;
};

/**
 * @brief Конкретное место в ряду с классом обслуживания и занятостью.
 */
class Seat {
public:
    Seat(int row, char letter, SeatClass seatClass);

    int row() const { return row_; }
    SeatClass seatClass() const { return seatClass_; }
    bool isOccupied() const { return occupied_; }

    /** @brief Метка места вида 12A. */
    std::string label() const;

    /** @brief Проверяет, что место у иллюминатора. */
    bool isWindowSeat() const;

    /** @brief Проверяет, что место у прохода. */
    bool isAisleSeat() const;

    /**
     * @brief Занимает место.
     * @throw SeatNotAvailableException если место уже занято.
     */
    void reserve();

    /** @brief Освобождает место. */
    void release();

private:
    int row_;
    char letter_;
    SeatClass seatClass_;
    bool occupied_;
};

}

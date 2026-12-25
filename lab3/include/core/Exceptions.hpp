#pragma once

#include <stdexcept>
#include <string>

namespace travel {

/**
 * @brief Базовый класс всех собственных исключений системы бронирования.
 *
 * Наследники формируют осмысленные сообщения об ошибках предметной
 * области. Перехват базового типа позволяет одним блоком catch обработать
 * любую ошибку, поднявшуюся из недр системы.
 */
class TravelException : public std::runtime_error {
public:
    explicit TravelException(const std::string& message)
        : std::runtime_error(message) {
    }
};

/** @brief Некорректная дата или невозможный диапазон дат. */
class InvalidDateException : public TravelException {
public:
    explicit InvalidDateException(const std::string& reason)
        : TravelException("Некорректная дата: " + reason) {
    }
};

/** @brief Бронирование с указанным номером не найдено в системе. */
class BookingNotFoundException : public TravelException {
public:
    explicit BookingNotFoundException(const std::string& bookingNumber)
        : TravelException("Бронирование " + bookingNumber + " не найдено") {
    }
};

/** @brief Некорректные или противоречащие правилам данные бронирования. */
class InvalidBookingDataException : public TravelException {
public:
    explicit InvalidBookingDataException(const std::string& reason)
        : TravelException("Ошибка в данных бронирования: " + reason) {
    }
};

/** @brief Тур с указанным номером или названием не найден. */
class TourNotFoundException : public TravelException {
public:
    explicit TourNotFoundException(const std::string& tourTitle)
        : TravelException("Тур не найден: " + tourTitle) {
    }
};

/** @brief Мест в туре нет или продажи тура закрыты. */
class TourNotAvailableException : public TravelException {
public:
    explicit TourNotAvailableException(const std::string& reason)
        : TravelException("Тур недоступен: " + reason) {
    }
};

/** @brief Некорректные данные тура (цена, ночи, места, статус отеля). */
class InvalidTourDataException : public TravelException {
public:
    explicit InvalidTourDataException(const std::string& reason)
        : TravelException("Ошибка в данных тура: " + reason) {
    }
};

/** @brief Клиент с указанным именем или кодом не найден. */
class CustomerNotFoundException : public TravelException {
public:
    explicit CustomerNotFoundException(const std::string& customerName)
        : TravelException("Клиент не найден: " + customerName) {
    }
};

/** @brief Некорректные персональные данные клиента (контакты, паспорт). */
class InvalidCustomerDataException : public TravelException {
public:
    explicit InvalidCustomerDataException(const std::string& reason)
        : TravelException("Ошибка в данных клиента: " + reason) {
    }
};

/** @brief Платёж не удалось провести технически. */
class PaymentFailedException : public TravelException {
public:
    explicit PaymentFailedException(const std::string& reason)
        : TravelException("Платёж не прошёл: " + reason) {
    }
};

/** @brief На счёте или карте недостаточно средств для операции. */
class InsufficientFundsException : public TravelException {
public:
    explicit InsufficientFundsException(const std::string& reason)
        : TravelException("Недостаточно средств: " + reason) {
    }
};

/** @brief Номер карты не проходит проверку или данные карты неверны. */
class InvalidCardDataException : public TravelException {
public:
    explicit InvalidCardDataException(const std::string& reason)
        : TravelException("Ошибка в данных карты: " + reason) {
    }
};

/** @brief В отеле нет свободных комнат под запрос. */
class RoomNotAvailableException : public TravelException {
public:
    explicit RoomNotAvailableException(const std::string& hotelName)
        : TravelException("В отеле " + hotelName + " нет свободных подходящих комнат") {
    }
};

/** @brief Рейс распродан или не существует. */
class FlightNotAvailableException : public TravelException {
public:
    explicit FlightNotAvailableException(const std::string& flightNumber)
        : TravelException("Мест на рейсе " + flightNumber + " нет") {
    }
};

/** @brief Указанное место на рейсе занято или не существует. */
class SeatNotAvailableException : public TravelException {
public:
    explicit SeatNotAvailableException(const std::string& seatLabel)
        : TravelException("Место " + seatLabel + " недоступно") {
    }
};

/** @brief В группе экскурсии не осталось свободных мест. */
class ExcursionFullException : public TravelException {
public:
    explicit ExcursionFullException(const std::string& excursionTitle)
        : TravelException("На экскурсию " + excursionTitle + " мест нет") {
    }
};

/** @brief Трансфер заполнен, свободных мест нет. */
class TransferFullException : public TravelException {
public:
    explicit TransferFullException(const std::string& routeDescription)
        : TravelException("Трансфер " + routeDescription + " заполнен") {
    }
};

/** @brief Промокод не существует, просрочен или исчерпан. */
class InvalidPromoCodeException : public TravelException {
public:
    explicit InvalidPromoCodeException(const std::string& reason)
        : TravelException("Промокод не принят: " + reason) {
    }
};

/** @brief Возврат невозможен по правилам оплаты или политики отмены. */
class RefundNotAllowedException : public TravelException {
public:
    explicit RefundNotAllowedException(const std::string& reason)
        : TravelException("Возврат невозможен: " + reason) {
    }
};

/** @brief Валюта не поддерживается конвертером или валюты несовместимы. */
class CurrencyConversionException : public TravelException {
public:
    explicit CurrencyConversionException(const std::string& reason)
        : TravelException("Ошибка конвертации валюты: " + reason) {
    }
};

/** @brief Отзыв не прошёл проверку (оценка вне шкалы, пустой текст). */
class InvalidReviewDataException : public TravelException {
public:
    explicit InvalidReviewDataException(const std::string& reason)
        : TravelException("Ошибка в отзыве: " + reason) {
    }
};

}

#pragma once

#include <string>
#include <vector>

#include "booking/Booking.hpp"
#include "TravelAgency.hpp"

namespace travel {

/**
 * @brief Консольное меню туристического агентства.
 *
 * Интерфейс отделён от предметной области: класс только читает
 * ввод, вызывает методы агентства и печатает результат. Вся логика
 * бронирования живёт в доменных классах.
 */
class ConsoleInterface {
public:
    explicit ConsoleInterface(TravelAgency& agency);

    /** @brief Запускает цикл меню до команды выхода. */
    void run();

private:
    void handleShowTours();
    void handleSearchTours();
    void handleRegisterCustomer();
    void handleCreateBooking();
    void handleConfirmBooking();
    void handlePayBooking();
    void handleInsureBooking();
    void handleApplyPromo();
    void handleAddExcursion();
    void handleCancelBooking();
    void handleIssueVoucher();
    void handleLeaveReview();
    void handleLoyaltyInfo();
    void handleVisaApplication();
    void handleConvertPrice();
    void handleReports();
    void handleNotifications();
    void handleInvoice();

    /** @brief Вызывает обработчик выбранного пункта меню. */
    void dispatchChoice(int choice);

    /** @brief Показывает каталог и возвращает выбранный тур или nullptr. */
    Tour* askTour();

    /** @brief Запрашивает имя клиента и находит его в базе. */
    Customer* askCustomer();

    /** @brief Собирает состав группы с клавиатуры. */
    std::vector<BookingParticipant> askParticipants();

    void printMenu() const;

    /** @brief Читает строку ввода и запоминает конец потока. */
    std::string readLine();

    /** @brief Читает целое число в диапазоне до успешного ввода. */
    int readIntInRange(const std::string& prompt, int minValue, int maxValue);

    /** @brief Читает непустую строку до успешного ввода. */
    std::string readNonEmpty(const std::string& prompt);

    /** @brief Читает строку, которую разрешено оставить пустой. */
    std::string readOptional(const std::string& prompt);

    /** @brief Читает дату в формате ГГГГ-ММ-ДД до успешного ввода. */
    Date readDate(const std::string& prompt);

    TravelAgency& agency_;
    bool inputClosed_;
};

}

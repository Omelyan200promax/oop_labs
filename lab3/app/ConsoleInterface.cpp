#include "ConsoleInterface.hpp"

#include <iostream>

#include "core/Exceptions.hpp"
#include "catalog/Tour.hpp"

namespace travel {

namespace {

// Номера пунктов меню
constexpr int MENU_EXIT = 0;
constexpr int MENU_SHOW_TOURS = 1;
constexpr int MENU_SEARCH_TOURS = 2;
constexpr int MENU_REGISTER_CUSTOMER = 3;
constexpr int MENU_CREATE_BOOKING = 4;
constexpr int MENU_CONFIRM_BOOKING = 5;
constexpr int MENU_PAY_BOOKING = 6;
constexpr int MENU_INSURE_BOOKING = 7;
constexpr int MENU_APPLY_PROMO = 8;
constexpr int MENU_ADD_EXCURSION = 9;
constexpr int MENU_CANCEL_BOOKING = 10;
constexpr int MENU_ISSUE_VOUCHER = 11;
constexpr int MENU_LEAVE_REVIEW = 12;
constexpr int MENU_LOYALTY_INFO = 13;
constexpr int MENU_VISA_APPLICATION = 14;
constexpr int MENU_CONVERT_PRICE = 15;
constexpr int MENU_REPORTS = 16;
constexpr int MENU_NOTIFICATIONS = 17;
constexpr int MENU_INVOICE = 18;
constexpr int MENU_LAST_ITEM = MENU_INVOICE;

// Диапазон оценки в отзыве
constexpr int MIN_REVIEW_RATING = 1;
constexpr int MAX_REVIEW_RATING = 5;

// Минимальное и максимальное число туристов в одной брони
constexpr int MIN_TOURISTS = 1;
constexpr int MAX_TOURISTS = 10;

// Демо-карта для подсказки в меню оплаты
const std::string DEMO_CARD_NUMBER = "4276111122223336";

}

ConsoleInterface::ConsoleInterface(TravelAgency& agency) : agency_(agency), inputClosed_(false) {
}

void ConsoleInterface::run() {
    std::cout << "Добро пожаловать в агентство \"" << agency_.name() << "\"\n";
    while (!inputClosed_) {
        printMenu();
        const int choice = readIntInRange("Выберите пункт меню", MENU_EXIT, MENU_LAST_ITEM);
        if (inputClosed_) {
            break;
        }
        try {
            dispatchChoice(choice);
        } catch (const TravelException& error) {
            std::cout << "Ошибка: " << error.what() << "\n";
        } catch (const std::exception& error) {
            std::cout << "Сбой программы: " << error.what() << "\n";
        }
    }
    std::cout << "Спасибо за визит, до встречи!\n";
}

void ConsoleInterface::dispatchChoice(int choice) {
    switch (choice) {
        case MENU_SHOW_TOURS: handleShowTours(); break;
        case MENU_SEARCH_TOURS: handleSearchTours(); break;
        case MENU_REGISTER_CUSTOMER: handleRegisterCustomer(); break;
        case MENU_CREATE_BOOKING: handleCreateBooking(); break;
        case MENU_CONFIRM_BOOKING: handleConfirmBooking(); break;
        case MENU_PAY_BOOKING: handlePayBooking(); break;
        case MENU_INSURE_BOOKING: handleInsureBooking(); break;
        case MENU_APPLY_PROMO: handleApplyPromo(); break;
        case MENU_ADD_EXCURSION: handleAddExcursion(); break;
        case MENU_CANCEL_BOOKING: handleCancelBooking(); break;
        case MENU_ISSUE_VOUCHER: handleIssueVoucher(); break;
        case MENU_LEAVE_REVIEW: handleLeaveReview(); break;
        case MENU_LOYALTY_INFO: handleLoyaltyInfo(); break;
        case MENU_VISA_APPLICATION: handleVisaApplication(); break;
        case MENU_CONVERT_PRICE: handleConvertPrice(); break;
        case MENU_REPORTS: handleReports(); break;
        case MENU_NOTIFICATIONS: handleNotifications(); break;
        case MENU_INVOICE: handleInvoice(); break;
        default: break;
    }
}

void ConsoleInterface::printMenu() const {
    std::cout << "\nГлавное меню\n"
              << " 1. Каталог туров\n"
              << " 2. Подобрать тур по критериям\n"
              << " 3. Зарегистрировать туриста\n"
              << " 4. Оформить бронирование\n"
              << " 5. Подтвердить бронирование\n"
              << " 6. Оплатить бронирование картой\n"
              << " 7. Оформить страховку на поездку\n"
              << " 8. Применить промокод\n"
              << " 9. Добавить экскурсию к поездке\n"
              << "10. Отменить бронирование\n"
              << "11. Выдать путёвку\n"
              << "12. Оставить отзыв о туре\n"
              << "13. Бонусы клиента\n"
              << "14. Проверить визу и подать заявку\n"
              << "15. Перевести цену тура в валюту\n"
              << "16. Отчёты агентства\n"
              << "17. История уведомлений\n"
              << "18. Счёт по бронированию\n"
              << " 0. Выход\n";
}

void ConsoleInterface::handleShowTours() {
    std::vector<Tour*> tours = agency_.allTours();
    std::cout << "В каталоге туров: " << tours.size() << "\n";
    for (const Tour* tour : tours) {
        std::cout << "  " << tour->describe() << "\n";
    }
}

void ConsoleInterface::handleSearchTours() {
    SearchFilter filter;
    const std::string city = readOptional("Город направления (пусто - любой)");
    if (!city.empty()) {
        filter.setCity(city);
    }
    const int priceLimit = readIntInRange("Максимальная цена за человека, BYN (0 - любая)", 0,
                                          100000);
    if (priceLimit > 0) {
        filter.setPriceLimit(Money::fromMajor(priceLimit, "BYN"));
    }
    const int minNights = readIntInRange("Минимум ночей (0 - любая)", 0, SearchFilter::MAX_NIGHTS);
    const int maxNights = readIntInRange("Максимум ночей (0 - любая)", minNights,
                                         SearchFilter::MAX_NIGHTS);
    filter.setNightsRange(minNights, maxNights);
    const int minStars = readIntInRange("Минимальная звёздность отеля (0 - любая)", 0, 5);
    if (minStars > 0) {
        filter.setMinHotelStars(minStars);
    }

    std::vector<Tour*> found = agency_.searchTours(filter);
    std::cout << filter.describe() << "\nНайдено туров: " << found.size() << "\n";
    for (const Tour* tour : found) {
        std::cout << "  " << tour->describe() << "\n";
    }
}

void ConsoleInterface::handleRegisterCustomer() {
    const std::string firstName = readNonEmpty("Имя туриста");
    const std::string lastName = readNonEmpty("Фамилия туриста");
    const Date birthDate = readDate("Дата рождения ГГГГ-ММ-ДД");
    const std::string email = readNonEmpty("Почта");
    const std::string phone = readNonEmpty("Телефон в формате +375...");
    const std::string passportNumber = readNonEmpty("Номер паспорта");
    const Date passportExpiry = readDate("Действует паспорт до");

    Passport passport(passportNumber, firstName + " " + lastName, "Беларусь", Date::today(),
                      passportExpiry);
    Customer& customer =
        agency_.registerCustomer(firstName, lastName, birthDate, ContactInfo(email, phone),
                                 passport, Date::today());
    std::cout << "Зарегистрирован клиент " << customer.customerCode() << ": "
              << customer.fullName() << "\n";
}

Tour* ConsoleInterface::askTour() {
    handleShowTours();
    const std::string tourKey = readNonEmpty("Номер тура, например TR-01");
    for (Tour* tour : agency_.allTours()) {
        if (tour->number() == tourKey) {
            return tour;
        }
    }
    std::cout << "Тур с номером " << tourKey << " не найден\n";
    return nullptr;
}

Customer* ConsoleInterface::askCustomer() {
    const std::string firstName = readNonEmpty("Имя клиента");
    const std::string lastName = readNonEmpty("Фамилия клиента");
    Customer* customer = nullptr;
    try {
        customer = &agency_.findCustomer(firstName, lastName);
    } catch (const CustomerNotFoundException&) {
        std::cout << "Клиент " << firstName << " " << lastName
                  << " не найден, сначала зарегистрируйте его\n";
    }
    return customer;
}

std::vector<BookingParticipant> ConsoleInterface::askParticipants() {
    const int count = readIntInRange("Сколько туристов едет", MIN_TOURISTS, MAX_TOURISTS);
    std::vector<BookingParticipant> participants;
    for (int index = 1; index <= count; ++index) {
        std::cout << "Турист " << index << " из " << count << ":\n";
        const std::string fullName = readNonEmpty("Имя и фамилия");
        const Date birthDate = readDate("Дата рождения ГГГГ-ММ-ДД");
        const std::string passportNumber = readNonEmpty("Номер загранпаспорта");
        participants.emplace_back(fullName, birthDate, passportNumber);
    }
    return participants;
}

void ConsoleInterface::handleCreateBooking() {
    Customer* customer = askCustomer();
    Tour* tour = customer == nullptr ? nullptr : askTour();
    if (tour == nullptr) {
        return;
    }
    std::vector<BookingParticipant> participants = askParticipants();
    Booking& booking = agency_.createBooking(*customer, *tour, participants);
    std::cout << "Оформлено бронирование: " << booking.describe() << "\n";
}

void ConsoleInterface::handleConfirmBooking() {
    const std::string bookingNumber = readNonEmpty("Номер бронирования, например BR-0001");
    Booking& booking = agency_.confirmBooking(bookingNumber);
    std::cout << "Статус обновлён: " << booking.describe() << "\n";
}

void ConsoleInterface::handlePayBooking() {
    const std::string bookingNumber = readNonEmpty("Номер бронирования");
    const std::string cardNumber =
        readNonEmpty("Номер карты (для демо " + DEMO_CARD_NUMBER + ")");
    const std::string holderName = readNonEmpty("Имя держателя карты");
    const int expiryMonth = readIntInRange("Месяц окончания карты", 1, 12);
    const int expiryYear = readIntInRange("Год окончания карты", 2026, 2040);
    const std::string cvv = readNonEmpty("CVV, три цифры");
    const int balanceByn = readIntInRange("Баланс карты для демо, BYN", 0, 1000000);

    CreditCard card(cardNumber, holderName, expiryMonth, expiryYear, cvv,
                    Money::fromMajor(balanceByn, "BYN"));
    Payment payment = agency_.payForBooking(bookingNumber, card, Date::today());
    std::cout << payment.describe() << "\n";
}

void ConsoleInterface::handleInsureBooking() {
    const std::string bookingNumber = readNonEmpty("Номер бронирования");
    std::cout << "Страховые тарифы агентства:\n";
    for (const Insurance* insurance : agency_.insurances()) {
        std::cout << "  " << insurance->describe() << "\n";
    }
    const std::string provider = readNonEmpty("Провайдер из списка");
    for (Insurance* insurance : agency_.insurances()) {
        if (insurance->provider() == provider) {
            InsurancePolicy policy = agency_.insureBooking(bookingNumber, *insurance);
            std::cout << policy.describe() << "\n";
            return;
        }
    }
    std::cout << "Тариф провайдера " << provider << " не найден\n";
}

void ConsoleInterface::handleApplyPromo() {
    const std::string bookingNumber = readNonEmpty("Номер бронирования");
    const std::string promoCodeText = readNonEmpty("Промокод, например SUMMER10");
    agency_.applyPromoToBooking(bookingNumber, promoCodeText, Date::today());
    std::cout << "Стоимость после применения промокода: "
              << agency_.findBooking(bookingNumber).totalPrice().toString() << "\n";
}

void ConsoleInterface::handleAddExcursion() {
    const std::string bookingNumber = readNonEmpty("Номер бронирования");
    std::cout << "Экскурсии на направлениях:\n";
    for (const Excursion* excursion : agency_.excursions()) {
        std::cout << "  " << excursion->describe() << "\n";
    }
    const std::string excursionTitle = readNonEmpty("Название экскурсии");
    const int ticketCount = readIntInRange("Сколько билетов нужно", 1, 10);
    agency_.addExtraExcursionToBooking(bookingNumber, excursionTitle, ticketCount);
    std::cout << "Новая стоимость поездки: "
              << agency_.findBooking(bookingNumber).totalPrice().toString() << "\n";
}

void ConsoleInterface::handleCancelBooking() {
    const std::string bookingNumber = readNonEmpty("Номер бронирования");
    const std::string reason = readNonEmpty("Причина отмены");
    Refund refund = agency_.cancelBooking(bookingNumber, reason, Date::today());
    std::cout << refund.describe() << "\n";
}

void ConsoleInterface::handleIssueVoucher() {
    const std::string bookingNumber = readNonEmpty("Номер оплаченного бронирования");
    TravelVoucher& voucher = agency_.issueVoucher(bookingNumber, Date::today());
    std::cout << voucher.describe() << "\n";
}

void ConsoleInterface::handleLeaveReview() {
    Customer* customer = askCustomer();
    Tour* tour = customer == nullptr ? nullptr : askTour();
    if (tour == nullptr) {
        return;
    }
    const int rating = readIntInRange("Оценка поездки от 1 до 5", MIN_REVIEW_RATING,
                                      MAX_REVIEW_RATING);
    const std::string text = readNonEmpty("Текст отзыва, не короче 10 символов");
    Review& review = agency_.leaveReview(*customer, *tour, rating, text, Date::today());
    std::cout << review.describe() << "\n";
}

void ConsoleInterface::handleLoyaltyInfo() {
    Customer* customer = askCustomer();
    if (customer == nullptr) {
        return;
    }
    const LoyaltyAccount& loyalty = customer->loyalty();
    std::cout << "Баллов на счету: " << loyalty.points()
              << "\nУровень: " << loyalty.tierName()
              << "\nСкидка уровня: " << loyalty.discountPercent() << "%"
              << "\nДо следующего уровня: " << loyalty.pointsToNextTier() << " баллов\n";
}

void ConsoleInterface::handleVisaApplication() {
    Customer* customer = askCustomer();
    Tour* tour = customer == nullptr ? nullptr : askTour();
    if (tour == nullptr) {
        return;
    }
    if (!customer->needsVisaFor(tour->destination().country())) {
        std::cout << "Виза не требуется, направление безвизовое\n";
        return;
    }
    VisaApplication& application =
        agency_.submitVisaApplication(*customer, *tour, Date::today());
    std::cout << application.describe() << "\n";
}

void ConsoleInterface::handleConvertPrice() {
    Tour* tour = askTour();
    if (tour == nullptr) {
        return;
    }
    const std::string currencyCode = readNonEmpty("Код валюты: USD, EUR, TRY, EGP или RUB");
    const Money converted = agency_.convertTourPrice(*tour, currencyCode);
    std::cout << "Базовая цена: " << tour->basePricePerPerson().toString() << ", в валюте: "
              << converted.toString() << "\n";
}

void ConsoleInterface::handleReports() {
    std::cout << agency_.revenueReport() << "\n\n"
              << agency_.popularToursReport() << "\n\n"
              << agency_.statusSummaryReport() << "\n\n"
              << agency_.paymentSummary() << "\n";
}

void ConsoleInterface::handleNotifications() {
    const std::vector<std::string>& history = agency_.notificationHistory();
    std::cout << "Отправлено уведомлений: " << history.size() << "\n";
    for (const std::string& entry : history) {
        std::cout << "  " << entry << "\n";
    }
}

void ConsoleInterface::handleInvoice() {
    const std::string bookingNumber = readNonEmpty("Номер бронирования");
    Invoice invoice = agency_.issueInvoiceFor(bookingNumber);
    std::cout << invoice.describe() << "\n";
}

std::string ConsoleInterface::readLine() {
    std::string line;
    if (!std::getline(std::cin, line)) {
        // Поток ввода закрылся, выходим из меню без сообщений об ошибках
        inputClosed_ = true;
        return "";
    }
    return line;
}

int ConsoleInterface::readIntInRange(const std::string& prompt, int minValue, int maxValue) {
    while (!inputClosed_) {
        std::cout << prompt << " (" << minValue << "-" << maxValue << "): ";
        const std::string line = readLine();
        try {
            const int value = std::stoi(line);
            if (value >= minValue && value <= maxValue) {
                return value;
            }
        } catch (const std::invalid_argument&) {
            // Некорректный ввод, попросим повторить ниже
        } catch (const std::out_of_range&) {
            // Слишком большое число, попросим повторить ниже
        }
        std::cout << "Нужно число от " << minValue << " до " << maxValue << "\n";
    }
    return minValue;
}

std::string ConsoleInterface::readNonEmpty(const std::string& prompt) {
    while (!inputClosed_) {
        std::cout << prompt << ": ";
        const std::string line = readLine();
        if (!line.empty()) {
            return line;
        }
        std::cout << "Строка не должна быть пустой\n";
    }
    return "";
}

std::string ConsoleInterface::readOptional(const std::string& prompt) {
    std::cout << prompt << ": ";
    return readLine();
}

Date ConsoleInterface::readDate(const std::string& prompt) {
    while (!inputClosed_) {
        std::cout << prompt << " (ГГГГ-ММ-ДД): ";
        const std::string line = readLine();
        try {
            return Date::fromString(line);
        } catch (const InvalidDateException& error) {
            std::cout << error.what() << "\n";
        }
    }
    return Date::today();
}

}

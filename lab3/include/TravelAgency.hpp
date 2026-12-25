#pragma once

#include <memory>
#include <string>
#include <vector>

#include "catalog/Accommodation.hpp"
#include "catalog/AirTransport.hpp"
#include "booking/BookingManager.hpp"
#include "catalog/Flight.hpp"
#include "catalog/Insurance.hpp"
#include "catalog/Itinerary.hpp"
#include "core/Money.hpp"
#include "communication/Notifications.hpp"
#include "finance/Payments.hpp"
#include "people/Person.hpp"
#include "finance/Pricing.hpp"
#include "communication/Reporting.hpp"
#include "communication/Reviews.hpp"
#include "booking/SearchEngine.hpp"
#include "catalog/Tour.hpp"
#include "booking/TravelVoucher.hpp"
#include "catalog/VisaSupport.hpp"

namespace travel {

/**
 * @brief Туристическое агентство: фасад всей системы бронирования.
 *
 * Классу принадлежат каталоги туров, отелей, рейсов и людей, а также
 * службы: менеджер бронирований, процессинг платежей, конвертер валют,
 * калькулятор цен, уведомления и статистика. Внешний код, включая
 * консольный интерфейс, работает только с агентством.
 */
class TravelAgency {
public:
    explicit TravelAgency(const std::string& name);

    /**
     * @name Каталоги и справочники
     */
    /**@{*/
    /** @brief Добавляет отель в каталог агентства. */
    Hotel* addHotel(const std::string& name, int stars, const Address& address);

    /** @brief Добавляет рейс в каталог. Владение airports остаётся у вызывающего. */
    Flight* addFlight(const std::string& number, const Airline& airline, const Aircraft& aircraft,
                      const Airport* origin, const Airport* destination,
                      const Date& departureDate, int departureHour, const Date& arrivalDate,
                      int arrivalHour, const Money& basePrice, int freeBaggageKg);

    /** @brief Добавляет гида в штат. */
    Guide* addGuide(const std::string& firstName, const std::string& lastName,
                    const Date& birthDate, const ContactInfo& contact,
                    const std::vector<std::string>& languages, int experienceYears,
                    const Money& dailyRate);

    /** @brief Нанимает агента по продажам. */
    Agent* hireAgent(const std::string& firstName, const std::string& lastName,
                     const Date& birthDate, const ContactInfo& contact,
                     const std::string& employeeNumber, const Date& hireDate,
                     int commissionPercent);

    /** @brief Добавляет экскурсию в каталог. */
    Excursion* addExcursion(const std::string& title, const City& city, Guide* guide,
                            const Date& scheduleDate, int durationHours,
                            const Money& pricePerPerson, int maxParticipants,
                            const std::string& description);

    /** @brief Добавляет страховой тариф в каталог. */
    Insurance* addInsurance(const std::string& provider, const Money& coverageAmount,
                            const Money& pricePerDayPerPerson, bool coversMedical,
                            bool coversBaggage, bool coversTripCancellation);

    /** @brief Добавляет промокод в каталог акций. */
    void addPromoCode(const PromoCode& promo);

    /** @brief Регистрирует шаблон письма в службе уведомлений. */
    void registerNotificationTemplate(const NotificationTemplate& letterTemplate);
    /**@}*/

    /**
     * @name Клиенты
     */
    /**@{*/
    /**
     * @brief Регистрирует нового клиента и выдаёт ему код.
     * @param firstName Имя.
     * @param lastName Фамилия.
     * @param birthDate Дата рождения.
     * @param contact Контактные данные.
     * @param passport Паспорт клиента.
     * @param registrationDate Дата регистрации.
     * @throw InvalidCustomerDataException если контакты неверны.
     */
    Customer& registerCustomer(const std::string& firstName, const std::string& lastName,
                               const Date& birthDate, const ContactInfo& contact,
                               const Passport& passport, const Date& registrationDate);

    /**
     * @brief Находит клиента по имени и фамилии.
     * @throw CustomerNotFoundException если клиента нет.
     */
    Customer& findCustomer(const std::string& firstName, const std::string& lastName);

    /** @brief Возвращает список всех клиентов агентства. */
    std::vector<Customer*> allCustomers() const;

    /** @brief Возвращает каталог экскурсий для показа клиенту. */
    std::vector<Excursion*> excursions() const;

    /** @brief Возвращает каталог страховых тарифов. */
    std::vector<Insurance*> insurances() const;
    /**@}*/

    /**
     * @name Туры и поиск
     */
    /**@{*/
    /**
     * @brief Добавляет тур в каталог.
     * @return Указатель на созданный тур.
     */
    Tour* addTour(const std::string& number, const std::string& title, const City& destination,
                  const Date& departureDate, int nights, const Money& basePricePerPerson,
                  int seatsTotal, Hotel* hotel, Flight* flight, const Itinerary& itinerary,
                  const MealPlan& mealPlan);

    /** @brief Ищет туры по фильтру, дешёвые первыми. */
    std::vector<Tour*> searchTours(const SearchFilter& filter);

    /** @brief Возвращает весь каталог туров. */
    std::vector<Tour*> allTours() const;

    /**
     * @brief Находит тур по названию.
     * @throw TourNotFoundException если тура нет.
     */
    Tour& findTour(const std::string& title);

    /** @brief Пересчитывает цену тура в валюту по текущим курсам. */
    Money convertTourPrice(const Tour& tour, const std::string& currencyCode) const;
    /**@}*/

    /**
     * @name Бронирования и поездки
     */
    /**@{*/
    /**
     * @brief Оформляет бронирование группы на тур.
     *
     * Бронирует места и комнату в отеле, учитывает продажу в статистике
     * и ставит свободного агента ведущим сделку.
     * @throw InvalidBookingDataException при проблемах с паспортом или составом.
     * @throw TourNotAvailableException если мест нет.
     */
    Booking& createBooking(Customer& customer, Tour& tour,
                           const std::vector<BookingParticipant>& participants);

    /**
     * @brief Подтверждает бронирование и отправляет письмо клиенту.
     * @throw BookingNotFoundException если номер не найден.
     */
    Booking& confirmBooking(const std::string& bookingNumber);

    /**
     * @brief Проводит оплату бронирования с карты.
     * @param bookingNumber Номер бронирования.
     * @param card Карта клиента.
     * @param paymentDate Дата платежа.
     * @return Проведённый платёж.
     * @throw InvalidBookingDataException если бронирование не подтверждено.
     * @throw InsufficientFundsException если на карте не хватает денег.
     */
    Payment payForBooking(const std::string& bookingNumber, CreditCard& card,
                          const Date& paymentDate);

    /**
     * @brief Оформляет страховку на поездку.
     *
     * Полис начинает действовать в день вылета и покрывает все дни тура.
     * @param bookingNumber Номер бронирования.
     * @param insurance Тариф из каталога.
     * @return Оформленный полис.
     */
    InsurancePolicy insureBooking(const std::string& bookingNumber, const Insurance& insurance);

    /**
     * @brief Применяет промокод к бронированию и пересчитывает стоимость.
     * @throw InvalidPromoCodeException если промокод не действует.
     */
    void applyPromoToBooking(const std::string& bookingNumber, const std::string& promoCodeText,
                             const Date& activationDate);

    /**
     * @brief Добавляет дополнительную экскурсию в поездку.
     * @throw ExcursionFullException если мест на экскурсии нет.
     */
    void addExtraExcursionToBooking(const std::string& bookingNumber,
                                     const std::string& excursionTitle, int ticketCount);

    /**
     * @brief Отменяет бронирование и возвращает деньги по правилам тура.
     * @return Возврат с суммой или нулевой возврат, если нечего возвращать.
     */
    Refund cancelBooking(const std::string& bookingNumber, const std::string& reason,
                         const Date& cancellationDate);

    /**
     * @brief Выдаёт путёвку по оплаченному бронированию.
     * @throw InvalidBookingDataException если бронирование не оплачено.
     */
    TravelVoucher& issueVoucher(const std::string& bookingNumber, const Date& issueDate);

    /**
     * @brief Подача визовой заявки клиента на поездку.
     *
     * Если у направления безвизовый режим, заявка не нужна.
     * @return Ссылка на созданную заявку.
     * @throw InvalidBookingDataException если виза не требуется.
     */
    VisaApplication& submitVisaApplication(Customer& customer, const Tour& tour,
                                          const Date& submitDate);

    /**
     * @brief Публикует отзыв клиента о поездке.
     * @return Созданный отзыв.
     * @throw InvalidReviewDataException если текст или оценка не прошли проверку.
     */
    Review& leaveReview(Customer& customer, const Tour& tour, int rating, const std::string& text,
                        const Date& reviewDate);

    /** @brief Находит бронирование по номеру. */
    Booking& findBooking(const std::string& bookingNumber);

    /**
     * @brief Выписывает счёт по бронированию для печати.
     * @param bookingNumber Номер бронирования.
     * @return Счёт с итогом поездки и сроком оплаты.
     */
    Invoice issueInvoiceFor(const std::string& bookingNumber);
    /**@}*/

    /**
     * @name Служебная информация
     */
    /**@{*/
    const std::string& name() const { return name_; }
    int customersCount() const { return static_cast<int>(customers_.size()); }

    /** @brief Возвращает статистику агентства для отчётов. */
    const BookingStatistics& statistics() const { return statistics_; }

    /** @brief Возвращает отчёты по накопленной статистике. */
    std::string revenueReport() const;

    /** @brief Возвращает рейтинг самых продаваемых туров. */
    std::string popularToursReport() const;

    /** @brief Возвращает сводку по статусам бронирований. */
    std::string statusSummaryReport() const;

    /** @brief Возвращает журнал отправленных уведомлений. */
    const std::vector<std::string>& notificationHistory() const;

    /** @brief Рассылает клиентам анонс промокода, возвращает число писем. */
    int broadcastPromo(const PromoCode& promo);

    /** @brief Возвращает сводку процессинга платежей. */
    std::string paymentSummary() const;
    /**@}*/

private:
    /** Число позиций в отчёте по популярным турам. */
    static constexpr int DEFAULT_TOP_TOUR_LINES = 3;

    std::string name_;
    std::vector<std::unique_ptr<Customer>> customers_;
    std::vector<std::unique_ptr<Hotel>> hotels_;
    std::vector<std::unique_ptr<Flight>> flights_;
    std::vector<std::unique_ptr<Tour>> tours_;
    std::vector<std::unique_ptr<Guide>> guides_;
    std::vector<std::unique_ptr<Agent>> agents_;
    std::vector<std::unique_ptr<Excursion>> excursions_;
    std::vector<std::unique_ptr<Insurance>> insurances_;
    std::vector<std::unique_ptr<TravelVoucher>> vouchers_;
    std::vector<std::unique_ptr<VisaApplication>> visaApplications_;
    std::vector<Review> reviews_;
    std::vector<PromoCode> promoCodes_;
    BookingManager bookingManager_;
    PaymentProcessor paymentProcessor_;
    CurrencyConverter currencyConverter_;
    SeasonPricing seasonPricing_;
    PriceCalculator priceCalculator_;
    NotificationService notificationService_;
    BookingStatistics statistics_;
    ReportGenerator reportGenerator_;
    TourSearchEngine searchEngine_;
    int nextCustomerNumber_;
    int nextVoucherNumber_;
    int nextPolicyNumber_;
};

}

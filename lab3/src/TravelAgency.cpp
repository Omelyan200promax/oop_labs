#include "TravelAgency.hpp"

#include <sstream>

#include "core/Exceptions.hpp"
#include "catalog/Tour.hpp"

namespace travel {

namespace {

// Ширина порядкового номера в кодах клиентов, полисов и путёвок
constexpr int NUMBER_WIDTH = 4;

// Записывает число с ведущими нулями: 1 превращается в 0001
std::string paddedNumber(int value) {
    std::ostringstream stream;
    stream.width(NUMBER_WIDTH);
    stream.fill('0');
    stream << value;
    return stream.str();
}

}

TravelAgency::TravelAgency(const std::string& name)
    : name_(name),
      priceCalculator_(seasonPricing_),
      nextCustomerNumber_(1),
      nextVoucherNumber_(1),
      nextPolicyNumber_(1) {
}

Hotel* TravelAgency::addHotel(const std::string& hotelName, int stars, const Address& address) {
    hotels_.push_back(std::make_unique<Hotel>(hotelName, stars, address));
    return hotels_.back().get();
}

Flight* TravelAgency::addFlight(const std::string& number, const Airline& airline,
                                const Aircraft& aircraft, const Airport* origin,
                                const Airport* destination, const Date& departureDate,
                                int departureHour, const Date& arrivalDate, int arrivalHour,
                                const Money& basePrice, int freeBaggageKg) {
    flights_.push_back(std::make_unique<Flight>(number, airline, aircraft, origin, destination,
                                                 departureDate, departureHour, arrivalDate,
                                                 arrivalHour, basePrice, freeBaggageKg));
    return flights_.back().get();
}

Guide* TravelAgency::addGuide(const std::string& firstName, const std::string& lastName,
                              const Date& birthDate, const ContactInfo& contact,
                              const std::vector<std::string>& languages, int experienceYears,
                              const Money& dailyRate) {
    guides_.push_back(std::make_unique<Guide>(firstName, lastName, birthDate, contact, languages,
                                              experienceYears, dailyRate));
    return guides_.back().get();
}

Agent* TravelAgency::hireAgent(const std::string& firstName, const std::string& lastName,
                               const Date& birthDate, const ContactInfo& contact,
                               const std::string& employeeNumber, const Date& hireDate,
                               int commissionPercent) {
    agents_.push_back(std::make_unique<Agent>(firstName, lastName, birthDate, contact,
                                              employeeNumber, hireDate, commissionPercent));
    return agents_.back().get();
}

Excursion* TravelAgency::addExcursion(const std::string& title, const City& city, Guide* guide,
                                       const Date& scheduleDate, int durationHours,
                                       const Money& pricePerPerson, int maxParticipants,
                                       const std::string& description) {
    excursions_.push_back(std::make_unique<Excursion>(title, city, guide, scheduleDate,
                                                       durationHours, pricePerPerson,
                                                       maxParticipants, description));
    return excursions_.back().get();
}

Insurance* TravelAgency::addInsurance(const std::string& provider, const Money& coverageAmount,
                                      const Money& pricePerDayPerPerson, bool coversMedical,
                                      bool coversBaggage, bool coversTripCancellation) {
    insurances_.push_back(std::make_unique<Insurance>(provider, coverageAmount,
                                                       pricePerDayPerPerson, coversMedical,
                                                       coversBaggage, coversTripCancellation));
    return insurances_.back().get();
}

void TravelAgency::addPromoCode(const PromoCode& promo) {
    promoCodes_.push_back(promo);
}

void TravelAgency::registerNotificationTemplate(const NotificationTemplate& letterTemplate) {
    notificationService_.registerTemplate(letterTemplate);
}

Customer& TravelAgency::registerCustomer(const std::string& firstName,
                                         const std::string& lastName, const Date& birthDate,
                                         const ContactInfo& contact, const Passport& passport,
                                         const Date& registrationDate) {
    const bool contactsOk = ContactInfo::isValidEmail(contact.email()) &&
                            ContactInfo::isValidPhone(contact.phone());
    if (!contactsOk) {
        throw InvalidCustomerDataException("почта или телефон клиента указаны неверно");
    }
    const std::string customerCode = Customer::CODE_PREFIX + paddedNumber(nextCustomerNumber_++);
    customers_.push_back(std::make_unique<Customer>(firstName, lastName, birthDate, contact,
                                                    passport, registrationDate, customerCode));
    return *customers_.back();
}

Customer& TravelAgency::findCustomer(const std::string& firstName, const std::string& lastName) {
    for (std::unique_ptr<Customer>& customer : customers_) {
        if (customer->fullName() == firstName + " " + lastName) {
            return *customer;
        }
    }
    throw CustomerNotFoundException(firstName + " " + lastName);
}

std::vector<Customer*> TravelAgency::allCustomers() const {
    std::vector<Customer*> customers;
    for (const std::unique_ptr<Customer>& customer : customers_) {
        customers.push_back(customer.get());
    }
    return customers;
}

std::vector<Excursion*> TravelAgency::excursions() const {
    std::vector<Excursion*> catalog;
    for (const std::unique_ptr<Excursion>& excursion : excursions_) {
        catalog.push_back(excursion.get());
    }
    return catalog;
}

std::vector<Insurance*> TravelAgency::insurances() const {
    std::vector<Insurance*> catalog;
    for (const std::unique_ptr<Insurance>& insurance : insurances_) {
        catalog.push_back(insurance.get());
    }
    return catalog;
}

Tour* TravelAgency::addTour(const std::string& number, const std::string& title,
                             const City& destination, const Date& departureDate, int nights,
                             const Money& basePricePerPerson, int seatsTotal, Hotel* hotel,
                             Flight* flight, const Itinerary& itinerary,
                             const MealPlan& mealPlan) {
    tours_.push_back(std::make_unique<Tour>(number, title, destination, departureDate, nights,
                                             basePricePerPerson, seatsTotal, hotel, flight,
                                             itinerary, mealPlan));
    return tours_.back().get();
}

std::vector<Tour*> TravelAgency::searchTours(const SearchFilter& filter) {
    return searchEngine_.search(allTours(), filter);
}

std::vector<Tour*> TravelAgency::allTours() const {
    std::vector<Tour*> tours;
    for (const std::unique_ptr<Tour>& tour : tours_) {
        tours.push_back(tour.get());
    }
    return tours;
}

Tour& TravelAgency::findTour(const std::string& title) {
    for (std::unique_ptr<Tour>& tour : tours_) {
        if (tour->title() == title) {
            return *tour;
        }
    }
    throw TourNotFoundException(title);
}

Money TravelAgency::convertTourPrice(const Tour& tour, const std::string& currencyCode) const {
    return currencyConverter_.convert(tour.basePricePerPerson(), currencyCode);
}

Booking& TravelAgency::createBooking(Customer& customer, Tour& tour,
                                     const std::vector<BookingParticipant>& participants) {
    // Сделку ведёт первый агент в штате, если штат не пуст
    Agent* agent = agents_.empty() ? nullptr : agents_.front().get();
    Booking& booking =
        bookingManager_.createBooking(&customer, &tour, participants, agent, priceCalculator_,
                                       Date::today());
    // Внутренние туры могут идти без перелёта, а пакет без проживания —
    // без отеля; бронирование в таких случаях не трогает отсутствующий ресурс
    if (tour.hasHotel()) {
        booking.bookHotelRoom();
    }
    if (tour.flight() != nullptr) {
        booking.reserveFlightSeats(booking.participantCount());
    }
    statistics_.recordBooking(booking);
    return booking;
}

Booking& TravelAgency::confirmBooking(const std::string& bookingNumber) {
    Booking& booking = bookingManager_.confirmBooking(bookingNumber);
    notificationService_.notifyBookingEvent(booking, NotificationService::BOOKING_CONFIRMED_CODE,
                                             booking.tour()->describe());
    return booking;
}

Payment TravelAgency::payForBooking(const std::string& bookingNumber, CreditCard& card,
                                     const Date& paymentDate) {
    Booking& booking = bookingManager_.findBooking(bookingNumber);
    if (booking.status() != BookingStatus::Confirmed) {
        throw InvalidBookingDataException("оплата принимается после подтверждения, статус: " +
                                          bookingStatusName(booking.status()));
    }
    Payment payment = paymentProcessor_.payWithCard(card, booking.totalPrice(), paymentDate,
                                                    "оплата " + booking.number());
    booking.registerPayment(payment.amount());
    booking.attachPayment(payment);
    if (booking.isFullyPaid()) {
        booking.customer()->earnLoyaltyFrom(booking.totalPrice());
        statistics_.recordPayment(booking);
    }
    notificationService_.notifyBookingEvent(
        booking, NotificationService::PAYMENT_RECEIVED_CODE, payment.describe());
    return payment;
}

InsurancePolicy TravelAgency::insureBooking(const std::string& bookingNumber,
                                            const Insurance& insurance) {
    Booking& booking = bookingManager_.findBooking(bookingNumber);
    // Страхуем все дни поездки, начиная с дня вылета
    const Date coverageStart = booking.tour()->departureDate();
    const int insuredDays = booking.tour()->nights() + 1;
    const int holderAge = booking.customer()->ageAt(coverageStart);
    const std::string policyNumber = "INS-" + paddedNumber(nextPolicyNumber_++);
    InsurancePolicy policy = insurance.issuePolicy(booking.customer()->fullName(), coverageStart,
                                                   insuredDays, holderAge, policyNumber);
    booking.attachInsurance(policy);
    booking.recalculateTotal(priceCalculator_);
    return policy;
}

void TravelAgency::applyPromoToBooking(const std::string& bookingNumber,
                                       const std::string& promoCodeText,
                                       const Date& activationDate) {
    for (PromoCode& promo : promoCodes_) {
        if (promo.code() == promoCodeText) {
            Booking& booking = bookingManager_.findBooking(bookingNumber);
            booking.applyPromoCode(promo, activationDate);
            booking.recalculateTotal(priceCalculator_);
            return;
        }
    }
    throw InvalidPromoCodeException("промокод " + promoCodeText + " не найден в акциях агентства");
}

void TravelAgency::addExtraExcursionToBooking(const std::string& bookingNumber,
                                              const std::string& excursionTitle,
                                              int ticketCount) {
    for (std::unique_ptr<Excursion>& excursion : excursions_) {
        if (excursion->title() == excursionTitle) {
            Booking& booking = bookingManager_.findBooking(bookingNumber);
            booking.addExtraExcursion(*excursion, ticketCount);
            booking.recalculateTotal(priceCalculator_);
            return;
        }
    }
    throw InvalidBookingDataException("экскурсия не найдена: " + excursionTitle);
}

Refund TravelAgency::cancelBooking(const std::string& bookingNumber, const std::string& reason,
                                    const Date& cancellationDate) {
    Booking& booking = bookingManager_.findBooking(bookingNumber);
    // Отмену фиксируем в статистике, пока статус ещё прежний
    statistics_.recordCancellation(booking);
    const Money refundAmount = bookingManager_.cancelBooking(bookingNumber, reason,
                                                              cancellationDate);
    if (refundAmount.isZero() || booking.payment() == nullptr) {
        Refund emptyRefund(bookingNumber, refundAmount, reason, cancellationDate);
        emptyRefund.approve();
        return emptyRefund;
    }
    Refund refund = paymentProcessor_.refundPayment(*booking.payment(), refundAmount,
                                                    cancellationDate, reason);
    notificationService_.notifyBookingEvent(booking, NotificationService::REFUND_ISSUED_CODE,
                                             refund.describe());
    return refund;
}

TravelVoucher& TravelAgency::issueVoucher(const std::string& bookingNumber,
                                           const Date& issueDate) {
    Booking& booking = bookingManager_.findBooking(bookingNumber);
    const std::string voucherNumber = "VOU-" + paddedNumber(nextVoucherNumber_++);
    vouchers_.push_back(std::make_unique<TravelVoucher>(voucherNumber, &booking, issueDate));
    return *vouchers_.back();
}

VisaApplication& TravelAgency::submitVisaApplication(Customer& customer, const Tour& tour,
                                                      const Date& submitDate) {
    if (!customer.needsVisaFor(tour.destination().country())) {
        throw InvalidBookingDataException("виза не требуется: направление безвизовое");
    }
    visaApplications_.push_back(std::make_unique<VisaApplication>(
        tour.destination().country().name(), customer.fullName(), customer.passport().number()));
    VisaApplication& application = *visaApplications_.back();
    application.submit(submitDate);
    return application;
}

Review& TravelAgency::leaveReview(Customer& customer, const Tour& tour, int rating,
                                   const std::string& text, const Date& reviewDate) {
    Review review = Review::create(customer.fullName(), rating, text, reviewDate);
    review.publish();
    // Оценка поездки одновременно влияет на рейтинг отеля тура
    if (tour.hasHotel()) {
        tour.hotel()->addRating(rating);
    }
    reviews_.push_back(review);
    return reviews_.back();
}

Booking& TravelAgency::findBooking(const std::string& bookingNumber) {
    return bookingManager_.findBooking(bookingNumber);
}

Invoice TravelAgency::issueInvoiceFor(const std::string& bookingNumber) {
    const Booking& booking = bookingManager_.findBooking(bookingNumber);
    const Date issueDate = Date::today();
    Invoice invoice("INV-" + booking.number(), issueDate, issueDate.addDays(Invoice::DEFAULT_DUE_DAYS));
    const std::string itemText = "Пакет поездки: тур " + booking.tour()->title() + " на " +
                                std::to_string(booking.participantCount()) + " туристов";
    invoice.addItem(itemText, booking.totalPrice());
    if (booking.isFullyPaid()) {
        invoice.markPaid();
    }
    return invoice;
}

std::string TravelAgency::revenueReport() const {
    return reportGenerator_.revenueReport(statistics_);
}

std::string TravelAgency::popularToursReport() const {
    return reportGenerator_.popularToursReport(statistics_, DEFAULT_TOP_TOUR_LINES);
}

std::string TravelAgency::statusSummaryReport() const {
    return reportGenerator_.statusSummaryReport(statistics_);
}

const std::vector<std::string>& TravelAgency::notificationHistory() const {
    return notificationService_.history();
}

int TravelAgency::broadcastPromo(const PromoCode& promo) {
    return notificationService_.broadcastPromo(promo, allCustomers());
}

std::string TravelAgency::paymentSummary() const {
    return paymentProcessor_.describe();
}

}

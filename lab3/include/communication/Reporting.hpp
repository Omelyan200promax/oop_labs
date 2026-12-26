#pragma once

#include <map>
#include <string>
#include <vector>

#include "booking/Booking.hpp"
#include "core/Date.hpp"
#include "core/Money.hpp"

namespace travel {

/**
 * @brief Накопитель статистики по бронированиям агентства.
 *
 * Считает распределение по статусам, выручку по месяцам вылета
 * и популярность туров по числу заявок.
 */
class BookingStatistics {
public:
    BookingStatistics();

    /** @brief Учитывает новое бронирование в счётчиках. */
    void recordBooking(const Booking& booking);

    /** @brief Учитывает оплату: переводит заявку в оплаченные и добавляет выручку. */
    void recordPayment(const Booking& booking);

    /** @brief Учитывает отмену: переводит заявку из прежнего статуса в отменённые. */
    void recordCancellation(const Booking& booking);

    /** @brief Возвращает число бронирований в статусе. */
    int statusCount(BookingStatus status) const;

    /** @brief Возвращает выручку за месяц вылета, ключ вида 07.2027. */
    Money revenueForMonth(const std::string& monthKey) const;

    /** @brief Возвращает название самого популярного тура. */
    std::string mostPopularTourTitle() const;

    /**
     * @brief Возвращает самые продаваемые туры.
     * @param count Число позиций рейтинга.
     * @return Пары: название тура и число бронирований, по убыванию.
     */
    std::vector<std::pair<std::string, int>> topTours(int count) const;

    /** @brief Возвращает общее число учтённых бронирований. */
    int totalBookings() const { return totalBookings_; }

    /** @brief Возвращает накопленную выручку по оплаченным поездкам. */
    const Money& totalRevenue() const { return totalRevenue_; }

private:
    std::map<BookingStatus, int> statusCounts_;
    std::map<std::string, Money> revenueByMonth_;
    std::map<std::string, int> tourBookingCounts_;
    int totalBookings_;
    Money totalRevenue_;
    /** Валюта накопленной выручки, задаётся первой оплатой. */
    std::string revenueCurrency_;
};

/**
 * @brief Формирователь текстовых отчётов по статистике агентства.
 */
class ReportGenerator {
public:
    ReportGenerator();

    /**
     * @brief Собирает отчёт по выручке за все месяцы.
     * @param statistics Накопленная статистика агентства.
     * @return Готовый текст отчёта.
     */
    std::string revenueReport(const BookingStatistics& statistics) const;

    /**
     * @brief Собирает отчёт о самых продаваемых турах.
     * @param statistics Накопленная статистика агентства.
     * @param topCount Число лидеров в отчёте.
     */
    std::string popularToursReport(const BookingStatistics& statistics, int topCount) const;

    /**
     * @brief Собирает сводку по статусам бронирований.
     * @param statistics Накопленная статистика агентства.
     */
    std::string statusSummaryReport(const BookingStatistics& statistics) const;

private:
    /** Заголовок, который печатается в начале каждого отчёта. */
    std::string reportTitle(const std::string& reportName) const;
};

}

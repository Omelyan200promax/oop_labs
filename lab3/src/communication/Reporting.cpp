#include "communication/Reporting.hpp"

#include <algorithm>
#include <sstream>

#include "catalog/Tour.hpp"

namespace travel {

namespace {

// Число лидеров, показываемых в отчёте по умолчанию
constexpr int DEFAULT_TOP_COUNT = 3;

}

BookingStatistics::BookingStatistics()
    : totalBookings_(0), totalRevenue_(0, "BYN"), revenueCurrency_("BYN") {
}

void BookingStatistics::recordBooking(const Booking& booking) {
    ++statusCounts_[booking.status()];
    ++tourBookingCounts_[booking.tour()->title()];
    ++totalBookings_;
}

void BookingStatistics::recordPayment(const Booking& booking) {
    // Оплаченная поездка перестаёт быть «новой заявкой», отражаем это в счётчиках,
    // иначе сводка по статусам продолжала бы считать её новой
    if (statusCounts_[BookingStatus::New] > 0) {
        --statusCounts_[BookingStatus::New];
    }
    ++statusCounts_[BookingStatus::Paid];
    // Ключ месяца берём из даты вылета, чтобы выручка попадала
    // в месяц поездки, а не в месяц оплаты
    const Date departureDate = booking.tour()->departureDate();
    std::ostringstream monthKeyStream;
    if (departureDate.month() < 10) {
        monthKeyStream << "0";
    }
    monthKeyStream << departureDate.month() << "." << departureDate.year();
    const std::string monthKey = monthKeyStream.str();

    // insert_or_assign не требует конструктора по умолчанию у Money
    const std::string& bookingCurrency = booking.totalPrice().currencyCode();
    if (revenueCurrency_ != bookingCurrency) {
        // Смешивать выручку в разных валютах нельзя: пока статистика пуста,
        // просто запоминаем валюту первой оплаты
        if (!totalRevenue_.isZero() || !revenueByMonth_.empty()) {
            throw CurrencyConversionException("выручка уже учитывается в " + revenueCurrency_);
        }
        revenueCurrency_ = bookingCurrency;
        totalRevenue_ = Money(0, bookingCurrency);
    }

    const Money currentMonthRevenue = revenueForMonth(monthKey);
    revenueByMonth_.insert_or_assign(monthKey,
                                     currentMonthRevenue.add(booking.totalPrice()));
    totalRevenue_ = totalRevenue_.add(booking.totalPrice());
}

void BookingStatistics::recordCancellation(const Booking& booking) {
    // В статистике заявка числилась новой либо, после полной оплаты, оплаченной;
    // статус берём по наличию проведённого платежа, а не по текущему состоянию,
    // потому что отменять можно и подтверждённую заявку
    const BookingStatus knownAs =
        booking.payment() != nullptr ? BookingStatus::Paid : BookingStatus::New;
    if (statusCounts_[knownAs] > 0) {
        --statusCounts_[knownAs];
    }
    ++statusCounts_[BookingStatus::Cancelled];
}

int BookingStatistics::statusCount(BookingStatus status) const {
    const auto statusIterator = statusCounts_.find(status);
    return statusIterator == statusCounts_.end() ? 0 : statusIterator->second;
}

Money BookingStatistics::revenueForMonth(const std::string& monthKey) const {
    const auto revenueIterator = revenueByMonth_.find(monthKey);
    return revenueIterator == revenueByMonth_.end() ? Money(0, revenueCurrency_)
                                                    : revenueIterator->second;
}

std::string BookingStatistics::mostPopularTourTitle() const {
    std::string bestTitle = "нет данных";
    int bestCount = 0;
    for (const auto& tourCount : tourBookingCounts_) {
        if (tourCount.second > bestCount) {
            bestTitle = tourCount.first;
            bestCount = tourCount.second;
        }
    }
    return bestTitle;
}

std::vector<std::pair<std::string, int>> BookingStatistics::topTours(int count) const {
    std::vector<std::pair<std::string, int>> rating(tourBookingCounts_.begin(),
                                                    tourBookingCounts_.end());
    // Сортируем по числу бронирований, при равенстве по алфавиту
    std::sort(rating.begin(), rating.end(),
              [](const std::pair<std::string, int>& first, const std::pair<std::string, int>& second) {
                  if (first.second == second.second) {
                      return first.first < second.first;
                  }
                  return first.second > second.second;
              });
    if (static_cast<int>(rating.size()) > count) {
        rating.resize(static_cast<size_t>(count));
    }
    return rating;
}

ReportGenerator::ReportGenerator() {
}

std::string ReportGenerator::revenueReport(const BookingStatistics& statistics) const {
    std::ostringstream report;
    report << reportTitle("выручка") << "\nВсего бронирований: "
           << statistics.totalBookings() << "\nОплаченная выручка: "
           << statistics.totalRevenue().toString();
    return report.str();
}

std::string ReportGenerator::popularToursReport(const BookingStatistics& statistics,
                                                int topCount) const {
    std::ostringstream report;
    report << reportTitle("самые продаваемые туры");
    const int lines = topCount > 0 ? topCount : DEFAULT_TOP_COUNT;
    const std::vector<std::pair<std::string, int>> rating = statistics.topTours(lines);
    if (rating.empty()) {
        report << "\nБронирований пока не было";
    }
    for (size_t place = 0; place < rating.size(); ++place) {
        report << "\n" << place + 1 << ". " << rating[place].first
               << " (бронирований: " << rating[place].second << ")";
    }
    return report.str();
}

std::string ReportGenerator::statusSummaryReport(const BookingStatistics& statistics) const {
    std::ostringstream report;
    report << reportTitle("статусы бронирований")
           << "\nНовые заявки: " << statistics.statusCount(BookingStatus::New)
           << "\nПодтверждённые: " << statistics.statusCount(BookingStatus::Confirmed)
           << "\nОплаченные: " << statistics.statusCount(BookingStatus::Paid)
           << "\nОтменённые: " << statistics.statusCount(BookingStatus::Cancelled)
           << "\nЗавершённые: " << statistics.statusCount(BookingStatus::Completed);
    return report.str();
}

std::string ReportGenerator::reportTitle(const std::string& reportName) const {
    return "Отчёт агентства: " + reportName;
}

}

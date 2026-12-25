#include "booking/TravelVoucher.hpp"

#include <sstream>

#include "core/Exceptions.hpp"

namespace travel {

TravelVoucher::TravelVoucher(const std::string& number, const Booking* booking,
                             const Date& issueDate)
    : number_(number),
      booking_(booking),
      issueDate_(issueDate),
      validUntil_(issueDate.addDays(DEFAULT_VALID_DAYS)),
      used_(false) {
    // Путёвка выдаётся только по оплаченной поездке
    if (booking_ == nullptr || booking_->status() != BookingStatus::Paid) {
        throw InvalidBookingDataException("путёвка выдаётся только по оплаченному бронированию");
    }
}

bool TravelVoucher::isValidAt(const Date& date) const {
    return !used_ && !date.isAfter(validUntil_);
}

void TravelVoucher::markUsedAt(const Date& useDate) {
    if (!isValidAt(useDate)) {
        throw InvalidBookingDataException("срок действия путёвки " + number_ + " истёк");
    }
    used_ = true;
}

std::string TravelVoucher::describe() const {
    std::ostringstream stream;
    stream << "Путёвка " << number_ << " по " << booking_->number() << ", выдана "
           << issueDate_.toString() << ", действует до " << validUntil_.toString()
           << (used_ ? ", использована" : "");
    return stream.str();
}

}

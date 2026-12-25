#include "catalog/VisaSupport.hpp"

#include <sstream>

#include "core/Exceptions.hpp"

namespace travel {

namespace {

// Дата по умолчанию у черновика, пока заявка не подана
constexpr int UNSUBMITTED_YEAR = 1900;
constexpr int UNSUBMITTED_MONTH = 1;
constexpr int UNSUBMITTED_DAY = 1;

}

std::string visaStatusName(VisaStatus status) {
    switch (status) {
        case VisaStatus::Submitted:
            return "на рассмотрении";
        case VisaStatus::Approved:
            return "одобрена";
        case VisaStatus::Rejected:
            return "отказано";
        default:
            return "черновик";
    }
}

VisaApplication::VisaApplication(const std::string& destinationCountry,
                                 const std::string& applicantName,
                                 const std::string& passportNumber)
    : destinationCountry_(destinationCountry),
      applicantName_(applicantName),
      passportNumber_(passportNumber),
      status_(VisaStatus::Draft),
      submittedDate_(UNSUBMITTED_YEAR, UNSUBMITTED_MONTH, UNSUBMITTED_DAY) {
}

void VisaApplication::submit(const Date& submitDate) {
    if (status_ != VisaStatus::Draft) {
        throw TravelException("заявку нельзя подать повторно, статус: " + visaStatusName(status_));
    }
    status_ = VisaStatus::Submitted;
    submittedDate_ = submitDate;
}

void VisaApplication::approve(const std::string& note) {
    ensureStatusIs(VisaStatus::Submitted, "одобрить");
    status_ = VisaStatus::Approved;
    decisionNote_ = note;
}

void VisaApplication::reject(const std::string& note) {
    ensureStatusIs(VisaStatus::Submitted, "отклонить");
    status_ = VisaStatus::Rejected;
    decisionNote_ = note;
}

bool VisaApplication::isProcessed() const {
    return status_ == VisaStatus::Approved || status_ == VisaStatus::Rejected;
}

int VisaApplication::waitingDaysAt(const Date& onDate) const {
    if (status_ == VisaStatus::Draft) {
        return 0;
    }
    return submittedDate_.daysBetween(onDate);
}

bool VisaApplication::isOverdueAt(const Date& onDate) const {
    return status_ == VisaStatus::Submitted && waitingDaysAt(onDate) > MAX_PROCESSING_DAYS;
}

std::string VisaApplication::describe() const {
    std::ostringstream stream;
    stream << "Виза в " << destinationCountry_ << ", заявитель: " << applicantName_
           << ", статус: " << visaStatusName(status_);
    if (!decisionNote_.empty()) {
        stream << " (" << decisionNote_ << ")";
    }
    return stream.str();
}

void VisaApplication::ensureStatusIs(VisaStatus expected, const std::string& action) const {
    if (status_ != expected) {
        throw TravelException("нельзя " + action + " заявку со статусом " +
                              visaStatusName(status_));
    }
}

}

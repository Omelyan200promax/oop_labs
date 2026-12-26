#pragma once

#include <string>

#include "core/Date.hpp"

namespace travel {

/** @brief Состояние визовой заявки. */
enum class VisaStatus {
    Draft,
    Submitted,
    Approved,
    Rejected
};

/** @brief Возвращает русское название состояния визовой заявки. */
std::string visaStatusName(VisaStatus status);

/**
 * @brief Визовая заявка туриста с решением консульства.
 *
 * Заявка проходит путь от черновика до одобрения или отказа,
 * повторная подача после решения запрещена.
 */
class VisaApplication {
public:
    /** Максимальный срок рассмотрения заявки, в днях. */
    static constexpr int MAX_PROCESSING_DAYS = 30;

    VisaApplication(const std::string& destinationCountry, const std::string& applicantName,
                    const std::string& passportNumber);

    const std::string& destinationCountry() const { return destinationCountry_; }
    VisaStatus status() const { return status_; }

    /**
     * @brief Подаёт заявку в консульство.
     * @param submitDate Дата подачи.
     * @throw TravelException если заявка уже подана или уже закрыта.
     */
    void submit(const Date& submitDate);

    /**
     * @brief Одобряет заявку с комментарием.
     * @param note Заметка консульства, например срок действия визы.
     * @throw TravelException если заявка не в статусе подачи.
     */
    void approve(const std::string& note);

    /**
     * @brief Отказывает в заявке с причиной.
     * @param note Причина отказа.
     * @throw TravelException если заявка не в статусе подачи.
     */
    void reject(const std::string& note);

    /** @brief Проверяет, что по заявке уже есть решение. */
    bool isProcessed() const;

    /**
     * @brief Считает, сколько дней заявка находится на рассмотрении.
     * @param onDate Дата, на которую считаем ожидание.
     */
    int waitingDaysAt(const Date& onDate) const;

    /** @brief Проверяет, не зависла ли заявка дольше допустимого срока. */
    bool isOverdueAt(const Date& onDate) const;

    /** @brief Возвращает описание заявки с текущим статусом. */
    std::string describe() const;

private:
    void ensureStatusIs(VisaStatus expected, const std::string& action) const;

    std::string destinationCountry_;
    std::string applicantName_;
    std::string passportNumber_;
    VisaStatus status_;
    Date submittedDate_;
    std::string decisionNote_;
};

}

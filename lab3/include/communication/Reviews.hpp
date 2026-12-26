#pragma once

#include <string>

#include "core/Date.hpp"

namespace travel {

/**
 * @brief Отзыв клиента о поездке с проверкой текста и оценки.
 *
 * Оценка задаётся по пятибалльной шкале, текст проверяется на длину,
 * чтобы в отзыве было что читать.
 */
class Review {
public:
    /** Границы шкалы оценки поездки. */
    static constexpr int MIN_RATING = 1;
    static constexpr int MAX_RATING = 5;
    /** Оценка, начиная с которой отзыв считается хвалебным. */
    static constexpr int POSITIVE_RATING = 4;
    /** Ограничения длины текста отзыва. */
    static constexpr int MIN_TEXT_LENGTH = 10;
    static constexpr int MAX_TEXT_LENGTH = 500;

    Review(const std::string& authorName, int rating, const std::string& text, const Date& date);

    /**
     * @brief Создаёт проверенный отзыв.
     * @param authorName Имя автора отзыва.
     * @param rating Оценка от 1 до 5.
     * @param text Текст отзыва.
     * @param date Дата написания.
     * @throw InvalidReviewDataException если оценка вне шкалы или текст короткий.
     */
    static Review create(const std::string& authorName, int rating, const std::string& text,
                         const Date& date);

    int rating() const { return rating_; }

    /** @brief Проверяет, что отзыв хвалебный. */
    bool isPositive() const;

    /** @brief Публикует отзыв, до этого он скрыт. */
    void publish();

    /** @brief Проверяет, что отзыв опубликован. */
    bool isPublished() const { return published_; }

    /**
     * @brief Исправляет текст опубликованного отзыва с повторной проверкой.
     * @param newText Новый текст отзыва.
     * @throw InvalidReviewDataException если текст не проходит по длине.
     */
    void editText(const std::string& newText);

    /** @brief Возвращает текст отзыва с оценкой и автором. */
    std::string describe() const;

private:
    static void validate(int rating, const std::string& text);

    std::string authorName_;
    int rating_;
    std::string text_;
    Date date_;
    bool published_;
};

}

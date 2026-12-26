#include "communication/Reviews.hpp"

#include <sstream>

#include "core/Exceptions.hpp"

namespace travel {

Review::Review(const std::string& authorName, int rating, const std::string& text,
               const Date& date)
    : authorName_(authorName), rating_(rating), text_(text), date_(date), published_(false) {
    validate(rating, text);
}

Review Review::create(const std::string& authorName, int rating, const std::string& text,
                      const Date& date) {
    // Конструктор сам проверяет данные и кидает исключение при проблемах
    return Review(authorName, rating, text, date);
}

bool Review::isPositive() const {
    return rating_ >= POSITIVE_RATING;
}

void Review::publish() {
    published_ = true;
}

void Review::editText(const std::string& newText) {
    validate(rating_, newText);
    text_ = newText;
}

std::string Review::describe() const {
    std::ostringstream stream;
    stream << authorName_ << ", оценка " << rating_ << " из " << MAX_RATING << " ("
           << date_.toString() << "): " << text_;
    return stream.str();
}

void Review::validate(int rating, const std::string& text) {
    const bool ratingOk = rating >= MIN_RATING && rating <= MAX_RATING;
    if (!ratingOk) {
        throw InvalidReviewDataException("оценка должна быть от " + std::to_string(MIN_RATING) +
                                         " до " + std::to_string(MAX_RATING));
    }
    const bool textOk = text.length() >= MIN_TEXT_LENGTH && text.length() <= MAX_TEXT_LENGTH;
    if (!textOk) {
        throw InvalidReviewDataException("текст отзыва должен быть от " +
                                         std::to_string(MIN_TEXT_LENGTH) + " до " +
                                         std::to_string(MAX_TEXT_LENGTH) + " символов");
    }
}

}

/**
 * @file console_io.hpp
 * @brief Ввод-вывод консольного приложения и общий цикл меню.
 */
#pragma once

#include <charconv>
#include <cstddef>
#include <functional>
#include <iosfwd>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace lab4::app {

/// Поток ввода закончился (например, нажато Ctrl+D / Ctrl+Z).
class InputClosedError : public std::runtime_error {
public:
    InputClosedError();
};

/**
 * @brief Разбирает число из строки целиком.
 * @tparam Number Целый тип результата.
 * @param text Строка без пробелов по краям.
 * @return Число или std::nullopt, если строка не является числом типа Number.
 */
template <typename Number>
std::optional<Number> parseNumber(std::string_view text)
{
    Number value{};
    const char* const textEnd = text.data() + text.size();
    const auto [stoppedAt, errorCode] = std::from_chars(text.data(), textEnd, value);
    if (errorCode != std::errc{} || stoppedAt != textEnd) {
        return std::nullopt;
    }
    return value;
}

/**
 * @brief Делит строку на слова, разделённые пробельными символами.
 * @param line Исходная строка.
 * @return Слова в порядке следования.
 */
std::vector<std::string> splitWords(const std::string& line);

/**
 * @brief Обёртка над потоками ввода-вывода: подсказки и проверка введённых значений.
 *
 * Потоки передаются снаружи, поэтому интерфейс можно подменить при тестировании.
 */
class ConsoleIo {
public:
    /**
     * @param input  Поток ввода.
     * @param output Поток вывода.
     */
    ConsoleIo(std::istream& input, std::ostream& output);

    /// @return Поток вывода.
    std::ostream& out();

    /**
     * @brief Печатает подсказку и читает строку.
     * @throws InputClosedError если ввод закончился.
     */
    std::string askLine(const std::string& prompt);

    /**
     * @brief Запрашивает число, повторяя запрос до корректного ввода.
     * @tparam Number Целый тип.
     * @throws InputClosedError если ввод закончился.
     */
    template <typename Number>
    Number askNumber(const std::string& prompt)
    {
        while (true) {
            const std::optional<Number> number = parseNumber<Number>(askLine(prompt));
            if (number.has_value()) {
                return *number;
            }
            printInvalidNumber();
        }
    }

private:
    void printInvalidNumber();

    std::istream& input_;
    std::ostream& output_;
};

/// Пункт меню: заголовок и действие.
struct MenuItem {
    std::string title;
    std::function<void()> action;
};

/**
 * @brief Показывает меню и выполняет выбранные пункты, пока не выбран выход.
 *
 * Исключения, брошенные действием, перехватываются и печатаются как сообщение об ошибке;
 * InputClosedError пробрасывается наружу.
 *
 * @param io        Ввод-вывод.
 * @param title     Заголовок меню.
 * @param items     Пункты меню (нумеруются с 1).
 * @param exitTitle Название пункта 0.
 */
void runMenuLoop(ConsoleIo& io, const std::string& title, const std::vector<MenuItem>& items,
                 const std::string& exitTitle);

}  // namespace lab4::app

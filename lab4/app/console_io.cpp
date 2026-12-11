/**
 * @file console_io.cpp
 * @brief Реализация ввода-вывода консольного приложения.
 */
#include "console_io.hpp"

#include <iostream>
#include <sstream>

namespace lab4::app
{

    namespace
    {

        constexpr std::size_t kExitChoice = 0;

        void printMenu(std::ostream &output, const std::string &title, const std::vector<MenuItem> &items,
                       const std::string &exitTitle)
        {
            output << "\n " << title << " \n";
            for (std::size_t index = 0; index < items.size(); ++index)
            {
                output << (index + 1) << ". " << items[index].title << '\n';
            }
            output << kExitChoice << ". " << exitTitle << '\n';
        }

        void executeItem(ConsoleIo &io, const MenuItem &item)
        {
            try
            {
                item.action();
            }
            catch (const InputClosedError &)
            {
                throw;
            }
            catch (const std::exception &error)
            {
                io.out() << "Ошибка: " << error.what() << '\n';
            }
        }

    } // namespace

    InputClosedError::InputClosedError() : std::runtime_error("Ввод завершён") {}

    std::vector<std::string> splitWords(const std::string &line)
    {
        std::istringstream stream(line);
        std::vector<std::string> words;
        std::string word;
        while (stream >> word)
        {
            words.push_back(word);
        }
        return words;
    }

    ConsoleIo::ConsoleIo(std::istream &input, std::ostream &output) : input_(input), output_(output) {}

    std::ostream &ConsoleIo::out()
    {
        return output_;
    }

    std::string ConsoleIo::askLine(const std::string &prompt)
    {
        output_ << prompt << std::flush;
        std::string line;
        if (!std::getline(input_, line))
        {
            throw InputClosedError();
        }
        return line;
    }

    void ConsoleIo::printInvalidNumber()
    {
        output_ << "Нужно ввести целое число (для идентификаторов и пунктов меню — неотрицательное), попробуйте ещё раз.\n";
    }

    void runMenuLoop(ConsoleIo &io, const std::string &title, const std::vector<MenuItem> &items,
                     const std::string &exitTitle)
    {
        while (true)
        {
            printMenu(io.out(), title, items, exitTitle);
            const auto choice = io.askNumber<std::size_t>("Ваш выбор: ");
            if (choice == kExitChoice)
            {
                return;
            }
            if (choice > items.size())
            {
                io.out() << "Нет такого пункта меню.\n";
                continue;
            }
            executeItem(io, items[choice - 1]);
        }
    }

} // namespace lab4::app

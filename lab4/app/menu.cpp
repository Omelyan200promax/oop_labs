/**
 * @file menu.cpp
 * @brief Реализация главного меню.
 */
#include "menu.hpp"

namespace lab4::app {

Menu::Menu(ConsoleIo& io) : io_(io), sortingMenu_(io), graphMenu_(io) {}

void Menu::run()
{
    const std::vector<MenuItem> items{
        {"Сортировки (Binary tree sort, MSD Radix sort)", [this] { sortingMenu_.run(); }},
        {"Ориентированный граф", [this] { graphMenu_.run(); }},
    };
    runMenuLoop(io_, "Лабораторная работа №4. Главное меню", items, "Выход");
}

}  // namespace lab4::app

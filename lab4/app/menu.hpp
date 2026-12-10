/**
 * @file menu.hpp
 * @brief Главное меню приложения.
 */
#pragma once

#include "console_io.hpp"
#include "graph_menu.hpp"
#include "sorting_menu.hpp"

namespace lab4::app {

/**
 * @brief Главное меню: выбор между демонстрацией сортировок и работой с графом.
 */
class Menu {
public:
    /// @param io Ввод-вывод, через который работает меню.
    explicit Menu(ConsoleIo& io);

    /// Запускает главное меню и работает, пока пользователь не выберет выход.
    void run();

private:
    ConsoleIo& io_;
    SortingMenu sortingMenu_;
    GraphMenu graphMenu_;
};

}  // namespace lab4::app

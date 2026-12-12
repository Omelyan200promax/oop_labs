/**
 * @file main.cpp
 * @brief Точка входа консольного приложения лабораторной работы №4.
 */
#include <cstdlib>
#include <iostream>

#include "console_io.hpp"
#include "menu.hpp"

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

/// Включает UTF-8 в консоли Windows, чтобы корректно отображалась кириллица.
void configureConsoleEncoding()
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

}  // namespace

/// Запускает главное меню.
int main()
{
    configureConsoleEncoding();
    lab4::app::ConsoleIo io(std::cin, std::cout);
    lab4::app::Menu menu(io);
    try {
        menu.run();
    } catch (const lab4::app::InputClosedError&) {
        io.out() << "\nВвод завершён, выход из программы.\n";
    }
    return EXIT_SUCCESS;
}

#include <iostream>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifdef interface
#undef interface
#endif
#endif

#include "ConsoleInterface.hpp"
#include "DemoData.hpp"

int main()
{
#ifdef _WIN32
    // Исходники и строки в UTF-8, а консоль Windows по умолчанию в CP866/CP1251.
    // Переключаем вывод и ввод консоли на UTF-8, чтобы русский текст не превращался в «кракозябры».
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    travel::TravelAgency agency = travel::buildDemoAgency();
    travel::ConsoleInterface console(agency);
    console.run();
    return 0;
}
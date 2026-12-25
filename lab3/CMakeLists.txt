cmake_minimum_required(VERSION 3.16)

project(travel_booking_lab3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# --- Покрытие кода (gcov/gcovr) ---
# Включение: cmake .. -DTRAVEL_COVERAGE=ON (только GCC/Clang, оптимизации отключаются).
option(TRAVEL_COVERAGE "Собрать с инструментацией покрытия (gcov)" OFF)
if(TRAVEL_COVERAGE AND NOT MSVC)
    add_compile_options(-O0 -g --coverage)
    add_link_options(--coverage)
endif()

# Исходники домена: интерфейсы в include, реализации в src.
# Внутри src блоки повторяют логические подпапки заголовков:
# core, people, catalog, booking, finance, communication.
add_library(travel_core STATIC
    src/core/Date.cpp
    src/core/DateRange.cpp
    src/core/Money.cpp
    src/core/GeoLocation.cpp
    src/core/Documents.cpp
    src/people/Person.cpp
    src/people/LoyaltyProgram.cpp
    src/catalog/Itinerary.cpp
    src/catalog/AirTransport.cpp
    src/catalog/Flight.cpp
    src/catalog/Accommodation.cpp
    src/catalog/Services.cpp
    src/catalog/Insurance.cpp
    src/catalog/VisaSupport.cpp
    src/catalog/Tour.cpp
    src/booking/Booking.cpp
    src/booking/BookingManager.cpp
    src/booking/SearchEngine.cpp
    src/booking/TravelVoucher.cpp
    src/finance/Pricing.cpp
    src/finance/CancellationPolicy.cpp
    src/finance/Finance.cpp
    src/finance/Payments.cpp
    src/communication/Notifications.cpp
    src/communication/Reviews.cpp
    src/communication/Reporting.cpp
    src/TravelAgency.cpp
)

target_include_directories(travel_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Консольное приложение отделено от домена и живёт в app
add_executable(travel_app
    app/main.cpp
    app/ConsoleInterface.cpp
    app/DemoData.cpp
)

target_include_directories(travel_app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/app)
target_link_libraries(travel_app PRIVATE travel_core)

# --- Модульные тесты ---
# Тесты на Google Test собираются по умолчанию.
# Отключить (например, без доступа в интернет): cmake .. -DTRAVEL_BUILD_TESTS=OFF
option(TRAVEL_BUILD_TESTS "Собрать модульные тесты (Google Test)" ON)
if(TRAVEL_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# MSVC корректно собирает исходники в кодировке UTF-8,
# GCC и Clang включаем с предупреждениями по умолчанию
if(MSVC)
    add_compile_options(/utf-8)
else()
    target_compile_options(travel_core PRIVATE -Wall -Wextra)
    target_compile_options(travel_app PRIVATE -Wall -Wextra)
endif()

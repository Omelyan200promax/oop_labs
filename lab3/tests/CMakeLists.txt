# Модульные тесты на Google Test.
#
# Библиотека googletest скачивается при первой конфигурации проекта,
# поэтому для сборки тестов нужен доступ в интернет. Без интернета
# собирайте с флагом -DTRAVEL_BUILD_TESTS=OFF: останется только travel_app.
# Повторные конфигурации берут googletest из кеша и сети не требуют.

include(FetchContent)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.14.0
)
# На Windows с MSVC не переопределяем рантайм-библиотеку проекта
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(travel_tests
    CoreTest.cpp
    PeopleTest.cpp
    CatalogTest.cpp
    BookingTest.cpp
    FinanceTest.cpp
    CommunicationTest.cpp
    TravelAgencyTest.cpp
)

target_include_directories(travel_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(travel_tests PRIVATE travel_core GTest::gtest_main)

if(NOT MSVC)
    target_compile_options(travel_tests PRIVATE -Wall -Wextra)
endif()

# Каждый тест регистрируется в CTest отдельной строкой
include(GoogleTest)
gtest_discover_tests(travel_tests)

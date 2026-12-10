cmake_minimum_required(VERSION 3.16)
project(lab4 VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

option(ENABLE_COVERAGE "Сборка с покрытием (gcov)" OFF)
if(ENABLE_COVERAGE AND NOT MSVC)
    add_compile_options(--coverage -O0 -g)
    add_link_options(--coverage)
endif()

# Библиотека: шаблонные алгоритмы и контейнер лежат в заголовках include/lab4,
# в src находится только код, который компилируется отдельно.
add_library(lab4_core STATIC
    src/Person.cpp
    src/IteratorChecks.cpp
)
target_include_directories(lab4_core PUBLIC include)
target_compile_features(lab4_core PUBLIC cxx_std_20)

# Консольное приложение с меню.
add_executable(lab4_app
    app/main.cpp
    app/menu.cpp
    app/console_io.cpp
    app/sorting_menu.cpp
    app/graph_menu.cpp
)
target_link_libraries(lab4_app PRIVATE lab4_core)
set_target_properties(lab4_app PROPERTIES OUTPUT_NAME lab4)

# Каталог tests подключается автоматически, как только в нём появится CMakeLists.txt.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/CMakeLists.txt")
    enable_testing()
    add_subdirectory(tests)
endif()
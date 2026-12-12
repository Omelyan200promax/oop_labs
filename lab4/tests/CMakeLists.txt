# Unit-тесты на минимальном собственном каркасе (test_framework.hpp), без внешних зависимостей.
add_executable(lab4_tests
    test_main.cpp
    test_person.cpp
    test_binary_tree_sort.cpp
    test_msd_radix_sort.cpp
    test_msd_radix_sort_large.cpp
    test_graph.cpp
    test_graph_iterators.cpp
)
target_link_libraries(lab4_tests PRIVATE lab4_core)
add_test(NAME lab4_tests COMMAND lab4_tests)

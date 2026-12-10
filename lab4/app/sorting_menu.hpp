/**
 * @file sorting_menu.hpp
 * @brief Меню демонстрации сортировок.
 */
#pragma once

#include <string>
#include <vector>

#include "console_io.hpp"
#include "lab4/Person.hpp"

namespace lab4::app {

/**
 * @brief Подменю сортировок: целые числа, строки и объекты Person.
 *
 * Каждая сортировка выполняется выбранным алгоритмом и сверяется со
 * стандартным std::stable_sort.
 */
class SortingMenu {
public:
    /// @param io Ввод-вывод, через который работает меню.
    explicit SortingMenu(ConsoleIo& io);

    /// Запускает подменю.
    void run();

private:
    /// Алгоритм сортировки, выбираемый пользователем.
    enum class Algorithm { BinaryTree, MsdRadix };

    /// Поле объекта Person, по которому выполняется сортировка.
    enum class PersonKey { Age, Name };

    void sortIntegers();
    void sortStrings();
    void sortPeople();

    Algorithm askAlgorithm();
    PersonKey askPersonKey();
    std::vector<int> readIntegers();
    std::vector<std::string> readWords();
    std::vector<Person> readPeople();
    void sortPeopleBy(Algorithm algorithm, PersonKey key, std::vector<Person>& people) const;

    ConsoleIo& io_;
};

}  // namespace lab4::app

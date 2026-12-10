/**
 * @file Person.hpp
 * @brief Пользовательский класс для демонстрации сортировки объектов.
 */
#pragma once

#include <iosfwd>
#include <string>

namespace lab4 {

/**
 * @brief Человек: имя и возраст.
 *
 * Естественный порядок (operator<) — по имени, при равных именах — по возрасту.
 */
class Person {
public:
    /**
     * @brief Создаёт человека.
     * @param name Имя.
     * @param age  Возраст в годах.
     */
    Person(std::string name, unsigned age);

    /// @return Имя.
    const std::string& name() const noexcept;

    /// @return Возраст.
    unsigned age() const noexcept;

    /// Равенство по имени и возрасту.
    bool operator==(const Person& other) const noexcept;

    /// Естественный порядок: сначала имя, затем возраст.
    bool operator<(const Person& other) const noexcept;

private:
    std::string name_;
    unsigned age_;
};

/**
 * @brief Выводит человека в виде «Имя (возраст)».
 * @param output Поток вывода.
 * @param person Выводимый объект.
 * @return Тот же поток.
 */
std::ostream& operator<<(std::ostream& output, const Person& person);

}  // namespace lab4

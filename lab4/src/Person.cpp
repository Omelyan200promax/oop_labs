/**
 * @file Person.cpp
 * @brief Реализация класса Person.
 */
#include "lab4/Person.hpp"

#include <ostream>
#include <utility>

namespace lab4 {

Person::Person(std::string name, unsigned age) : name_(std::move(name)), age_(age) {}

const std::string& Person::name() const noexcept
{
    return name_;
}

unsigned Person::age() const noexcept
{
    return age_;
}

bool Person::operator==(const Person& other) const noexcept
{
    return name_ == other.name_ && age_ == other.age_;
}

bool Person::operator<(const Person& other) const noexcept
{
    if (name_ != other.name_) {
        return name_ < other.name_;
    }
    return age_ < other.age_;
}

std::ostream& operator<<(std::ostream& output, const Person& person)
{
    output << person.name() << " (" << person.age() << ')';
    return output;
}

}  // namespace lab4

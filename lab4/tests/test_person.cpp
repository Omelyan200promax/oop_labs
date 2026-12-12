#include <sstream>

#include "lab4/Person.hpp"
#include "test_framework.hpp"

using lab4::Person;

TEST("Person: геттеры")
{
    const Person person("Анна", 20);
    CHECK_EQ(person.name(), std::string("Анна"));
    CHECK_EQ(person.age(), 20u);
}

TEST("Person: равенство по имени и возрасту")
{
    CHECK(Person("A", 1) == Person("A", 1));
    CHECK(!(Person("A", 1) == Person("A", 2)));
    CHECK(!(Person("A", 1) == Person("B", 1)));
}

TEST("Person: порядок сначала по имени, затем по возрасту")
{
    CHECK(Person("A", 50) < Person("B", 1));
    CHECK(Person("A", 1) < Person("A", 2));
    CHECK(!(Person("A", 2) < Person("A", 1)));
    CHECK(!(Person("A", 1) < Person("A", 1)));
}

TEST("Person: вывод в поток")
{
    std::ostringstream out;
    out << Person("Иван", 33);
    CHECK_EQ(out.str(), std::string("Иван (33)"));
}

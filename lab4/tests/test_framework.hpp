/**
 * @file test_framework.hpp
 * @brief Минимальный каркас unit-тестов: TEST, CHECK, CHECK_EQ, CHECK_THROWS_AS.
 */
#pragma once

#include <exception>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace testfw {

struct TestCase {
    std::string name;
    std::function<void()> body;
};

inline std::vector<TestCase>& registry()
{
    static std::vector<TestCase> tests;
    return tests;
}

inline int& failureCount()
{
    static int count = 0;
    return count;
}

struct Registrar {
    Registrar(std::string name, std::function<void()> body) { registry().push_back({std::move(name), std::move(body)}); }
};

inline void reportFailure(const char* file, int line, const std::string& message)
{
    ++failureCount();
    std::cerr << "    " << file << ':' << line << ": " << message << '\n';
}

template <typename A, typename B>
void checkEqual(const A& actual, const B& expected, const char* actualText, const char* expectedText, const char* file,
                int line)
{
    if (!(actual == expected)) {
        std::ostringstream message;
        message << "CHECK_EQ(" << actualText << ", " << expectedText << ") не выполнено";
        reportFailure(file, line, message.str());
    }
}

inline int runAll()
{
    int failedTests = 0;
    for (const TestCase& test : registry()) {
        const int before = failureCount();
        try {
            test.body();
        } catch (const std::exception& error) {
            reportFailure(__FILE__, __LINE__, std::string("неожиданное исключение: ") + error.what());
        } catch (...) {
            reportFailure(__FILE__, __LINE__, "неожиданное исключение неизвестного типа");
        }
        const bool ok = failureCount() == before;
        std::cout << (ok ? "[ OK ] " : "[FAIL] ") << test.name << '\n';
        failedTests += ok ? 0 : 1;
    }
    std::cout << registry().size() - static_cast<std::size_t>(failedTests) << '/' << registry().size()
              << " тестов пройдено\n";
    return failedTests == 0 ? 0 : 1;
}

}  // namespace testfw

#define TEST_CONCAT_INNER(a, b) a##b
#define TEST_CONCAT(a, b) TEST_CONCAT_INNER(a, b)

#define TEST(name)                                                                      \
    static void TEST_CONCAT(test_body_, __LINE__)();                                    \
    static const testfw::Registrar TEST_CONCAT(test_reg_, __LINE__)(name, TEST_CONCAT(test_body_, __LINE__)); \
    static void TEST_CONCAT(test_body_, __LINE__)()

#define CHECK(condition)                                                                \
    do {                                                                                \
        if (!(condition)) testfw::reportFailure(__FILE__, __LINE__, "CHECK(" #condition ") не выполнено"); \
    } while (false)

#define CHECK_EQ(actual, expected) testfw::checkEqual((actual), (expected), #actual, #expected, __FILE__, __LINE__)

#define CHECK_THROWS_AS(expression, ExceptionType)                                      \
    do {                                                                                \
        bool caught = false;                                                            \
        try {                                                                           \
            (void)(expression);                                                         \
        } catch (const ExceptionType&) {                                                \
            caught = true;                                                              \
        } catch (...) {                                                                 \
        }                                                                               \
        if (!caught) testfw::reportFailure(__FILE__, __LINE__, "ожидалось исключение " #ExceptionType " в " #expression); \
    } while (false)

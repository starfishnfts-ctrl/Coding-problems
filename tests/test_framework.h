#pragma once

// Minimal dependency-free test framework: TEST(name) registers a case, CHECK*
// macros record failures, and main() reports them.

#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace testing {

struct TestCase {
  std::string name;
  std::function<void(int&)> body;
};

inline std::vector<TestCase>& registry() {
  static std::vector<TestCase> cases;
  return cases;
}

struct Registrar {
  Registrar(const std::string& name, std::function<void(int&)> body) {
    registry().push_back({name, std::move(body)});
  }
};

inline int run_all() {
  int failed_cases = 0;
  for (const TestCase& test : registry()) {
    int failures = 0;
    test.body(failures);
    if (failures > 0) {
      ++failed_cases;
      std::cout << "FAIL " << test.name << " (" << failures << " check(s))\n";
    } else {
      std::cout << "ok   " << test.name << "\n";
    }
  }
  std::cout << registry().size() - static_cast<std::size_t>(failed_cases) << "/"
            << registry().size() << " test(s) passed\n";
  return failed_cases == 0 ? 0 : 1;
}

template <typename T>
std::string to_text(const T& value) {
  std::ostringstream out;
  out << value;
  return out.str();
}

template <typename T>
std::string to_text(const std::vector<T>& values) {
  std::ostringstream out;
  out << "[";
  for (std::size_t i = 0; i < values.size(); ++i) {
    if (i != 0) out << ", ";
    out << values[i];
  }
  out << "]";
  return out.str();
}

}  // namespace testing

#define TEST(name)                                                        \
  static void name(int& devin_test_failures);                             \
  static ::testing::Registrar devin_registrar_##name(#name, name);        \
  static void name([[maybe_unused]] int& devin_test_failures)

#define CHECK(condition)                                                  \
  do {                                                                    \
    if (!(condition)) {                                                   \
      ++devin_test_failures;                                              \
      std::cout << "  " << __FILE__ << ":" << __LINE__                    \
                << ": CHECK(" #condition ") failed\n";                    \
    }                                                                     \
  } while (false)

#define CHECK_EQ(actual, expected)                                        \
  do {                                                                    \
    const auto& devin_actual = (actual);                                  \
    const auto& devin_expected = (expected);                              \
    if (!(devin_actual == devin_expected)) {                              \
      ++devin_test_failures;                                              \
      std::cout << "  " << __FILE__ << ":" << __LINE__ << ": " #actual    \
                << " == " << ::testing::to_text(devin_actual)             \
                << ", expected " << ::testing::to_text(devin_expected)    \
                << "\n";                                                  \
    }                                                                     \
  } while (false)

#define CHECK_THROWS(expression)                                          \
  do {                                                                    \
    bool devin_threw = false;                                             \
    try {                                                                 \
      (void)(expression);                                                 \
    } catch (...) {                                                       \
      devin_threw = true;                                                 \
    }                                                                     \
    if (!devin_threw) {                                                   \
      ++devin_test_failures;                                              \
      std::cout << "  " << __FILE__ << ":" << __LINE__                    \
                << ": expected " #expression " to throw\n";               \
    }                                                                     \
  } while (false)

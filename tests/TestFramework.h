#pragma once

#include "runtime/Runtime.h"

#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

/** A small framework: each `TEST` registers a function, which fails by throwing. */
namespace test {

struct Test {
	const char* name;
	void (*run)();
};

std::vector<Test>& tests();

struct Registration {
	Registration(const char* name, void (*run)()) { tests().push_back({name, run}); }
};

[[noreturn]] void fail(const char* file, int line, const std::string& message);

template<class T> std::string describe(const T& value) {
	std::ostringstream text;
	if constexpr (requires { value.toUtf8(); }) text << value.toUtf8();
	else text << value;
	return text.str();
}

/** Text files of `tests/reference` with one `name value` pair on each line. */
class Reference {
	std::string path;
	std::map<std::string, std::string> values;

public:
	/** With `--write-reference`, `check` stores the value instead of comparing it. */
	static bool writing;

	explicit Reference(const std::string& file);
	~Reference();
	void check(const std::string& name, const std::string& value);
};

/** An empty folder for the files of the running test. */
runtime::String temporaryFolder();

} // namespace test

#define TEST(name)                                                                                                                         \
	static void test_##name();                                                                                                             \
	static test::Registration registration_##name(#name, test_##name);                                                                     \
	static void test_##name()

#define CHECK(condition)                                                                                                                   \
	do {                                                                                                                                   \
		if (!(condition)) test::fail(__FILE__, __LINE__, #condition);                                                                      \
	} while (false)

#define CHECK_EQUAL(actual, expected)                                                                                                      \
	do {                                                                                                                                   \
		auto actualValue = (actual);                                                                                                       \
		auto expectedValue = (expected);                                                                                                   \
		if (!(actualValue == expectedValue))                                                                                               \
			test::fail(__FILE__, __LINE__,                                                                                                 \
				std::string(#actual " is ") + test::describe(actualValue) + ", expected " + test::describe(expectedValue));                \
	} while (false)

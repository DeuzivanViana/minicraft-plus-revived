#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

/**
 * Runs scripts in Luau that nobody has to trust. This is the only place that knows Luau: the rest of the game sees plain values.
 * All of it belongs to one thread.
 */
namespace script {

/** What went wrong in a script, in words for its author. */
class Error : public std::runtime_error {
public:
	using std::runtime_error::runtime_error;
};

/**
 * A value that goes into or out of a script. An object is only a type and a number, which the game looks up each time it is used:
 * scripts never hold pointers. A table of a script arrives as a `List`, if its keys are 1, 2, 3 and so on, or else as a `Table`. Functions,
 * and tables that are too large or too deep, arrive as `Other`.
 */
struct Value {
	enum class Kind { Nil, Boolean, Number, Text, Object, List, Table, Other };

	Kind kind = Kind::Nil;
	bool boolean = false;
	double number = 0;
	std::string text;
	int type = 0;   // Of an object
	int64_t id = 0; // Of an object
	std::vector<Value> list;
	std::vector<std::pair<std::string, Value>> fields; // Of a table

	Value() = default;
	Value(bool value) : kind(Kind::Boolean), boolean(value) {}
	Value(int value) : kind(Kind::Number), number(value) {}
	Value(double value) : kind(Kind::Number), number(value) {}
	Value(std::string value) : kind(Kind::Text), text(std::move(value)) {}
	Value(const char* value) : Value(std::string(value)) {}
	static Value object(int type, int64_t id);
	static Value listOf(std::vector<Value> values);
	static Value tableOf(std::vector<std::pair<std::string, Value>> fields);
	/** A field of a table, or null. */
	const Value* find(const std::string& name) const;

	bool isNil() const { return kind == Kind::Nil; }
	/** Whether a script would take it for true. */
	bool isTrue() const { return kind != Kind::Nil && (kind != Kind::Boolean || boolean); }
};

/** The arguments of a call from a script. Reading one that is missing or wrong throws an `Error`. For methods, 0 is the object itself. */
class Arguments {
	const std::vector<Value>& values;
	bool isMethod;

	[[noreturn]] void refuse(size_t index, const std::string& expected) const;

public:
	Arguments(const std::vector<Value>& values, bool isMethod) : values(values), isMethod(isMethod) {}

	size_t size() const { return values.size(); }
	const Value& get(size_t index) const;
	double number(size_t index, double min, double max) const;
	/** A number without its fraction. */
	int integer(size_t index, int min, int max) const;
	int integer(size_t index, int min, int max, int fallback) const;
	std::string text(size_t index, size_t maxLength) const;
	/** The number of an object of this type. */
	int64_t object(size_t index, int type) const;
};

/** Functions may throw an `Error` or an exception of the runtime. They must not capture objects that nothing else keeps alive. */
using Function = std::function<Value(const Arguments&)>;

/** A kind of object with methods, `object:method()`, and fields, `object.field`. */
struct ObjectType {
	std::string name;
	std::vector<std::pair<std::string, Function>> methods;
	/** Throws an `Error` if there is no such field. */
	std::function<Value(int64_t id, const std::string& field)> get;
	std::function<void(int64_t id, const std::string& field, const Value& value)> set;
};

struct Limits {
	size_t memory = 32 << 20;
	std::chrono::nanoseconds loading = std::chrono::seconds(1);
	std::chrono::nanoseconds tick = std::chrono::milliseconds(250);
	size_t files = 200;
};

/** The scripts of one mod. They share a limit of memory and time, but not their global variables. */
class Environment {
public:
	struct State;

private:
	std::unique_ptr<State> state;

public:
	/** Returns the source code of a script, or throws an `Error`. */
	using Loader = std::function<std::string(const std::string& name)>;

	Environment(Loader loader, Limits limits = {});
	~Environment();
	Environment(const Environment&) = delete;
	Environment& operator=(const Environment&) = delete;

	/** Adds `library.name`, or a global function if the library is empty. Only possible before the first script runs. */
	void addFunction(const std::string& library, const std::string& name, Function function);
	/** Adds a type and returns its number. */
	int addType(ObjectType type);

	/** Runs a script, unless it ran already, so that its functions can be called. Throws an `Error` if it fails. */
	void load(const std::string& name);
	/** From now on, calls share the time of a tick instead of the time to load. */
	void startTick();
	/** Calls a global function of a script. Returns nil if the script does not have it, and throws an `Error` if it fails. */
	Value call(const std::string& name, const std::string& function, const std::vector<Value>& arguments);
	/** Whether a script has a global function. */
	bool has(const std::string& name, const std::string& function);
};

} // namespace script

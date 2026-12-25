#include "TestFramework.h"

#include "runtime/Runtime.h"
#include "script/Environment.h"

using namespace runtime;
using script::Arguments;
using script::Environment;
using script::Value;

/** The sandbox for scripts, without the game. */

namespace {

using Scripts = std::map<std::string, std::string>;

Environment::Loader from(const Scripts& files) {
	return [files](const std::string& name) {
		auto file = files.find(name);
		if (file == files.end()) throw script::Error("there is no script \"" + name + "\"");
		return file->second;
	};
}

script::Limits quick() {
	script::Limits limits;
	limits.loading = limits.tick = std::chrono::milliseconds(50);
	return limits;
}

/** Runs a script that has to fail and returns the message. */
std::string errorOf(const std::string& source, const Scripts& others = {}) {
	Scripts files = others;
	files["main"] = source;
	Environment environment(from(files), quick());
	const int64_t start = System::nanoTime();
	try {
		environment.load("main");
	} catch (const script::Error& error) {
		CHECK(System::nanoTime() - start < 5'000'000'000);
		return error.what();
	}
	test::fail(__FILE__, __LINE__, "no error: " + source.substr(0, 200));
}

void checkContains(const std::string& text, const std::string& part) {
	if (text.find(part) == std::string::npos) test::fail(__FILE__, __LINE__, "\"" + text + "\" does not have \"" + part + "\"");
}

} // namespace

TEST(scripts_get_and_return_values) {
	Environment environment(from({{"main", "count = 0\nfunction add(a, b) count += 1 return a + b end\nfunction joined(a, b) return a .. tostring(b) end\n"
											"function same(a) return a end\nfunction twice(n) return double(n) + tools.one() end"}}));
	environment.addFunction("", "double", [](const Arguments& arguments) -> Value { return arguments.number(0, -100, 100) * 2; });
	environment.addFunction("tools", "one", [](const Arguments&) -> Value { return 1; });
	const int type = environment.addType({"thing", {}, nullptr, nullptr});
	CHECK_EQUAL(environment.call("main", "add", {1, 2.5}).number, 3.5);
	CHECK_EQUAL(environment.call("main", "joined", {"a", true}).text, std::string("atrue"));
	CHECK_EQUAL(environment.call("main", "twice", {4}).number, 9.0);
	CHECK(environment.call("main", "missing", {}).isNil());
	CHECK(environment.has("main", "add"));
	CHECK(!environment.has("main", "count"));
	CHECK(environment.call("main", "same", {std::string("a\0b", 3)}).text == std::string("a\0b", 3));
	const int64_t id = 0x7123456789ABCDEF;
	CHECK(environment.call("main", "same", {Value::object(type, id)}).id == id);
}

TEST(scripts_use_objects_of_the_game) {
	Environment environment(from({{"main", "function test(a, b) a:grow(2) a.size = a.size + 1 local grow = a.grow grow(a, 1)\n"
											"return `{a == b} {a ~= b} {tostring(a)} {a.size}` end\n"
											"function field(a) return a.sise end function method(a) a:shrink() end function dot(a) a.grow(2) end\n"
											"function meta(a) return getmetatable(a) end"}}));
	int size = 1;
	const int type = environment.addType({"box",
		{{"grow", [&](const Arguments& arguments) -> Value { return size += arguments.integer(1, 0, 10); }}},
		[&](int64_t, const std::string& field) -> Value {
			if (field != "size") throw script::Error("box has no field \"" + field + "\"");
			return size;
		},
		[&](int64_t, const std::string&, const Value& value) { size = static_cast<int>(value.number); }});
	const Value box = Value::object(type, 7);
	CHECK_EQUAL(environment.call("main", "test", {box, box}).text, std::string("true false box 5"));
	CHECK_EQUAL(environment.call("main", "meta", {box}).text, std::string("locked"));
	for (const auto& [function, message] : Scripts {{"field", "sise"}, {"method", "shrink"}, {"dot", "argument 1"}}) {
		try {
			environment.call("main", function, {box});
			CHECK(false);
		} catch (const script::Error& error) {
			checkContains(error.what(), message);
		}
	}
}

TEST(scripts_share_code_with_require) {
	Environment environment(from({{"main", "local tools = require('tools') x = 1 function get() return tools.next() + require('tools').next() end"},
		{"other", "function get() return x end"}, {"tools", "local n = 0 return {next = function() n += 1 return n end}"}}));
	CHECK_EQUAL(environment.call("main", "get", {}).number, 3.0);
	CHECK(environment.call("other", "get", {}).isNil()); // `x` belongs to the other script.
	checkContains(errorOf("require('a')", {{"a", "return require('b')"}, {"b", "return require('a')"}}), "circle");
	checkContains(errorOf("require('../secret')"), "../secret");
	checkContains(errorOf("require('empty')", {{"empty", ""}}), "returns nothing");
}

TEST(script_errors_name_file_and_line) {
	checkContains(errorOf("local a = 1\nlocal b = a.b.c"), "scripts/main.luau:2:");
	checkContains(errorOf("local a = 1\nlocal = 2"), "scripts/main.luau:2:");
	checkContains(errorOf("error({})"), "unknown");
	Environment environment(from({{"main", "\nfunction run() fail() end\nfunction java() throws() end"}}));
	environment.addFunction("", "fail", [](const Arguments&) -> Value { throw script::Error("no luck"); });
	environment.addFunction("", "throws", [](const Arguments&) -> Value { throw new RuntimeException(u"from the game"_s); });
	for (const auto& [function, message] : Scripts {{"run", "scripts/main.luau:2: no luck"}, {"java", "scripts/main.luau:3: from the game"}}) {
		try {
			environment.call("main", function, {});
			CHECK(false);
		} catch (const script::Error& error) {
			CHECK_EQUAL(std::string(error.what()), message);
		}
	}
}

TEST(scripts_cannot_run_forever) {
	const std::string late = "took too long";
	checkContains(errorOf("while true do end"), late);
	checkContains(errorOf("while true do pcall(function() while true do end end) end"), late);
	checkContains(errorOf("local function f() return f() end while true do pcall(f) end"), late);
	checkContains(errorOf("local s = string.rep('a', 1e6) while true do s:find('.-.-.-b') end"), late);
	checkContains(errorOf("setmetatable({}, {__index = function(t, k) while true do end end}).x()"), late);
	checkContains(errorOf("local t = table.create(1e5, 1) while true do table.sort(t, function(a, b) return a < b end) end"), late);
	const std::string text = "local a = string.rep('a', 8e6) ";
	checkContains(errorOf(text + "a:find(string.rep('a', 4e6) .. 'b', 1, true)"), "too long");
	checkContains(errorOf(text + "a:split(string.rep('a', 4e6) .. 'b')"), "too long");
	checkContains(errorOf(text + "a:gsub(string.rep('a', 4e6) .. 'b', '')"), "too long");
	checkContains(errorOf(text + "for x in a:gmatch(string.rep('a', 4e6) .. 'b') do end"), "too long");
}

TEST(all_calls_of_a_tick_share_the_time) {
	Environment environment(from({{"main", "function run() for i = 1, 200000 do end end"}}), quick());
	environment.load("main");
	int calls = 0;
	environment.startTick();
	try {
		for (; calls < 100000; calls++) environment.call("main", "run", {});
	} catch (const script::Error& error) {
		checkContains(error.what(), "took too long");
	}
	CHECK(calls > 0 && calls < 100000);
	for (int i = 0; i < 100; i++) {
		environment.startTick();
		environment.call("main", "run", {});
	}
}

TEST(waiting_is_not_the_fault_of_a_script) {
	Environment environment(from({{"main", "function run() pause() for i = 1, 1000 do end return 1 end"}}), quick());
	environment.addFunction("", "pause", [](const Arguments&) -> Value {
		Thread::sleep(200);
		return {};
	});
	CHECK_EQUAL(environment.call("main", "run", {}).number, 1.0);
}

TEST(scripts_cannot_take_all_memory) {
	checkContains(errorOf("local t = {} for i = 1, 1e9 do t[i] = {i} end"), "");
	checkContains(errorOf("return string.rep('a', 1e9)"), "memory");
	checkContains(errorOf("local s = 'a' while true do s ..= s end"), "memory");
	checkContains(errorOf("local function f(n) return 1 + f(n + 1) end f(1)"), "overflow");
	checkContains(errorOf("local s = '' " + std::string(20000, '(')), "scripts/main.luau");
	errorOf("local s = " + std::string(50000, '{') + std::string(50000, '}'));
	Environment environment(from({{"main", "local kept = {} function fill() for i = 1, 1e9 do kept[i] = string.rep('x', 1000) .. i end end\n"
											"function free() kept = {} return 1 end"}}));
	try {
		environment.call("main", "fill", {});
		CHECK(false);
	} catch (const script::Error& error) {
		checkContains(error.what(), "memory");
	}
	CHECK_EQUAL(environment.call("main", "free", {}).number, 1.0); // Still works
}

TEST(calls_between_game_and_scripts_have_a_limit) {
	Environment* inner = nullptr;
	Environment environment(from({{"main", "function run() again() end"}}));
	inner = &environment;
	environment.addFunction("", "again", [&](const Arguments&) -> Value { return inner->call("main", "run", {}); });
	try {
		environment.call("main", "run", {});
		CHECK(false);
	} catch (const script::Error&) {
	}
}

TEST(scripts_stay_in_the_sandbox) {
	for (const char* name : {"io", "os", "debug", "package", "loadstring", "load", "dofile", "getfenv", "setfenv", "newproxy", "collectgarbage", "coroutine"}) {
		Environment environment(from({{"main", "function get(name) return _G[name] == nil end"}}));
		CHECK(environment.call("main", "get", {name}).boolean);
	}
	errorOf("string.rep = nil");
	errorOf("math.pi = 3");
	errorOf("getmetatable('').__index = {}");
	errorOf("_G.string = {}");
	errorOf(std::string("\x06\x03\x01\x04", 4) + "bytecode");
}

TEST(scripts_pass_tables) {
	Environment environment(from({{"main", "function make() return {title = 'a', cells = {{count = 2}, {count = 3, dim = true}}} end\n"
											"function list() return {4, 5, 6} end function empty() return {} end function mixed() return {1, 2, x = 3} end\n"
											"function read(t) return t.title .. #t.cells .. t.cells[2] .. tostring(t.none) end\n"
											"function circle() local t = {} t.t = t return t end\n"
											"function many() local t = {} for i = 1, 5000 do t[i] = i end return t end\n"
											"function long() local s = string.rep('x', 70000) return {s} end\n"
											"function same(t) return t end"}}));
	const Value made = environment.call("main", "make", {});
	CHECK(made.kind == Value::Kind::Table);
	CHECK_EQUAL(made.find("title")->text, std::string("a"));
	CHECK(made.find("nothing") == nullptr);
	const Value* cells = made.find("cells");
	CHECK(cells != nullptr && cells->kind == Value::Kind::List && cells->list.size() == 2);
	CHECK_EQUAL(cells->list[1].find("count")->number, 3.0);
	CHECK(cells->list[1].find("dim")->isTrue());
	CHECK_EQUAL(environment.call("main", "list", {}).list.size(), size_t(3));
	CHECK(environment.call("main", "empty", {}).kind == Value::Kind::List);
	CHECK(environment.call("main", "mixed", {}).kind == Value::Kind::Table);
	const Value given = Value::tableOf({{"title", "b"}, {"cells", Value::listOf({1, 2})}});
	CHECK_EQUAL(environment.call("main", "read", {given}).text, std::string("b22nil"));
	CHECK_EQUAL(environment.call("main", "read", {environment.call("main", "same", {given})}).text, std::string("b22nil"));
	for (const char* function : {"circle", "many", "long"}) CHECK(environment.call("main", function, {}).kind == Value::Kind::Other);
}

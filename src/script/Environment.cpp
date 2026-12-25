#include "script/Environment.h"

#include "runtime/Runtime.h"

#include "lua.h"
#include "luacode.h"
#include "lualib.h"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <map>

namespace script {

using Clock = std::chrono::steady_clock;
using std::chrono::nanoseconds;

Value Value::object(int type, int64_t id) {
	Value value;
	value.kind = Kind::Object;
	value.type = type;
	value.id = id;
	return value;
}

Value Value::listOf(std::vector<Value> values) {
	Value value;
	value.kind = Kind::List;
	value.list = std::move(values);
	return value;
}

Value Value::tableOf(std::vector<std::pair<std::string, Value>> fields) {
	Value value;
	value.kind = Kind::Table;
	value.fields = std::move(fields);
	return value;
}

const Value* Value::find(const std::string& name) const {
	for (const auto& [key, value] : fields)
		if (key == name) return &value;
	return nullptr;
}

void Arguments::refuse(size_t index, const std::string& expected) const {
	throw Error((isMethod && index == 0 ? "it has to be called with a colon, like object:method()"
										: "argument " + std::to_string(isMethod ? index : index + 1) + " has to be " + expected));
}

const Value& Arguments::get(size_t index) const {
	static const Value nil;
	return index < values.size() ? values[index] : nil;
}

double Arguments::number(size_t index, double min, double max) const {
	const Value& value = get(index);
	if (value.kind != Value::Kind::Number || !(value.number >= min && value.number <= max)) { // Also refuses what is not a number
		char range[80];
		std::snprintf(range, sizeof range, "a number from %.15g to %.15g", min, max);
		refuse(index, range);
	}
	return value.number;
}

int Arguments::integer(size_t index, int min, int max) const { return static_cast<int>(std::floor(number(index, min, max))); }

int Arguments::integer(size_t index, int min, int max, int fallback) const {
	return get(index).isNil() ? fallback : integer(index, min, max);
}

std::string Arguments::text(size_t index, size_t maxLength) const {
	const Value& value = get(index);
	if (value.kind != Value::Kind::Text || value.text.size() > maxLength) {
		refuse(index, "a text of up to " + std::to_string(maxLength) + " bytes");
	}
	return value.text;
}

int64_t Arguments::object(size_t index, int type) const {
	const Value& value = get(index);
	if (value.kind != Value::Kind::Object || value.type != type) refuse(index, "an object of the right kind");
	return value.id;
}

namespace {

constexpr int OBJECT_TAG = 1;
constexpr int MAX_DEPTH = 4;             // Of tables inside tables that reach the game
constexpr size_t MAX_VALUES = 4096;      // In one such table
constexpr size_t MAX_TEXT = 64 << 10;    // Of all its texts together
constexpr double MAX_SEARCH = 1 << 26; // The most steps of a search that cannot be interrupted

struct Object {
	int type;
	int64_t id;
};

struct File {
	bool finished = false;
	int thread = LUA_NOREF; // Keeps its global variables
	int result = LUA_NOREF; // What it returned
};

/** The time in which this thread was working. A phone that pauses the game or is busy does not make a script slow. */
nanoseconds workingTime() {
#ifdef CLOCK_THREAD_CPUTIME_ID
	timespec time {};
	clock_gettime(CLOCK_THREAD_CPUTIME_ID, &time);
	return std::chrono::seconds(time.tv_sec) + nanoseconds(time.tv_nsec);
#else
	return Clock::now().time_since_epoch();
#endif
}

} // namespace

struct Environment::State {
	Loader loader;
	Limits limits;
	size_t memory = 0;
	lua_State* lua = nullptr;
	std::vector<std::unique_ptr<Function>> functions; // Luau keeps pointers to them.
	std::vector<ObjectType> types;
	std::map<std::string, File> files;
	bool sealed = false;

	bool ticking = false;
	int depth = 0; // Of calls inside calls
	nanoseconds used {}, workStart {};
	Clock::time_point start;
	unsigned interrupts = 0;
	bool expired = false;

	static State& of(lua_State* L) { return *static_cast<State*>(lua_callbacks(L)->userdata); }

	static void* allocate(void* userdata, void* block, size_t oldSize, size_t newSize) {
		State& state = *static_cast<State*>(userdata);
		if (newSize == 0) {
			std::free(block);
			state.memory -= oldSize;
			return nullptr;
		}
		if (newSize > oldSize && state.memory + (newSize - oldSize) > state.limits.memory) return nullptr;
		void* result = std::realloc(block, newSize);
		if (result != nullptr) state.memory += newSize - oldSize;
		return result;
	}

	nanoseconds limit() const { return ticking ? limits.tick : limits.loading; }

	/** Luau calls this at each turn of a loop and each call. After the time is over it always throws, so `pcall` does not help. */
	static void interrupt(lua_State* L, int gc) {
		if (gc >= 0) return;
		State& state = of(L);
		if (!state.expired) {
			if ((++state.interrupts & 15) != 0 || Clock::now() - state.start < state.limit() - state.used
				|| workingTime() - state.workStart < state.limit() - state.used) {
				return;
			}
			state.expired = true;
		}
		lua_rawcheckstack(L, 3);
		luaL_where(L, 0); // The script itself, unless a function like `string.gsub` is at work
		if (*lua_tostring(L, -1) == 0) luaL_where(L, 1);
		lua_pushliteral(L, "the script took too long");
		lua_concat(L, 2);
		lua_error(L);
	}

	/** What a table may still contain while it is read */
	struct Budget {
		size_t values = MAX_VALUES, text = MAX_TEXT;
	};

	/** Reads a table without calling anything of the script. Returns false if it is too large or too deep. */
	static bool readTable(lua_State* L, int index, int depth, Budget& budget, Value& result) {
		if (depth > MAX_DEPTH || !lua_checkstack(L, 3)) return false;
		if (index < 0) index = lua_gettop(L) + index + 1;
		const auto length = static_cast<size_t>(lua_objlen(L, index));
		if (length > budget.values) return false;
		result = Value::listOf(std::vector<Value>(length));
		lua_pushnil(L);
		while (lua_next(L, index) != 0) {
			Value value;
			bool fits = budget.values-- > 0;
			if (fits && lua_type(L, -1) == LUA_TTABLE) {
				fits = readTable(L, -1, depth + 1, budget, value);
			} else if (fits) {
				size_t size = 0;
				if (lua_type(L, -1) == LUA_TSTRING) lua_tolstring(L, -1, &size);
				fits = size <= budget.text;
				if (fits) value = read(L, -1);
				budget.text -= fits ? size : 0;
			}
			if (!fits) {
				lua_pop(L, 2);
				return false;
			}
			if (lua_type(L, -2) == LUA_TNUMBER) {
				const double key = lua_tonumber(L, -2);
				if (key >= 1 && key <= static_cast<double>(length) && key == std::floor(key)) result.list[static_cast<size_t>(key) - 1] = std::move(value);
			} else if (lua_type(L, -2) == LUA_TSTRING) { // Not converted, because that would change the key during the loop
				size_t size = 0;
				const char* key = lua_tolstring(L, -2, &size);
				if (size > budget.text) {
					lua_pop(L, 2);
					return false;
				}
				budget.text -= size;
				result.fields.emplace_back(std::string(key, size), std::move(value));
			}
			lua_pop(L, 1);
		}
		if (!result.fields.empty()) result.kind = Value::Kind::Table;
		return true;
	}

	static Value read(lua_State* L, int index) {
		switch (lua_type(L, index)) {
			case LUA_TNONE:
			case LUA_TNIL: return {};
			case LUA_TBOOLEAN: return lua_toboolean(L, index) != 0;
			case LUA_TNUMBER: return lua_tonumber(L, index);
			case LUA_TSTRING: {
				size_t length = 0;
				const char* text = lua_tolstring(L, index, &length);
				return std::string(text, length);
			}
			case LUA_TUSERDATA:
				if (auto* object = static_cast<Object*>(lua_touserdatatagged(L, index, OBJECT_TAG))) return Value::object(object->type, object->id);
				break;
			case LUA_TTABLE: {
				Budget budget;
				Value table;
				if (readTable(L, index, 1, budget, table)) return table;
				break;
			}
			default: break;
		}
		Value other;
		other.kind = Value::Kind::Other;
		return other;
	}

	static void push(lua_State* L, const Value& value) {
		switch (value.kind) {
			case Value::Kind::Boolean: lua_pushboolean(L, value.boolean); break;
			case Value::Kind::Number: lua_pushnumber(L, value.number); break;
			case Value::Kind::Text: lua_pushlstring(L, value.text.data(), value.text.size()); break;
			case Value::Kind::Object: {
				auto* object = static_cast<Object*>(lua_newuserdatataggedwithmetatable(L, sizeof(Object), OBJECT_TAG));
				*object = {value.type, value.id};
				break;
			}
			case Value::Kind::List:
				luaL_checkstack(L, 2, "list");
				lua_createtable(L, static_cast<int>(value.list.size()), 0);
				for (size_t i = 0; i < value.list.size(); i++) {
					push(L, value.list[i]);
					lua_rawseti(L, -2, static_cast<int>(i) + 1);
				}
				break;
			case Value::Kind::Table:
				luaL_checkstack(L, 2, "table");
				lua_createtable(L, 0, static_cast<int>(value.fields.size()));
				for (const auto& [name, field] : value.fields) {
					push(L, field);
					lua_rawsetfield(L, -2, name.c_str());
				}
				break;
			default: lua_pushnil(L); break;
		}
	}

	/** Does something of the game. Its errors become errors of the script. Nothing in it may use Luau, whose errors have to pass. */
	template<class F> static auto guard(lua_State* L, F action) {
		std::string message;
		try {
			return action();
		} catch (const Error& error) {
			message = error.what();
		} catch (runtime::Throwable* error) {
			message = error->getMessage() == nullptr ? "the game could not do this" : error->getMessage().toUtf8();
		}
		luaL_error(L, "%s", message.c_str());
	}

	static int invoke(lua_State* L, const Function& function, bool isMethod) {
		std::vector<Value> values;
		for (int i = 1, count = lua_gettop(L); i <= count; i++) values.push_back(read(L, i));
		push(L, guard(L, [&] { return function(Arguments(values, isMethod)); }));
		return 1;
	}

	template<bool IS_METHOD> static int callFunction(lua_State* L) {
		return invoke(L, *static_cast<Function*>(lua_tolightuserdata(L, lua_upvalueindex(1))), IS_METHOD);
	}

	static const Function* findMethod(const ObjectType& type, const std::string& name) {
		for (const auto& [methodName, function] : type.methods)
			if (methodName == name) return &function;
		return nullptr;
	}

	static const Object& self(lua_State* L) {
		auto* object = static_cast<Object*>(lua_touserdatatagged(L, 1, OBJECT_TAG));
		if (object == nullptr) luaL_error(L, "this is not an object of the game");
		return *object;
	}

	static int callMethod(lua_State* L) {
		const ObjectType& type = of(L).types[static_cast<size_t>(self(L).type)];
		const char* name = lua_namecallatom(L, nullptr);
		const Function* method = name == nullptr ? nullptr : findMethod(type, name);
		if (method == nullptr) luaL_error(L, "%s has no method \"%s\"", type.name.c_str(), name == nullptr ? "" : name);
		return invoke(L, *method, true);
	}

	static int getField(lua_State* L) {
		const Object object = self(L);
		const ObjectType& type = of(L).types[static_cast<size_t>(object.type)];
		const std::string field = luaL_checkstring(L, 2);
		if (const Function* method = findMethod(type, field)) {
			lua_pushlightuserdata(L, const_cast<Function*>(method));
			lua_pushcclosure(L, callFunction<true>, "method", 1);
			return 1;
		}
		push(L, guard(L, [&] { return type.get(object.id, field); }));
		return 1;
	}

	static int setField(lua_State* L) {
		const Object object = self(L);
		const ObjectType& type = of(L).types[static_cast<size_t>(object.type)];
		const std::string field = luaL_checkstring(L, 2);
		const Value value = read(L, 3);
		guard(L, [&] {
			if (!type.set) throw Error(type.name + " has no field \"" + field + "\" that can be changed");
			type.set(object.id, field, value);
			return true;
		});
		return 0;
	}

	static int areEqual(lua_State* L) {
		auto* a = static_cast<Object*>(lua_touserdatatagged(L, 1, OBJECT_TAG));
		auto* b = static_cast<Object*>(lua_touserdatatagged(L, 2, OBJECT_TAG));
		lua_pushboolean(L, a != nullptr && b != nullptr && a->type == b->type && a->id == b->id);
		return 1;
	}

	static int describe(lua_State* L) {
		lua_pushstring(L, of(L).types[static_cast<size_t>(self(L).type)].name.c_str());
		return 1;
	}

	/** Refuses searches that would take minutes, because Luau cannot be interrupted during them, and then calls the original function. */
	static int searchText(lua_State* L) {
		size_t text = 0, pattern = 0;
		if (lua_isstring(L, 1)) lua_tolstring(L, 1, &text);
		if (lua_isstring(L, 2)) lua_tolstring(L, 2, &pattern);
		if (static_cast<double>(text) * static_cast<double>(pattern) > MAX_SEARCH && pattern > 1) luaL_error(L, "the texts are too long");
		lua_pushvalue(L, lua_upvalueindex(1));
		lua_insert(L, 1);
		lua_call(L, lua_gettop(L) - 1, LUA_MULTRET);
		return lua_gettop(L);
	}

	void open() {
		lua = lua_newstate(allocate, this);
		if (lua == nullptr) throw Error("there is not enough memory for scripts");
		lua_callbacks(lua)->userdata = this;
		lua_callbacks(lua)->interrupt = interrupt;
		static constexpr struct { const char* name; lua_CFunction open; } LIBRARIES[] = {
			{"", luaopen_base}, {LUA_TABLIBNAME, luaopen_table}, {LUA_STRLIBNAME, luaopen_string}, {LUA_MATHLIBNAME, luaopen_math},
			{LUA_BITLIBNAME, luaopen_bit32}, {LUA_UTF8LIBNAME, luaopen_utf8}};
		for (const auto& library : LIBRARIES) {
			lua_pushcfunction(lua, library.open, nullptr);
			lua_pushstring(lua, library.name);
			lua_call(lua, 1, 0);
		}
		for (const char* name : {"collectgarbage", "gcinfo", "getfenv", "setfenv", "newproxy"}) {
			lua_pushnil(lua);
			lua_setglobal(lua, name);
		}
		lua_getglobal(lua, "string");
		for (const char* name : {"find", "split"}) {
			lua_getfield(lua, -1, name);
			lua_pushcclosure(lua, searchText, name, 1);
			lua_setfield(lua, -2, name);
		}
		lua_pop(lua, 1);

		lua_newtable(lua);
		const std::pair<const char*, lua_CFunction> events[] = {
			{"__index", getField}, {"__newindex", setField}, {"__namecall", callMethod}, {"__eq", areEqual}, {"__tostring", describe}};
		for (const auto& [name, function] : events) {
			lua_pushcfunction(lua, function, name);
			lua_setfield(lua, -2, name);
		}
		lua_pushliteral(lua, "locked");
		lua_setfield(lua, -2, "__metatable");
		lua_setreadonly(lua, -1, true);
		lua_setuserdatametatable(lua, OBJECT_TAG);

		lua_pushcfunction(lua, require, "require");
		lua_setglobal(lua, "require");
	}

	/** Runs a script, if it did not run yet. Errors are those of Luau. */
	static File& run(lua_State* L, const std::string& name) {
		State& state = of(L);
		auto found = state.files.find(name);
		if (found != state.files.end()) {
			if (!found->second.finished) luaL_error(L, "the scripts need each other in a circle: \"%s\"", name.c_str());
			return found->second;
		}
		if (state.files.size() >= state.limits.files) luaL_error(L, "there are too many scripts");
		const std::string source = guard(L, [&] { return state.loader(name); });
		File& file = state.files[name];

		luaL_checkstack(L, 4, "scripts");
		lua_State* thread = lua_newthread(L);
		file.thread = lua_ref(L, -1);
		lua_pop(L, 1);
		luaL_sandboxthread(thread);
		lua_CompileOptions options {};
		options.optimizationLevel = 1;
		options.debugLevel = 1;
		size_t size = 0;
		const std::unique_ptr<char, void (*)(void*)> code(luau_compile(source.data(), source.size(), &options, &size), std::free);
		if (code == nullptr) luaL_error(L, "there is not enough memory");
		const int failed = luau_load(thread, ("=scripts/" + name + ".luau").c_str(), code.get(), size, 0);
		lua_xmove(thread, L, 1); // The function, which keeps the globals of its thread, or the message
		if (failed != 0) lua_error(L);
		lua_call(L, 0, 1);
		file.result = lua_isnil(L, -1) ? LUA_NOREF : lua_ref(L, -1);
		lua_pop(L, 1);
		file.finished = true;
		return file;
	}

	static int require(lua_State* L) {
		const std::string name = luaL_checkstring(L, 1);
		const int result = run(L, name).result;
		if (result == LUA_NOREF) luaL_error(L, "\"%s\" returns nothing", name.c_str());
		lua_getref(L, result);
		return 1;
	}

	/** Runs something that may fail, with the limit of time. */
	template<class F> void protect(F action) {
		if (!sealed) {
			sealed = true;
			luaL_sandbox(lua);
		}
		if (depth == 0) {
			start = Clock::now();
			workStart = workingTime();
			expired = false;
		}
		const int top = lua_gettop(lua);
		depth++;
		const int status = lua_cpcall(lua, [](lua_State* L) -> int {
			(*static_cast<F*>(lua_tolightuserdata(L, 1)))(L);
			return 0;
		}, &action);
		depth--;
		std::string message;
		if (status != LUA_OK) {
			const char* text = status == LUA_ERRMEM ? "the scripts need too much memory" : lua_type(lua, -1) == LUA_TSTRING ? lua_tostring(lua, -1) : nullptr;
			message = text == nullptr ? "unknown error" : text;
		}
		lua_settop(lua, top);
		if (depth == 0) used += workingTime() - workStart;
		if (status != LUA_OK) throw Error(message);
	}
};

Environment::Environment(Loader loader, Limits limits) : state(new State) {
	state->loader = std::move(loader);
	state->limits = limits;
	state->open();
}

Environment::~Environment() {
	if (state->lua != nullptr) lua_close(state->lua);
}

void Environment::addFunction(const std::string& library, const std::string& name, Function function) {
	lua_State* L = state->lua;
	state->functions.push_back(std::make_unique<Function>(std::move(function)));
	if (!library.empty()) {
		lua_getglobal(L, library.c_str());
		if (lua_isnil(L, -1)) {
			lua_pop(L, 1);
			lua_newtable(L);
			lua_pushvalue(L, -1);
			lua_setglobal(L, library.c_str());
		}
	}
	lua_pushlightuserdata(L, state->functions.back().get());
	lua_pushcclosure(L, State::callFunction<false>, "function", 1);
	if (library.empty()) {
		lua_setglobal(L, name.c_str());
	} else {
		lua_setfield(L, -2, name.c_str());
		lua_pop(L, 1);
	}
}

int Environment::addType(ObjectType type) {
	state->types.push_back(std::move(type));
	return static_cast<int>(state->types.size()) - 1;
}

void Environment::load(const std::string& name) {
	state->protect([&](lua_State* L) { State::run(L, name); });
}

void Environment::startTick() {
	state->ticking = true;
	state->used = {};
}

Value Environment::call(const std::string& name, const std::string& function, const std::vector<Value>& arguments) {
	Value result;
	state->protect([&](lua_State* L) {
		lua_getref(L, State::run(L, name).thread);
		lua_State* thread = lua_tothread(L, -1);
		lua_rawgetfield(thread, LUA_GLOBALSINDEX, function.c_str());
		lua_xmove(thread, L, 1);
		if (!lua_isfunction(L, -1)) return;
		luaL_checkstack(L, static_cast<int>(arguments.size()) + 1, "arguments");
		for (const Value& argument : arguments) State::push(L, argument);
		lua_call(L, static_cast<int>(arguments.size()), 1);
		result = State::read(L, -1);
	});
	return result;
}

bool Environment::has(const std::string& name, const std::string& function) {
	bool found = false;
	state->protect([&](lua_State* L) {
		lua_getref(L, State::run(L, name).thread);
		lua_State* thread = lua_tothread(L, -1);
		lua_rawgetfield(thread, LUA_GLOBALSINDEX, function.c_str());
		found = lua_isfunction(thread, -1);
		lua_pop(thread, 1);
	});
	return found;
}

} // namespace script

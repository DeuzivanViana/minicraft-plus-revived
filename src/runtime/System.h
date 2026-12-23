#pragma once

#include "runtime/Collections.h"
#include "runtime/Numbers.h"

#include <atomic>
#include <typeinfo>

namespace runtime {

class StringBuilder : public Object {
	Array<char16_t> chars;
	int count = 0;

	void grow(int capacity);

public:
	StringBuilder() : chars(16) {}
	explicit StringBuilder(int capacity) : chars(capacity) {}
	explicit StringBuilder(const String& text) : StringBuilder() { append(text); }
	StringBuilder* append(const String& text);
	template<class T> StringBuilder* append(const T& value) { return append(str(value)); }
	StringBuilder* insert(int index, const String& text);
	StringBuilder* insert(int index, char16_t c) { return insert(index, str(c)); }
	StringBuilder* deleteCharAt(int index);
	int length() { return count; }
	char16_t charAt(int index) { return chars[index]; }
	void setCharAt(int index, char16_t c) { chars[index] = c; }
	String substring(int begin, int end) { return toString().substring(begin, end); }
	String toString() override { return String::copyOf(chars.data(), count); }
};

class PrintStream : public Object {
	void* file;

public:
	explicit PrintStream(void* file) : file(file) {}
	void println(const String& text);
	template<class T> void println(const T& value) { println(str(value)); }
};

class System {
public:
	static PrintStream* const out;
	static PrintStream* const err;

	static int64_t currentTimeMillis();
	static int64_t nanoTime();
	[[noreturn]] static void exit(int code);
	static String lineSeparator() { return u"\n"_s; }
	static String getProperty(const String& name);
	static String getenv(const String& name);
	template<class T> static void arraycopy(const Array<T>& from, int fromIndex, const Array<T>& to, int toIndex, int length) {
		if (from == to && fromIndex < toIndex)
			for (int i = length - 1; i >= 0; i--) to[toIndex + i] = from[fromIndex + i];
		else
			for (int i = 0; i < length; i++) to[toIndex + i] = from[fromIndex + i];
	}
};

/** The base of the enumerations. The constants are compared by pointer. */
class Enum : public Object {
	String constantName;
	int constantOrdinal;

public:
	Enum(String name, int ordinal) : constantName(name), constantOrdinal(ordinal) {}
	String name() { return constantName; }
	int ordinal() { return constantOrdinal; }
	String toString() override { return constantName; }
};

template<class T> T* enumValueOf(const Array<T*>& values, const String& name) {
	for (T* value : values)
		if (value->name().equals(name)) return value;
	throw new IllegalArgumentException(u"No enum constant "_s + name);
}

/** Describes a class of the game. It is used by the save files, which store class names. */
class Class : public Object {
	String name;
	Class* superclass = nullptr;
	Object* (*create)() = nullptr;
	Object* (*createWithInt)(int) = nullptr;

	static Class* find(const std::type_info& type);

public:
	static void* operator new(std::size_t size) { return allocatePermanent(size); }

	template<class T, class Super> static void add(const String& name, Object* (*create)(), Object* (*createWithInt)(int)) {
		Class* type = of<T>();
		type->name = name;
		if constexpr (!std::is_void_v<Super>) type->superclass = of<Super>();
		type->create = create;
		type->createWithInt = createWithInt;
	}
	template<class T> static Class* of() { return find(typeid(T)); }
	static Class* of(Object* object) { return find(typeid(*object)); }
	static Class* forName(const String& name);

	String getName() { return name; }
	String getCanonicalName() { return name.replace(u'$', u'.'); }
	String getSimpleName();
	bool isAssignableFrom(Class* other);
	Object* newInstance();
	Object* newInstance(int argument);
	String toString() override { return u"class "_s + name; }
};

class AtomicBoolean : public Object {
	std::atomic<bool> value;

public:
	explicit AtomicBoolean(bool value) : value(value) {}
	bool get() { return value; }
	void set(bool newValue) { value = newValue; }
};

class Thread : public Object {
	Runnable* target = nullptr;
	String name = u"Thread"_s;

public:
	Thread() = default;
	explicit Thread(Runnable* target) : target(target) {}
	Thread(Runnable* target, String name) : target(target), name(name) {}
	explicit Thread(String name) : name(name) {}
	virtual void run() {
		if (target) target->run();
	}
	void start();
	String getName() { return name; }
	static void sleep(int64_t milliseconds, int nanoseconds = 0);
};

/** Runs each task on its own thread. */
class ExecutorService : public Object {
public:
	void submit(Runnable* task) { (new Thread(task))->start(); }
};
class Executors {
public:
	static ExecutorService* newCachedThreadPool() { return new ExecutorService(); }
};

/** Holds the lock that is shared by all the synchronized sections of the game. */
class SynchronizedLock {
public:
	SynchronizedLock();
	~SynchronizedLock();
	SynchronizedLock(const SynchronizedLock&) = delete;
};

class Objects {
public:
	template<class T> static T requireNonNull(T value) {
		if (value == nullptr) throwNullPointer();
		return value;
	}
	template<class T> static T requireNonNull(T value, const String&) { return requireNonNull(value); }
	template<class... T> static int hash(const T&... values) {
		int result = 1;
		((result = 31 * result + hashOf(values)), ...);
		return result;
	}
};

class Locale : public Object {
	String tag;

public:
	static Locale* const US;
	static Locale* const ENGLISH;
	static Locale* const ROOT;

	explicit Locale(String tag) : tag(tag) {}
	static Locale* forLanguageTag(const String& tag);
	String toLanguageTag() { return tag.isEmpty() ? u"und"_s : tag; }
	bool equals(Object* other) override;
	int hashCode() override;
	String toString() override { return tag.replace(u'-', u'_'); }
};

class Matcher : public Object {
	Array<String> groups;

public:
	explicit Matcher(Array<String> groups) : groups(groups) {}
	bool matches() { return groups != nullptr; }
	String group(int index) { return groups[index]; }
};

class Pattern : public Object {
	String regex;

public:
	static constexpr int CASE_INSENSITIVE = 2;
	static constexpr int COMMENTS = 4;
	static constexpr int UNICODE_CASE = 64;

	explicit Pattern(String regex) : regex(regex) {}
	static Pattern* compile(const String& regex, int flags = 0);
	static bool matches(const String& regex, const String& text) { return text.matches(regex); }
	virtual Matcher* matcher(const String& text) = 0;
};

class Month : public Object {
	int value;

public:
	explicit Month(int value) : value(value) {}
	static Month* const DECEMBER;
	bool equals(Object* other) override;
};

class LocalDateTime : public Object {
	int year = 0, month = 0, day = 0, hour = 0, minute = 0, second = 0, nano = 0;

public:
	static LocalDateTime* now();
	static LocalDateTime* parse(const String& text);
	int getDayOfMonth() { return day; }
	Month* getMonth() { return month == 12 ? Month::DECEMBER : new Month(month); }
	String toString() override;
	friend class DateTimeFormatter;
};

class DateTimeFormatter : public Object {
	String pattern;

public:
	static DateTimeFormatter* ofPattern(const String& pattern);
	String format(LocalDateTime* time);
};

} // namespace runtime

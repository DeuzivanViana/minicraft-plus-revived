#pragma once

#include "runtime/Exceptions.h"
#include "runtime/Box.h"

namespace runtime {

/** Writes messages to the console and to the log files, labeled by a tag. */
class TaggedLogger : public Object {
	String tag;

public:
	enum Level { TRACE, DEBUG, INFO, WARN, ERROR };

	explicit TaggedLogger(String tag) : tag(tag) {}

#define LOG_METHOD(method, level) \
	void method(Object* message) { write(level, nullptr, str(message)); } \
	void method(Throwable* error) { write(level, error, nullptr); } \
	void method(const String& message, const Array<Object*>& arguments) { write(level, nullptr, fill(message, arguments)); } \
	void method(Throwable* error, const String& message, const Array<Object*>& arguments = nullptr) { write(level, error, fill(message, arguments)); }

	LOG_METHOD(trace, TRACE)
	LOG_METHOD(debug, DEBUG)
	LOG_METHOD(info, INFO)
	LOG_METHOD(warn, WARN)
	LOG_METHOD(error, ERROR)
#undef LOG_METHOD

private:
	void write(Level level, Throwable* error, const String& message);
	/** Replaces each `{}` by the text of an argument. */
	static String fill(const String& pattern, const Array<Object*>& arguments);
};

/** Receives every message that is logged, on the thread that logs it. */
class LogListener : public Interface {
public:
	virtual void logged(TaggedLogger::Level level, const String& tag, const String& message) = 0;
};

class Logger {
public:
	static void setListener(LogListener* listener);
	static TaggedLogger* tag(const String& tag) { return new TaggedLogger(tag); }
	static TaggedLogger* tags(const Array<String>&) { return new TaggedLogger(nullptr); }
};

/** The options of the loggers. */
struct LogSettings {
	bool showTime = false, showThread = false, showTrace = false, fullFile = false;

	/** Applies the options and starts to write the log files into the given folder. */
	static void apply(const LogSettings& settings, const String& gameDirectory);
};

} // namespace runtime

#include "runtime/Runtime.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <mutex>
#include <thread>
#include <typeindex>
#include <unordered_map>

namespace runtime {

// Exceptions

/** Exceptions in flight are not visible to the memory manager, so the most recent ones are kept here. */
static void keepAlive(Throwable* error) {
	static Throwable* recent[64];
	static std::atomic<unsigned> index { 0 };
	recent[index++ % 64] = error;
}

Throwable::Throwable() { keepAlive(this); }
Throwable::Throwable(String message) : message(message) { keepAlive(this); }
Throwable::Throwable(Throwable* cause) : message(cause ? cause->toString() : nullptr), cause(cause) { keepAlive(this); }
Throwable::Throwable(String message, Throwable* cause) : message(message), cause(cause) { keepAlive(this); }
String Throwable::toString() {
	String name = Class::of(this)->getName();
	return message == nullptr ? name : name + u": "_s + message;
}
void Throwable::printStackTrace() {
	System::err->println(toString());
	for (Throwable* error = cause; error; error = error->cause) System::err->println(u"Caused by: "_s + error->toString());
}

void throwIndexOutOfBounds(int index, int length) { throw new IndexOutOfBoundsException(u"Index "_s + index + u" out of bounds for length "_s + length); }
void throwNullPointer() { throw new NullPointerException(); }
void throwClassCast(Object* object, const char* type) {
	throw new ClassCastException(Class::of(object)->getName() + u" cannot be cast to "_s + String::fromUtf8(std::string(type)));
}

// Numbers

static std::atomic<int64_t> seedUniquifier { 8682522807148012LL };

Random::Random() { setSeed((seedUniquifier = seedUniquifier * 1181783497276652981LL) ^ System::nanoTime()); }
void Random::setSeed(int64_t newSeed) {
	seed = (newSeed ^ 0x5DEECE66DLL) & ((1LL << 48) - 1);
	hasPendingGaussian = false;
}
int Random::next(int bits) {
	seed = static_cast<int64_t>((static_cast<uint64_t>(seed) * 0x5DEECE66DULL + 0xBULL) & ((1ULL << 48) - 1));
	return static_cast<int>(seed >> (48 - bits));
}
int Random::nextInt(int bound) {
	if (bound <= 0) throw new IllegalArgumentException(u"bound must be positive"_s);
	int bits = next(31);
	int limit = bound - 1;
	if ((bound & limit) == 0) return static_cast<int>((static_cast<int64_t>(bound) * bits) >> 31);
	int value;
	while (static_cast<int>(static_cast<unsigned>(bits) - static_cast<unsigned>(value = bits % bound) + static_cast<unsigned>(limit)) < 0) bits = next(31);
	return value;
}
int64_t Random::nextLong() {
	int64_t high = next(32);
	return static_cast<int64_t>((static_cast<uint64_t>(high) << 32) + static_cast<uint64_t>(static_cast<int64_t>(next(32))));
}
double Random::nextDouble() {
	int64_t high = next(26);
	return static_cast<double>((high << 27) + next(27)) * 0x1.0p-53;
}
double Random::nextGaussian() {
	if (hasPendingGaussian) {
		hasPendingGaussian = false;
		return pendingGaussian;
	}
	double x, y, square;
	do {
		x = 2 * nextDouble() - 1;
		y = 2 * nextDouble() - 1;
		square = x * x + y * y;
	} while (square >= 1 || square == 0);
	double factor = std::sqrt(-2 * std::log(square) / square);
	pendingGaussian = y * factor;
	hasPendingGaussian = true;
	return x * factor;
}
double Math::random() {
	static Random* random = new Random();
	SynchronizedLock lock;
	return random->nextDouble();
}

// System

static PrintStream* createStream(FILE* file) { return new (allocatePermanent(sizeof(PrintStream))) PrintStream(file); }
PrintStream* const System::out = createStream(stdout);
PrintStream* const System::err = createStream(stderr);

void PrintStream::println(const String& text) {
	std::string line = str(text).toUtf8() + "\n";
	std::fwrite(line.data(), 1, line.size(), static_cast<FILE*>(file));
	std::fflush(static_cast<FILE*>(file));
}

int64_t System::currentTimeMillis() {
	return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
}
int64_t System::nanoTime() {
	return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
void System::exit(int code) {
	std::fflush(nullptr);
	std::_Exit(code);
}
String System::getenv(const String& name) {
	const char* value = std::getenv(name.toUtf8().c_str());
	return value ? String::fromUtf8(std::string(value)) : String();
}
String System::getProperty(const String& name) {
	if (name.equals(u"os.name"_s)) {
#if defined(_WIN32)
		return u"Windows"_s;
#elif defined(__APPLE__)
		return u"Mac OS X"_s;
#else
		return u"Linux"_s;
#endif
	}
	if (name.equals(u"user.home"_s)) {
#ifdef _WIN32
		return getenv(u"USERPROFILE"_s);
#else
		return getenv(u"HOME"_s);
#endif
	}
	return nullptr;
}

// Classes

using ClassMap = std::unordered_map<std::type_index, Class*>;
static ClassMap& classes() {
	static ClassMap map;
	return map;
}
static std::recursive_mutex& classMutex() {
	static std::recursive_mutex mutex;
	return mutex;
}

Class* Class::find(const std::type_info& type) {
	std::lock_guard<std::recursive_mutex> lock(classMutex());
	Class*& result = classes()[type];
	if (!result) {
		result = new Class();
		// Classes outside of the registry are named after the C++ type, such as "N7runtime11IOExceptionE".
		std::string name = type.name();
		std::string last;
		for (std::size_t i = 0; i < name.size();) {
			if (!std::isdigit(static_cast<unsigned char>(name[i]))) {
				i++;
				continue;
			}
			std::size_t length = 0;
			while (i < name.size() && std::isdigit(static_cast<unsigned char>(name[i]))) length = length * 10 + static_cast<std::size_t>(name[i++] - '0');
			last = name.substr(i, length);
			i += length;
		}
		result->name = String::fromUtf8(last.empty() ? name : last);
	}
	return result;
}
Class* Class::forName(const String& name) {
	std::lock_guard<std::recursive_mutex> lock(classMutex());
	for (auto& entry : classes())
		if (entry.second->name.equals(name)) return entry.second;
	throw new ClassNotFoundException(name);
}
String Class::getSimpleName() {
	int dollar = name.lastIndexOf(u'$'), dot = name.lastIndexOf(u'.');
	return name.substring(Math::max(dollar, dot) + 1);
}
bool Class::isAssignableFrom(Class* other) {
	for (; other; other = other->superclass)
		if (other == this) return true;
	return false;
}
Object* Class::newInstance() {
	if (!create) throw new RuntimeException(name + u" can not be created without arguments"_s);
	return create();
}
Object* Class::newInstance(int argument) {
	if (!createWithInt) throw new RuntimeException(name + u" can not be created from a number"_s);
	return createWithInt(argument);
}

// Threads

static std::recursive_mutex& gameMutex() {
	static std::recursive_mutex mutex;
	return mutex;
}
SynchronizedLock::SynchronizedLock() { gameMutex().lock(); }
SynchronizedLock::~SynchronizedLock() { gameMutex().unlock(); }

void Thread::start() {
	// The object is reachable from this holder until the new thread sees it.
	auto** holder = static_cast<Thread**>(allocatePermanent(sizeof(Thread*)));
	*holder = this;
	std::thread([holder] {
		ThreadRegistration registration;
		Thread* thread = *holder;
		try {
			thread->run();
		} catch (Throwable* error) {
			System::err->println(u"Exception in thread \""_s + thread->name + u"\""_s);
			error->printStackTrace();
		}
		*holder = nullptr;
	}).detach();
}
void Thread::sleep(int64_t milliseconds, int nanoseconds) {
	std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds) + std::chrono::nanoseconds(nanoseconds));
}

// Locales

static Locale* createLocale(const String& tag) { return new (allocatePermanent(sizeof(Locale))) Locale(tag); }
Locale* const Locale::US = createLocale(u"en-US"_s);
Locale* const Locale::ENGLISH = createLocale(u"en"_s);
Locale* const Locale::ROOT = createLocale(u""_s);

Locale* Locale::forLanguageTag(const String& tag) {
	Array<String> parts = tag.split(u"-"_s);
	String result = parts[0].toLowerCase();
	for (int i = 1; i < parts.length; i++) result += u"-"_s + parts[i].toUpperCase();
	return new Locale(result);
}
bool Locale::equals(Object* other) {
	auto* locale = dynamic_cast<Locale*>(other);
	return locale && locale->tag.equals(tag);
}
int Locale::hashCode() {
	// Keeps the order of the languages in the menus.
	int separator = tag.indexOf(u'-');
	String language = separator < 0 ? tag : tag.substring(0, separator);
	String region = separator < 0 ? u""_s : tag.substring(separator + 1);
	return ((language.hashCode() * 31) * 31 + region.hashCode()) * 31;
}

// Time

static Month december(12);
Month* const Month::DECEMBER = &december;
bool Month::equals(Object* other) {
	auto* month = dynamic_cast<Month*>(other);
	return month && month->value == value;
}

LocalDateTime* LocalDateTime::now() {
	auto time = std::chrono::system_clock::now().time_since_epoch();
	std::time_t seconds = std::chrono::duration_cast<std::chrono::seconds>(time).count();
	std::tm parts {};
#ifdef _WIN32
	localtime_s(&parts, &seconds);
#else
	localtime_r(&seconds, &parts);
#endif
	auto* result = new LocalDateTime();
	result->year = parts.tm_year + 1900;
	result->month = parts.tm_mon + 1;
	result->day = parts.tm_mday;
	result->hour = parts.tm_hour;
	result->minute = parts.tm_min;
	result->second = parts.tm_sec;
	result->nano = static_cast<int>(std::chrono::duration_cast<std::chrono::nanoseconds>(time).count() % 1000000000);
	return result;
}
LocalDateTime* LocalDateTime::parse(const String& text) {
	auto* result = new LocalDateTime();
	std::string ascii = text.toUtf8();
	int length = 0;
	int fields = std::sscanf(ascii.c_str(), "%4d-%2d-%2dT%2d:%2d%n", &result->year, &result->month, &result->day, &result->hour, &result->minute, &length);
	if (fields < 5) throw new IllegalArgumentException(u"Text '"_s + text + u"' could not be parsed"_s);
	std::sscanf(ascii.c_str() + length, ":%2d", &result->second);
	std::size_t dot = ascii.find('.');
	if (dot != std::string::npos) {
		std::string fraction = (ascii.substr(dot + 1) + "000000000").substr(0, 9);
		result->nano = std::atoi(fraction.c_str());
	}
	return result;
}
static String pad(int value, int width) { return String::format(u"%0"_s + width + u"d"_s, { box(value) }); }
String LocalDateTime::toString() {
	String text = pad(year, 4) + u"-"_s + pad(month, 2) + u"-"_s + pad(day, 2) + u"T"_s + pad(hour, 2) + u":"_s + pad(minute, 2);
	if (second == 0 && nano == 0) return text;
	text += u":"_s + pad(second, 2);
	if (nano == 0) return text;
	if (nano % 1000000 == 0) return text + u"."_s + pad(nano / 1000000, 3);
	if (nano % 1000 == 0) return text + u"."_s + pad(nano / 1000, 6);
	return text + u"."_s + pad(nano, 9);
}

DateTimeFormatter* DateTimeFormatter::ofPattern(const String& pattern) {
	auto* formatter = new DateTimeFormatter();
	formatter->pattern = pattern;
	return formatter;
}
String DateTimeFormatter::format(LocalDateTime* time) {
	String text = u""_s;
	for (int i = 0; i < pattern.length();) {
		char16_t letter = pattern.charAt(i);
		int width = 0;
		while (i < pattern.length() && pattern.charAt(i) == letter) {
			width++;
			i++;
		}
		switch (letter) {
			case u'y': text += pad(time->year, width); break;
			case u'M': text += pad(time->month, width); break;
			case u'd': text += pad(time->day, width); break;
			case u'H': text += pad(time->hour, width); break;
			case u'm': text += pad(time->minute, width); break;
			case u's': text += pad(time->second, width); break;
			case u'S': text += pad(time->nano, 9).substring(0, width); break;
			default:
				for (int k = 0; k < width; k++) text += letter;
		}
	}
	return text;
}

// Logging

static LogSettings settings;
static FILE* logFile = nullptr;
static FILE* unlocalizedFile = nullptr;

void LogSettings::apply(const LogSettings& newSettings, const String& gameDirectory) {
	settings = newSettings;
	File* folder = new File(gameDirectory, u"logs"_s);
	folder->mkdirs();
	logFile = std::fopen((folder->getPath() + u"/log.txt"_s).toUtf8().c_str(), "wb");
	unlocalizedFile = std::fopen((folder->getPath() + u"/unlocalized.txt"_s).toUtf8().c_str(), "wb");
}

String TaggedLogger::fill(const String& pattern, const Array<Object*>& arguments) {
	if (arguments == nullptr) return pattern;
	auto* text = new StringBuilder();
	int next = 0;
	for (int i = 0; i < pattern.length(); i++) {
		if (pattern.charAt(i) == u'{' && i + 1 < pattern.length() && pattern.charAt(i + 1) == u'}' && next < arguments.length) {
			text->append(str(arguments[next++]));
			i++;
		} else text->append(str(pattern.charAt(i)));
	}
	return text->toString();
}

static LogListener* logListener = nullptr;

void Logger::setListener(LogListener* listener) {
	logListener = listener;
}

void TaggedLogger::write(Level level, Throwable* error, const String& message) {
	static const String NAMES[] = { u"TRACE"_s, u"DEBUG"_s, u"INFO"_s, u"WARN"_s, u"ERROR"_s };
	String content = message == nullptr ? u""_s : message;
	for (Throwable* e = error; e; e = e->getCause()) {
		if (e != error) content += u"\nCaused by: "_s;
		else if (!content.isEmpty()) content += u": "_s;
		content += e->toString();
	}
	String line = u"["_s + (tag == nullptr ? u""_s : tag) + u"] "_s + NAMES[level] + u": "_s + content;
	auto print = [](FILE* file, const String& text) {
		if (!file) return;
		std::string bytes = text.toUtf8() + "\n";
		std::fwrite(bytes.data(), 1, bytes.size(), file);
		std::fflush(file);
	};
	auto time = [](const String& pattern) { return DateTimeFormatter::ofPattern(pattern)->format(LocalDateTime::now()) + u" "_s; };
	if (level != TRACE || settings.showTrace) print(level >= WARN ? stderr : stdout, (settings.showTime ? time(u"HH:mm:ss.SSS"_s) : u""_s) + line);
	print(logFile, time(settings.fullFile ? u"yyyy-MM-dd HH:mm:ss.SSSSSSSSS"_s : u"HH:mm:ss.SSS"_s) + line);
	if (tag != nullptr && tag.equals(u"LOC"_s)) print(unlocalizedFile, content);
	if (logListener) logListener->logged(level, tag == nullptr ? u""_s : tag, content);
}

} // namespace runtime

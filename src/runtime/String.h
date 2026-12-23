#pragma once

#include "runtime/Array.h"
#include "runtime/Object.h"

#include <string>
#include <type_traits>

namespace runtime {

class Locale;
class IntStream;
template<class T> class Comparator;

/**
 * An immutable UTF-16 string. It is a small value that can also be null.
 */
class String {
	const char16_t* text = nullptr;
	int size = 0;

public:
	static Comparator<String>* const CASE_INSENSITIVE_ORDER;

	constexpr String() = default;
	constexpr String(std::nullptr_t) {}
	constexpr String(const char16_t* text, int length) : text(text), size(length) {}
	explicit String(Array<char16_t> chars);
	/** Decodes a UTF-8 string. */
	static String fromUtf8(const char* text, std::size_t length);
	static String fromUtf8(const std::string& text) { return fromUtf8(text.data(), text.size()); }
	static String copyOf(const char16_t* chars, int length);

	std::string toUtf8() const;
	const char16_t* data() const { return text; }
	bool isNull() const { return text == nullptr; }

	int length() const { return size; }
	bool isEmpty() const { return size == 0; }
	char16_t charAt(int index) const;
	bool equals(const String& other) const;
	bool equalsIgnoreCase(const String& other) const;
	int hashCode() const;
	int compareTo(const String& other) const;
	int compareToIgnoreCase(const String& other) const;
	String toString() const { return *this; }

	String substring(int begin) const { return substring(begin, size); }
	String substring(int begin, int end) const;
	int indexOf(const String& text) const { return indexOf(text, 0); }
	int indexOf(const String& text, int from) const;
	int indexOf(int c) const;
	int lastIndexOf(const String& text) const;
	int lastIndexOf(int c) const;
	bool contains(const String& text) const { return indexOf(text) >= 0; }
	bool startsWith(const String& prefix) const;
	bool endsWith(const String& suffix) const;

	String trim() const;
	String toLowerCase() const;
	String toUpperCase() const;
	String toLowerCase(Locale*) const { return toLowerCase(); }
	String toUpperCase(Locale*) const { return toUpperCase(); }
	String replace(char16_t from, char16_t to) const;
	String replace(const String& from, const String& to) const;
	/** Regular expression methods. */
	bool matches(const String& regex) const;
	String replaceAll(const String& regex, const String& replacement) const;
	Array<String> split(const String& regex, int limit = 0) const;
	Array<char16_t> toCharArray() const;
	IntStream* chars() const;

	template<class T> static String valueOf(const T& value);
	static String join(const String& separator, const Array<String>& parts);
	template<class C> static String join(const String& separator, C* parts);
	static String format(const String& pattern, const Array<Object*>& arguments);
	static String format(Locale*, const String& pattern, const Array<Object*>& arguments) { return format(pattern, arguments); }

	bool operator==(const String& other) const { return isNull() || other.isNull() ? isNull() == other.isNull() : equals(other); }
	bool operator==(std::nullptr_t) const { return isNull(); }
	template<class T> String& operator+=(const T& value);
};

constexpr String operator""_s(const char16_t* chars, std::size_t length) { return String(chars, static_cast<int>(length)); }

String concat(const String& a, const String& b);

/** Conversions to text, which follow the formats that the save files use. */
String str(int value);
String str(int64_t value);
String str(float value);
String str(double value);
String str(Object* object);
inline String str(bool value) { return value ? u"true"_s : u"false"_s; }
inline String str(int16_t value) { return str(static_cast<int>(value)); }
inline String str(int8_t value) { return str(static_cast<int>(value)); }
inline String str(char16_t value) { return String::copyOf(&value, 1); }
inline String str(const String& value) { return value.isNull() ? u"null"_s : value; }
template<class T> requires requires(const T& t) { typename T::Primitive; } String str(const T& box) { return box.toString(); }
template<class T> String str(T* object) { return str(toObject(object)); }
template<class T> String str(const Array<T>& array);

inline String operator+(const String& a, const String& b) { return concat(str(a), str(b)); }
template<class T> requires(!std::is_same_v<T, String>) String operator+(const String& a, const T& b) { return concat(str(a), str(b)); }
template<class T> requires(!std::is_same_v<T, String>) String operator+(const T& a, const String& b) { return concat(str(a), str(b)); }
template<class T> String& String::operator+=(const T& value) { return *this = *this + value; }
template<class T> String String::valueOf(const T& value) { return str(value); }

/** Returns the index of the text in the list, or -1. It lets a switch statement select by text. */
int indexOfString(const String& text, std::initializer_list<String> labels);

} // namespace runtime

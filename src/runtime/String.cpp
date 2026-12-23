#include "runtime/Runtime.h"

#include <algorithm>
#include <charconv>
#include <cstring>
#include <map>
#include <mutex>
#include <regex>
#include <string_view>

namespace runtime {

using View = std::u16string_view;

static View view(const String& text) {
	if (text.isNull()) throwNullPointer();
	return View(text.data(), text.length());
}
static String make(View text) { return String::copyOf(text.data(), static_cast<int>(text.size())); }
static String makeAscii(std::string_view text) { return String::fromUtf8(text.data(), text.size()); }

// Creation and encoding

String String::copyOf(const char16_t* chars, int length) {
	auto* copy = static_cast<char16_t*>(allocateAtomic(sizeof(char16_t) * static_cast<std::size_t>(length + 1)));
	if (length > 0) std::memcpy(copy, chars, sizeof(char16_t) * static_cast<std::size_t>(length));
	copy[length] = 0;
	return String(copy, length);
}
String::String(Array<char16_t> chars) : String(copyOf(chars.data(), chars.length)) {}

String String::fromUtf8(const char* text, std::size_t length) {
	std::u16string result;
	result.reserve(length);
	for (std::size_t i = 0; i < length;) {
		unsigned char lead = static_cast<unsigned char>(text[i++]);
		int extra = lead < 0x80 ? 0 : (lead >> 5) == 6 ? 1 : (lead >> 4) == 14 ? 2 : (lead >> 3) == 30 ? 3 : -1;
		if (extra < 0 || i + static_cast<std::size_t>(extra) > length) {
			result += u'\uFFFD';
			continue;
		}
		uint32_t code = extra == 0 ? lead : lead & (0x3Fu >> extra);
		bool valid = true;
		for (int k = 0; k < extra; k++) {
			unsigned char next = static_cast<unsigned char>(text[i + static_cast<std::size_t>(k)]);
			if ((next & 0xC0) != 0x80) valid = false;
			code = code << 6 | (next & 0x3F);
		}
		if (!valid) {
			result += u'\uFFFD';
			continue;
		}
		i += static_cast<std::size_t>(extra);
		if (code >= 0x10000) {
			code -= 0x10000;
			result += static_cast<char16_t>(0xD800 + (code >> 10));
			result += static_cast<char16_t>(0xDC00 + (code & 0x3FF));
		} else result += static_cast<char16_t>(code);
	}
	return make(result);
}

std::string String::toUtf8() const {
	std::string result;
	result.reserve(static_cast<std::size_t>(size));
	for (int i = 0; i < size; i++) {
		uint32_t code = text[i];
		if (code >= 0xD800 && code < 0xDC00 && i + 1 < size && text[i + 1] >= 0xDC00 && text[i + 1] < 0xE000)
			code = 0x10000 + ((code - 0xD800) << 10) + (text[++i] - 0xDC00u);
		if (code < 0x80) result += static_cast<char>(code);
		else if (code < 0x800) {
			result += static_cast<char>(0xC0 | code >> 6);
			result += static_cast<char>(0x80 | (code & 0x3F));
		} else if (code < 0x10000) {
			result += static_cast<char>(0xE0 | code >> 12);
			result += static_cast<char>(0x80 | (code >> 6 & 0x3F));
			result += static_cast<char>(0x80 | (code & 0x3F));
		} else {
			result += static_cast<char>(0xF0 | code >> 18);
			result += static_cast<char>(0x80 | (code >> 12 & 0x3F));
			result += static_cast<char>(0x80 | (code >> 6 & 0x3F));
			result += static_cast<char>(0x80 | (code & 0x3F));
		}
	}
	return result;
}

// Characters

static char16_t lower(char16_t c) {
	if (c < 0x80) return c >= u'A' && c <= u'Z' ? static_cast<char16_t>(c + 32) : c;
	if ((c >= 0xC0 && c <= 0xDE && c != 0xD7) || (c >= 0x391 && c <= 0x3A9) || (c >= 0x410 && c <= 0x42F)) return static_cast<char16_t>(c + 32);
	if (c >= 0x400 && c <= 0x40F) return static_cast<char16_t>(c + 80);
	if (c >= 0x100 && c <= 0x137 && c != 0x130) return static_cast<char16_t>(c | 1);
	return c;
}
static char16_t upper(char16_t c) {
	if (c < 0x80) return c >= u'a' && c <= u'z' ? static_cast<char16_t>(c - 32) : c;
	if ((c >= 0xE0 && c <= 0xFE && c != 0xF7) || (c >= 0x3B1 && c <= 0x3C9 && c != 0x3C2) || (c >= 0x430 && c <= 0x44F)) return static_cast<char16_t>(c - 32);
	if (c >= 0x450 && c <= 0x45F) return static_cast<char16_t>(c - 80);
	if (c >= 0x100 && c <= 0x137 && c != 0x131) return static_cast<char16_t>(c & ~1);
	return c;
}

bool Character::isWhitespace(int c) { return (c >= 9 && c <= 13) || (c >= 28 && c <= 32) || (c >= 0x2000 && c <= 0x200A && c != 0x2007) || c == 0x3000; }
char16_t Character::toTitleCase(char16_t c) { return upper(c); }
char16_t Character::toUpperCase(char16_t c) { return upper(c); }
char16_t Character::toLowerCase(char16_t c) { return lower(c); }

// Queries

char16_t String::charAt(int index) const {
	if (static_cast<unsigned>(index) >= static_cast<unsigned>(size)) throwIndexOutOfBounds(index, size);
	return text[index];
}
bool String::equals(const String& other) const { return !other.isNull() && view(*this) == View(other.text, static_cast<std::size_t>(other.size)); }
bool String::equalsIgnoreCase(const String& other) const { return !other.isNull() && size == other.size && compareToIgnoreCase(other) == 0; }
int String::hashCode() const {
	if (isNull()) throwNullPointer();
	unsigned hash = 0;
	for (int i = 0; i < size; i++) hash = hash * 31 + text[i];
	return static_cast<int>(hash);
}
int String::compareTo(const String& other) const {
	for (int i = 0; i < size && i < other.size; i++)
		if (text[i] != other.text[i]) return text[i] - other.text[i];
	return size - other.size;
}
int String::compareToIgnoreCase(const String& other) const {
	if (isNull() || other.isNull()) throwNullPointer();
	for (int i = 0; i < size && i < other.size; i++) {
		char16_t a = lower(upper(text[i])), b = lower(upper(other.text[i]));
		if (a != b) return a - b;
	}
	return size - other.size;
}
String String::substring(int begin, int end) const {
	if (isNull()) throwNullPointer();
	if (begin < 0 || begin > end || end > size) throwIndexOutOfBounds(begin < 0 || begin > size ? begin : end, size);
	if (begin == 0 && end == size) return *this;
	return copyOf(text + begin, end - begin);
}
int String::indexOf(const String& text, int from) const {
	std::size_t found = view(*this).find(view(text), static_cast<std::size_t>(from < 0 ? 0 : from));
	return found == View::npos ? -1 : static_cast<int>(found);
}
int String::indexOf(int c) const {
	std::size_t found = view(*this).find(static_cast<char16_t>(c));
	return found == View::npos ? -1 : static_cast<int>(found);
}
int String::lastIndexOf(const String& text) const {
	std::size_t found = view(*this).rfind(view(text));
	return found == View::npos ? -1 : static_cast<int>(found);
}
int String::lastIndexOf(int c) const {
	std::size_t found = view(*this).rfind(static_cast<char16_t>(c));
	return found == View::npos ? -1 : static_cast<int>(found);
}
bool String::startsWith(const String& prefix) const { return view(*this).starts_with(view(prefix)); }
bool String::endsWith(const String& suffix) const { return view(*this).ends_with(view(suffix)); }

int indexOfString(const String& text, std::initializer_list<String> labels) {
	int index = 0;
	for (const String& label : labels) {
		if (text.equals(label)) return index;
		index++;
	}
	return -1;
}

Comparator<String>* const String::CASE_INSENSITIVE_ORDER = [] {
	auto compare = [](String a, String b) { return a.compareToIgnoreCase(b); };
	using Order = Comparator<String>::Lambda<decltype(compare)>;
	return new (allocatePermanent(sizeof(Order))) Order(compare);
}();

IntStream* String::chars() const {
	auto* values = new ArrayList<int>();
	for (int i = 0; i < size; i++) values->add(static_cast<int>(text[i]));
	return new IntStream(values);
}

// Transformations

String String::trim() const {
	if (isNull()) throwNullPointer();
	int begin = 0, end = size;
	while (begin < end && text[begin] <= u' ') begin++;
	while (end > begin && text[end - 1] <= u' ') end--;
	return substring(begin, end);
}
String String::toLowerCase() const {
	std::u16string result(view(*this));
	for (char16_t& c : result) c = lower(c);
	return make(result);
}
String String::toUpperCase() const {
	std::u16string result;
	for (char16_t c : view(*this)) {
		if (c == u'ß') result += u"SS";
		else result += upper(c);
	}
	return make(result);
}
String String::replace(char16_t from, char16_t to) const {
	std::u16string result(view(*this));
	std::replace(result.begin(), result.end(), from, to);
	return make(result);
}
String String::replace(const String& from, const String& to) const {
	View text = view(*this), search = view(from), with = view(to);
	std::u16string result;
	std::size_t position = 0;
	while (true) {
		std::size_t found = text.find(search, position);
		if (found == View::npos) break;
		result += text.substr(position, found - position);
		result += with;
		position = found + search.size();
		if (search.empty()) {
			if (found >= text.size()) return make(result);
			result += text[position++];
		}
	}
	return make(result += text.substr(position));
}
Array<char16_t> String::toCharArray() const {
	Array<char16_t> result(size);
	std::copy(text, text + size, result.data());
	return result;
}
String String::join(const String& separator, const Array<String>& parts) {
	std::u16string result;
	for (int i = 0; i < parts.length; i++) {
		if (i > 0) result += view(separator);
		result += view(str(parts[i]));
	}
	return make(result);
}
String concat(const String& a, const String& b) {
	int length = a.length() + b.length();
	auto* chars = static_cast<char16_t*>(allocateAtomic(sizeof(char16_t) * static_cast<std::size_t>(length + 1)));
	std::copy(a.data(), a.data() + a.length(), chars);
	std::copy(b.data(), b.data() + b.length(), chars + a.length());
	chars[length] = 0;
	return String(chars, length);
}

// Regular expressions

static std::wstring wide(View text) { return std::wstring(text.begin(), text.end()); }

static const std::wregex& compileRegex(const String& regex, int flags = 0) {
	static std::mutex mutex;
	static std::map<std::pair<std::u16string, int>, std::wregex> cache;
	std::lock_guard<std::mutex> lock(mutex);
	std::pair<std::u16string, int> key(view(regex), flags);
	auto found = cache.find(key);
	if (found != cache.end()) return found->second;

	std::wstring pattern;
	View source = view(regex);
	bool insideClass = false;
	for (std::size_t i = 0; i < source.size(); i++) {
		char16_t c = source[i];
		if (c == u'\\' && i + 1 < source.size()) {
			if (source.substr(i, 9) == u"\\p{Print}") {
				pattern += insideClass ? L" -~" : L"[ -~]";
				i += 8;
				continue;
			}
			char16_t next = source[++i];
			if (next != u' ') pattern += L'\\';
			pattern += static_cast<wchar_t>(next);
			continue;
		}
		if (c == u'[') insideClass = true;
		else if (c == u']') insideClass = false;
		if (flags & Pattern::COMMENTS) {
			if (Character::isWhitespace(c)) continue;
			if (c == u'#' && !insideClass) {
				while (i < source.size() && source[i] != u'\n') i++;
				continue;
			}
		}
		pattern += static_cast<wchar_t>(c);
	}
	auto options = std::regex::ECMAScript;
	if (flags & Pattern::CASE_INSENSITIVE) options |= std::regex::icase;
	return cache.emplace(key, std::wregex(pattern, options)).first->second;
}

/** Returns the only text that the expression matches, or false when the expression is not that simple. */
static bool literalRegex(View regex, std::u16string& literal) {
	for (std::size_t i = 0; i < regex.size(); i++) {
		char16_t c = regex[i];
		if (c == u'\\') {
			if (++i >= regex.size() || regex[i] >= 0x80 || std::isalnum(regex[i])) return false;
			c = regex[i];
		} else if (View(u".$|()[{^?*+").find(c) != View::npos) return false;
		literal += c;
	}
	return !literal.empty();
}

bool String::matches(const String& regex) const { return std::regex_match(wide(view(*this)), compileRegex(regex)); }

String String::replaceAll(const String& regex, const String& replacement) const {
	// The replacements of the game do not refer to groups.
	std::wstring with;
	for (int i = 0; i < replacement.length(); i++) {
		if (replacement.charAt(i) == u'\\' && i + 1 < replacement.length()) i++;
		if (replacement.charAt(i) == u'$') with += L'$';
		with += static_cast<wchar_t>(replacement.charAt(i));
	}
	std::wstring result = std::regex_replace(wide(view(*this)), compileRegex(regex), with);
	return make(std::u16string(result.begin(), result.end()));
}

Array<String> String::split(const String& regex, int limit) const {
	View text = view(*this);
	auto* parts = new ArrayList<String>();
	std::size_t start = 0;
	std::u16string literal;
	auto full = [&] { return limit > 0 && parts->size() == limit - 1; };
	if (literalRegex(view(regex), literal)) {
		std::size_t found;
		while (!full() && (found = text.find(literal, start)) != View::npos) {
			parts->add(make(text.substr(start, found - start)));
			start = found + literal.size();
		}
	} else {
		std::wstring source = wide(text);
		const std::wregex& compiled = compileRegex(regex);
		for (std::wsregex_iterator i(source.begin(), source.end(), compiled), end; i != end && !full(); ++i) {
			auto position = static_cast<std::size_t>(i->position()), length = static_cast<std::size_t>(i->length());
			if (length == 0 && (position == 0 || position >= text.size())) continue;
			parts->add(make(text.substr(start, position - start)));
			start = position + length;
		}
	}
	if (parts->isEmpty()) return Array<String> { *this };
	parts->add(make(text.substr(start)));
	if (limit == 0)
		while (!parts->isEmpty() && parts->get(parts->size() - 1).isEmpty()) parts->remove(parts->size() - 1);
	return parts->toArray();
}

class CompiledPattern final : public Pattern {
	const std::wregex& expression;

public:
	CompiledPattern(const String& regex, int flags) : Pattern(regex), expression(compileRegex(regex, flags)) {}
	Matcher* matcher(const String& text) override {
		std::wstring source = wide(view(text));
		std::wsmatch match;
		if (!std::regex_match(source, match, expression)) return new Matcher(nullptr);
		Array<String> groups(static_cast<int>(match.size()));
		for (int i = 0; i < groups.length; i++) {
			const auto& group = match[static_cast<std::size_t>(i)];
			if (group.matched) groups[i] = make(std::u16string(group.first, group.second));
		}
		return new Matcher(groups);
	}
};
Pattern* Pattern::compile(const String& regex, int flags) { return new CompiledPattern(regex, flags); }

// Numbers

String str(int value) { return str(static_cast<int64_t>(value)); }
String str(int64_t value) {
	char buffer[24];
	return makeAscii({ buffer, static_cast<std::size_t>(std::to_chars(buffer, buffer + sizeof(buffer), value).ptr - buffer) });
}

template<class T> static String floatingText(T value) {
	if (value != value) return u"NaN"_s;
	if (std::isinf(value)) return value > 0 ? u"Infinity"_s : u"-Infinity"_s;
	if (value == 0) return std::signbit(value) ? u"-0.0"_s : u"0.0"_s;
	T magnitude = std::fabs(value);
	char buffer[64];
	bool plain = magnitude >= static_cast<T>(1e-3) && magnitude < static_cast<T>(1e7);
	auto end = std::to_chars(buffer, buffer + sizeof(buffer), value, plain ? std::chars_format::fixed : std::chars_format::scientific).ptr;
	std::string text(buffer, end);
	if (plain) {
		if (text.find('.') == std::string::npos) text += ".0";
		return makeAscii(text);
	}
	std::size_t e = text.find('e');
	std::string digits = text.substr(0, e);
	if (digits.find('.') == std::string::npos) digits += ".0";
	return makeAscii(digits + "E" + std::to_string(std::stoi(text.substr(e + 1))));
}
String str(float value) { return floatingText(value); }
String str(double value) { return floatingText(value); }
String str(Object* object) { return object ? object->toString() : u"null"_s; }

int hashOf(double value) {
	int64_t bits;
	std::memcpy(&bits, &value, sizeof(bits));
	return hashOf(bits);
}
int hashOf(float value) {
	int bits;
	std::memcpy(&bits, &value, sizeof(bits));
	return bits;
}

[[noreturn]] static void throwNumberFormat(const String& text) {
	throw new NumberFormatException(text.isNull() ? u"Cannot parse null string"_s : u"For input string: \""_s + text + u"\""_s);
}
template<class T> static T parseInteger(const String& text, int radix = 10) {
	if (text.isNull()) throwNumberFormat(text);
	std::string ascii = text.toUtf8();
	const char* begin = ascii.data();
	const char* end = begin + ascii.size();
	if (ascii.size() > 1 && *begin == '+' && begin[1] != '-') begin++;
	T value = 0;
	auto result = std::from_chars(begin, end, value, radix);
	if (result.ec != std::errc() || result.ptr != end) throwNumberFormat(text);
	return value;
}
int Integer::parseInt(const String& text, int radix) { return parseInteger<int>(text, radix); }
int64_t Long::parseLong(const String& text) { return parseInteger<int64_t>(text); }
int16_t Short::parseShort(const String& text) { return parseInteger<int16_t>(text); }

template<class T> static T parseFloating(const String& text) {
	std::string ascii = text.trim().toUtf8();
	bool digits = false;
	for (char c : ascii) {
		if (c >= '0' && c <= '9') digits = true;
		else if (!std::strchr("+-.eEfFdD", c)) throwNumberFormat(text);
	}
	if (!digits) throwNumberFormat(text);
	if (std::strchr("fFdD", ascii.back())) ascii.pop_back();
	const char* begin = ascii.data();
	const char* end = begin + ascii.size();
	if (*begin == '+') begin++;
	char* stop = nullptr;
	T value;
	if constexpr (std::is_same_v<T, float>) value = std::strtof(begin, &stop);
	else value = std::strtod(begin, &stop);
	if (stop != end) throwNumberFormat(text);
	return value;
}
float Float::parseFloat(const String& text) { return parseFloating<float>(text); }
double Double::parseDouble(const String& text) { return parseFloating<double>(text); }

// Formatting

String String::format(const String& pattern, const Array<Object*>& arguments) {
	std::u16string result;
	int next = 0;
	for (int i = 0; i < pattern.length(); i++) {
		char16_t c = pattern.charAt(i);
		if (c != u'%') {
			result += c;
			continue;
		}
		std::string flags;
		int width = 0, precision = -1, index = -1;
		auto fail = [&]() { throw new IllegalArgumentException(u"Invalid format: "_s + pattern); };
		auto peek = [&]() -> char16_t {
			if (i + 1 >= pattern.length()) fail();
			return pattern.charAt(i + 1);
		};
		auto number = [&]() {
			int value = 0;
			while (peek() >= u'0' && peek() <= u'9') value = value * 10 + (pattern.charAt(++i) - u'0');
			return value;
		};
		while (peek() < 0x80 && std::strchr("-0+ ,#", static_cast<char>(peek()))) flags += static_cast<char>(pattern.charAt(++i));
		width = number();
		if (peek() == u'$') {
			i++;
			index = width - 1;
			while (peek() < 0x80 && std::strchr("-0+ ,#", static_cast<char>(peek()))) flags += static_cast<char>(pattern.charAt(++i));
			width = number();
		}
		if (peek() == u'.') {
			i++;
			precision = number();
		}
		char16_t conversion = pattern.charAt(++i);
		if (conversion == u'%' || conversion == u'n') {
			result += conversion == u'n' ? u'\n' : u'%';
			continue;
		}
		if (index < 0) index = next++;
		if (index >= arguments.length) throw new IllegalArgumentException(u"Format specifier '%"_s + conversion + u"'"_s);
		Object* argument = arguments[index];
		String text;
		if (conversion == u's' || conversion == u'S' || !argument) {
			text = str(argument);
			if (precision >= 0 && precision < text.length()) text = text.substring(0, precision);
			if (conversion == u'S') text = text.toUpperCase();
		} else if (conversion == u'd' || conversion == u'x' || conversion == u'X') {
			int64_t value = 0;
			if (isBoxed<int>(argument)) value = unbox<int>(argument);
			else if (isBoxed<int64_t>(argument)) value = unbox<int64_t>(argument);
			else if (isBoxed<int16_t>(argument)) value = unbox<int16_t>(argument);
			else if (isBoxed<int8_t>(argument)) value = unbox<int8_t>(argument);
			else throw new IllegalArgumentException(u"d != "_s + Class::of(argument)->getName());
			if (conversion == u'd') text = str(value);
			else {
				char buffer[24];
				std::snprintf(buffer, sizeof(buffer), conversion == u'x' ? "%llx" : "%llX", static_cast<unsigned long long>(isBoxed<int64_t>(argument) ? value : value & 0xFFFFFFFF));
				text = makeAscii(buffer);
			}
			if (flags.find('+') != std::string::npos && value >= 0) text = u"+"_s + text;
			if (flags.find('0') != std::string::npos) {
				bool sign = text.startsWith(u"-"_s) || text.startsWith(u"+"_s);
				while (text.length() < width) text = text.substring(0, sign) + u"0"_s + text.substring(sign);
			}
		} else if (conversion == u'f') {
			double value = isBoxed<float>(argument) ? unbox<float>(argument) : unbox<double>(argument);
			char buffer[400];
			std::snprintf(buffer, sizeof(buffer), "%.*f", precision < 0 ? 6 : precision, value);
			text = makeAscii(buffer);
		} else if (conversion == u'c') text = str(argument);
		else fail();
		bool left = flags.find('-') != std::string::npos;
		int padding = width - text.length();
		if (!left && padding > 0) result.append(static_cast<std::size_t>(padding), u' ');
		result += view(text);
		if (left && padding > 0) result.append(static_cast<std::size_t>(padding), u' ');
	}
	return make(result);
}

// Building

void StringBuilder::grow(int capacity) {
	if (capacity <= chars.length) return;
	Array<char16_t> larger(std::max(capacity, chars.length * 2 + 2));
	std::copy(chars.begin(), chars.begin() + count, larger.begin());
	chars = larger;
}
StringBuilder* StringBuilder::append(const String& value) { return insert(count, value); }
StringBuilder* StringBuilder::insert(int index, const String& value) {
	String text = str(value);
	if (index < 0 || index > count) throwIndexOutOfBounds(index, count);
	grow(count + text.length());
	std::copy_backward(chars.begin() + index, chars.begin() + count, chars.begin() + count + text.length());
	std::copy(text.data(), text.data() + text.length(), chars.begin() + index);
	count += text.length();
	return this;
}
StringBuilder* StringBuilder::deleteCharAt(int index) {
	if (index < 0 || index >= count) throwIndexOutOfBounds(index, count);
	std::copy(chars.begin() + index + 1, chars.begin() + count, chars.begin() + index);
	count--;
	return this;
}

} // namespace runtime

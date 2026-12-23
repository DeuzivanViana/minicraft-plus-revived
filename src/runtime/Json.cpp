#include "runtime/Runtime.h"

namespace runtime {

namespace {

class Parser {
	/** The limit of the original library. It keeps a file from filling the stack. */
	static constexpr int MAX_DEPTH = 512;

	const String& text;
	int position = 0;
	int depth = 0;

	[[noreturn]] void fail(const String& message) { throw new JSONException(message + u" at "_s + position); }
	void enter() {
		if (++depth > MAX_DEPTH) fail(u"Too many levels"_s);
	}
	char16_t peek() {
		while (position < text.length() && Character::isWhitespace(text.charAt(position))) position++;
		return position < text.length() ? text.charAt(position) : u'\0';
	}
	void expect(char16_t c) {
		if (peek() != c) fail(u"Expected '"_s + c + u"'"_s);
		position++;
	}
	String readString() {
		expect(u'"');
		auto* result = new StringBuilder();
		while (true) {
			if (position >= text.length()) fail(u"Unterminated string"_s);
			char16_t c = text.charAt(position++);
			if (c == u'"') return result->toString();
			if (c == u'\n' || c == u'\r') fail(u"Unterminated string"_s);
			if (c == u'\\') {
				if (position >= text.length()) fail(u"Unterminated string"_s);
				c = text.charAt(position++);
				switch (c) {
					case u'b': c = u'\b'; break;
					case u't': c = u'\t'; break;
					case u'n': c = u'\n'; break;
					case u'f': c = u'\f'; break;
					case u'r': c = u'\r'; break;
					case u'u':
						if (position + 4 > text.length()) fail(u"Illegal escape"_s);
						try {
							c = static_cast<char16_t>(Integer::parseInt(text.substring(position, position + 4), 16));
						} catch (NumberFormatException*) {
							fail(u"Illegal escape"_s);
						}
						position += 4;
						break;
					case u'"': case u'\'': case u'\\': case u'/': break;
					default: fail(u"Illegal escape"_s);
				}
			}
			result->append(str(c));
		}
	}
	Object* readLiteral() {
		int begin = position;
		while (position < text.length() && text.charAt(position) > u' ' && u",:]}/\\\"[{;=#"_s.indexOf(text.charAt(position)) < 0) position++;
		String word = text.substring(begin, position);
		if (word.isEmpty()) fail(u"Missing value"_s);
		if (word.equalsIgnoreCase(u"true"_s)) return box(true);
		if (word.equalsIgnoreCase(u"false"_s)) return box(false);
		if (word.equalsIgnoreCase(u"null"_s)) return nullptr;
		try {
			if (word.indexOf(u'.') < 0 && word.indexOf(u'e') < 0 && word.indexOf(u'E') < 0) {
				int64_t value = Long::parseLong(word);
				return value == static_cast<int>(value) ? box(static_cast<int>(value)) : box(value);
			}
			return box(Double::parseDouble(word));
		} catch (NumberFormatException*) {
			return box(word);
		}
	}

public:
	explicit Parser(const String& text) : text(text) {}

	Object* readValue() {
		switch (peek()) {
			case u'"': return box(readString());
			case u'{': {
				auto* object = new JSONObject();
				readObject(object);
				return object;
			}
			case u'[': {
				auto* array = new JSONArray();
				readArray(array);
				return array;
			}
			default: return readLiteral();
		}
	}
	void readObject(JSONObject* object) {
		enter();
		expect(u'{');
		while (peek() != u'}') {
			String key = readString();
			expect(u':');
			if (object->has(key)) fail(u"Duplicate key \""_s + key + u"\""_s);
			object->put(key, readValue());
			if (peek() != u'}') expect(u',');
		}
		position++;
		depth--;
	}
	void readArray(JSONArray* array) {
		enter();
		expect(u'[');
		while (peek() != u']') {
			array->put(readValue());
			if (peek() != u']') expect(u',');
		}
		position++;
		depth--;
	}
};

void writeString(StringBuilder* out, const String& text) {
	out->append(u"\""_s);
	char16_t previous = 0;
	for (int i = 0; i < text.length(); i++) {
		char16_t c = text.charAt(i);
		switch (c) {
			case u'"': out->append(u"\\\""_s); break;
			case u'\\': out->append(u"\\\\"_s); break;
			case u'/': out->append(previous == u'<' ? u"\\/"_s : u"/"_s); break;
			case u'\b': out->append(u"\\b"_s); break;
			case u'\t': out->append(u"\\t"_s); break;
			case u'\n': out->append(u"\\n"_s); break;
			case u'\f': out->append(u"\\f"_s); break;
			case u'\r': out->append(u"\\r"_s); break;
			default:
				if (c < u' ' || (c >= 0x80 && c < 0xA0) || (c >= 0x2000 && c < 0x2100)) out->append(String::format(u"\\u%04x"_s, { box(static_cast<int>(c)) }));
				else out->append(str(c));
		}
		previous = c;
	}
	out->append(u"\""_s);
}

void writeSpaces(StringBuilder* out, int count) {
	for (int i = 0; i < count; i++) out->append(u" "_s);
}

void writeValue(StringBuilder* out, Object* value, int indentFactor, int indent);

/** Writes the items between brackets. A single item stays on the same line. */
template<class W> void writeItems(StringBuilder* out, int length, int indentFactor, int indent, W writeItem) {
	if (length == 1) writeItem(0, indent);
	else if (length > 1) {
		for (int i = 0; i < length; i++) {
			if (i > 0) out->append(u","_s);
			if (indentFactor > 0) out->append(u"\n"_s);
			writeSpaces(out, indent + indentFactor);
			writeItem(i, indent + indentFactor);
		}
		if (indentFactor > 0) out->append(u"\n"_s);
		writeSpaces(out, indent);
	}
}
void writeObject(StringBuilder* out, JSONObject* object, int indentFactor, int indent) {
	Array<String> keys = object->keySet()->toArray();
	out->append(u"{"_s);
	writeItems(out, keys.length, indentFactor, indent, [&](int i, int itemIndent) {
		writeString(out, keys[i]);
		out->append(indentFactor > 0 ? u": "_s : u":"_s);
		writeValue(out, object->opt(keys[i]), indentFactor, itemIndent);
	});
	out->append(u"}"_s);
}
void writeArray(StringBuilder* out, JSONArray* array, int indentFactor, int indent) {
	out->append(u"["_s);
	writeItems(out, array->length(), indentFactor, indent, [&](int i, int itemIndent) { writeValue(out, array->toList()->get(i), indentFactor, itemIndent); });
	out->append(u"]"_s);
}
void writeValue(StringBuilder* out, Object* value, int indentFactor, int indent) {
	if (auto* object = dynamic_cast<JSONObject*>(value)) writeObject(out, object, indentFactor, indent);
	else if (auto* array = dynamic_cast<JSONArray*>(value)) writeArray(out, array, indentFactor, indent);
	else if (isBoxed<double>(value) || isBoxed<float>(value)) {
		String text = str(value);
		if (text.endsWith(u".0"_s)) text = text.substring(0, text.length() - 2);
		out->append(text);
	} else if (!value || isBoxed<int>(value) || isBoxed<int64_t>(value) || isBoxed<bool>(value)) out->append(str(value));
	else writeString(out, value->toString());
}

int toNumber(Object* value, const String& name) {
	if (isBoxed<int>(value)) return unbox<int>(value);
	if (isBoxed<int64_t>(value)) return static_cast<int>(unbox<int64_t>(value));
	if (isBoxed<double>(value)) return toInt(unbox<double>(value));
	if (isBoxed<String>(value)) {
		try {
			return Integer::parseInt(unbox<String>(value));
		} catch (NumberFormatException*) {
		}
	}
	throw new JSONException(name + u" is not a int."_s);
}
String toText(Object* value, const String& name) {
	if (!isBoxed<String>(value)) throw new JSONException(name + u" is not a string."_s);
	return unbox<String>(value);
}
template<class T> T* toType(Object* value, const String& name) {
	auto* result = dynamic_cast<T*>(value);
	if (!result) throw new JSONException(name + u" is not of the expected type."_s);
	return result;
}

String describe(const String& key) { return u"JSONObject[\""_s + key + u"\"]"_s; }
String describe(int index) { return u"JSONArray["_s + index + u"]"_s; }

} // namespace

JSONArray::JSONArray(const String& text) { Parser(text).readArray(this); }
JSONArray::JSONArray(Object* array) {
	if (auto* list = dynamic_cast<Iterable<String>*>(array)) putAll(list);
	else
		for (const String& text : unbox<Array<String>>(array)) put(box(text));
}
Object* JSONArray::get(int index) {
	Object* value = index >= 0 && index < values->size() ? values->get(index) : nullptr;
	if (!value) throw new JSONException(describe(index) + u" not found."_s);
	return value;
}
JSONObject* JSONArray::getJSONObject(int index) { return toType<JSONObject>(get(index), describe(index)); }
JSONArray* JSONArray::getJSONArray(int index) { return toType<JSONArray>(get(index), describe(index)); }
String JSONArray::getString(int index) { return toText(get(index), describe(index)); }
int JSONArray::getInt(int index) { return toNumber(get(index), describe(index)); }
String JSONArray::toString(int indentFactor) {
	auto* out = new StringBuilder();
	writeArray(out, this, indentFactor, 0);
	return out->toString();
}

JSONObject::JSONObject(const String& text) { Parser(text).readObject(this); }
Object* JSONObject::get(const String& key) {
	Object* value = opt(key);
	if (!value) throw new JSONException(describe(key) + u" not found."_s);
	return value;
}
String JSONObject::getString(const String& key) { return toText(get(key), describe(key)); }
int JSONObject::getInt(const String& key) { return toNumber(get(key), describe(key)); }
double JSONObject::getDouble(const String& key) {
	Object* value = get(key);
	return isBoxed<double>(value) ? unbox<double>(value) : toNumber(value, describe(key));
}
bool JSONObject::getBoolean(const String& key) {
	Object* value = get(key);
	if (isBoxed<bool>(value)) return unbox<bool>(value);
	if (isBoxed<String>(value) && value->toString().equalsIgnoreCase(u"true"_s)) return true;
	if (isBoxed<String>(value) && value->toString().equalsIgnoreCase(u"false"_s)) return false;
	throw new JSONException(describe(key) + u" is not a Boolean."_s);
}
JSONObject* JSONObject::getJSONObject(const String& key) { return toType<JSONObject>(get(key), describe(key)); }
JSONArray* JSONObject::getJSONArray(const String& key) { return toType<JSONArray>(get(key), describe(key)); }
bool JSONObject::optBoolean(const String& key, bool fallback) {
	Object* value = opt(key);
	return isBoxed<bool>(value) ? unbox<bool>(value) : fallback;
}
String JSONObject::optString(const String& key, const String& fallback) {
	Object* value = opt(key);
	return value ? value->toString() : fallback;
}
JSONObject* JSONObject::put(const String& key, Object* value) {
	if (key.isNull()) throwNullPointer();
	if (value) values->put(key, value);
	else values->remove(key);
	return this;
}
String JSONObject::toString(int indentFactor) {
	auto* out = new StringBuilder();
	writeObject(out, this, indentFactor, 0);
	return out->toString();
}

} // namespace runtime

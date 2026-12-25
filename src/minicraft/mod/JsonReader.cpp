#include "minicraft/mod/JsonReader.h"

namespace minicraft {

Object* JsonReader::take(String key, bool required) {
	used->add(key);
	Object* value = object->opt(key);
	if (value == nullptr && required) {
		throw new IOException(u"\""_s + key + u"\" is missing"_s);
	}
	return value;
}

int JsonReader::getInt(String key, int min, int max) {
	Object* value = take(key, true);
	if (!isBoxed<int>(value) || unbox<int>(value) < min || unbox<int>(value) > max) {
		throw new IOException(u"\""_s + key + u"\" has to be a whole number from "_s + min + u" to "_s + max);
	}
	return unbox<int>(value);
}

int JsonReader::getInt(String key, int min, int max, int fallback) {
	return take(key, false) == nullptr ? fallback : getInt(key, min, max);
}

bool JsonReader::getBoolean(String key, bool fallback) {
	Object* value = take(key, false);
	if (value == nullptr) {
		return fallback;
	}
	if (!isBoxed<bool>(value)) {
		throw new IOException(u"\""_s + key + u"\" has to be true or false"_s);
	}
	return unbox<bool>(value);
}

String JsonReader::getText(String key, int maxLength) {
	Object* value = take(key, true);
	String text = isBoxed<String>(value) ? unbox<String>(value) : u""_s;
	bool valid = !text.isEmpty() && text.length() <= maxLength;
	for (int i = 0; valid && i < text.length(); i++) {
		valid = text.charAt(i) >= u' ' && (text.charAt(i) < 0x7F || text.charAt(i) > 0x9F);
	}
	if (!valid) {
		throw new IOException(u"\""_s + key + u"\" has to be a text of up to "_s + maxLength + u" characters"_s);
	}
	return text;
}

String JsonReader::getText(String key, int maxLength, String fallback) {
	return take(key, false) == nullptr ? fallback : getText(key, maxLength);
}

JSONObject* JsonReader::getObject(String key) {
	auto* value = dynamic_cast<JSONObject*>(take(key, true));
	if (value == nullptr) {
		throw new IOException(u"\""_s + key + u"\" has to be an object"_s);
	}
	return value;
}

JSONArray* JsonReader::getArray(String key, int maxLength) {
	Object* value = take(key, false);
	if (value == nullptr) {
		return new JSONArray();
	}
	auto* array = dynamic_cast<JSONArray*>(value);
	if (array == nullptr || array->length() > maxLength) {
		throw new IOException(u"\""_s + key + u"\" has to be a list of up to "_s + maxLength + u" entries"_s);
	}
	return array;
}

Array<String> JsonReader::getKeys() {
	auto* sorted = new TreeMap<String, String>(lambda<Comparator<String>>([](String a, String b) -> int { return a.compareTo(b); }));
	for (String key : *object->keySet()) {
		sorted->put(key, key);
	}
	return sorted->keySet()->toArray(newArray<String>(0));
}

void JsonReader::finish() {
	for (String key : getKeys()) {
		if (!used->contains(key)) {
			throw new IOException(u"The field \""_s + key + u"\" does not exist"_s);
		}
	}
}

} // namespace minicraft

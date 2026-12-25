#pragma once

#include "runtime/Json.h"
#include "runtime/Runtime.h"

namespace minicraft {

/**
 * Reads the fields of an object of a mod. Each problem becomes an `IOException` whose message helps the author of the mod.
 * A field that nobody asked for is a problem too, because it is most likely misspelled.
 */
class JsonReader : public Object {
	JSONObject* object;
	HashSet<String>* used = new HashSet<String>();

	Object* take(String key, bool required);

public:
	explicit JsonReader(JSONObject* object) : object(object) {}

	bool has(String key) { return object->has(key); }
	int getInt(String key, int min, int max);
	int getInt(String key, int min, int max, int fallback);
	bool getBoolean(String key, bool fallback);
	/** A text without line breaks and other invisible characters. */
	String getText(String key, int maxLength);
	String getText(String key, int maxLength, String fallback);
	JSONObject* getObject(String key);
	/** Returns an empty list if there is none. */
	JSONArray* getArray(String key, int maxLength);
	/** All fields in alphabetic order, for objects whose fields are names. */
	Array<String> getKeys();
	/** Refuses fields that were not read. */
	void finish();
};

} // namespace minicraft

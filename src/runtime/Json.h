#pragma once

#include "runtime/Collections.h"

namespace runtime {

class JSONObject;

class JSONArray : public Object {
	ArrayList<Object*>* values = new ArrayList<Object*>();

public:
	JSONArray() = default;
	explicit JSONArray(const String& text);
	template<class U> explicit JSONArray(Iterable<U>* elements) { putAll(elements); }
	template<class U> explicit JSONArray(const Array<U>& elements) {
		for (const U& element : elements) put(box(element));
	}

	int length() { return values->size(); }
	Object* get(int index);
	JSONObject* getJSONObject(int index);
	JSONArray* getJSONArray(int index);
	String getString(int index);
	int getInt(int index);
	JSONArray* put(Object* value) {
		values->add(value);
		return this;
	}
	/** Copies an array that was wrapped as an object. */
	explicit JSONArray(Object* array);

	Iterator<Object*>* iterator() { return values->iterator(); }
	IteratorRange<Object*> begin() { return values->begin(); }
	IteratorEnd end() { return {}; }
	JSONArray* put(int value) { return put(box(value)); }
	template<class C> JSONArray* putAll(C* elements) {
		for (auto element : *elements) put(box(element));
		return this;
	}
	List<Object*>* toList() { return values; }
	String toString() override { return toString(0); }
	String toString(int indentFactor);
};

class JSONObject : public Object {
	HashMap<String, Object*>* values = new HashMap<String, Object*>();

	Object* get(const String& key);

public:
	JSONObject() = default;
	explicit JSONObject(const String& text);

	Set<String>* keySet() { return values->keySet(); }
	int length() { return values->size(); }
	bool isEmpty() { return values->isEmpty(); }
	bool has(const String& key) { return values->containsKey(key); }
	Object* opt(const String& key) { return values->get(key); }

	String getString(const String& key);
	int getInt(const String& key);
	double getDouble(const String& key);
	bool getBoolean(const String& key);
	JSONObject* getJSONObject(const String& key);
	JSONArray* getJSONArray(const String& key);
	JSONObject* optJSONObject(const String& key) { return dynamic_cast<JSONObject*>(opt(key)); }
	JSONArray* optJSONArray(const String& key) { return dynamic_cast<JSONArray*>(opt(key)); }
	bool optBoolean(const String& key, bool fallback = false);
	String optString(const String& key, const String& fallback = u""_s);

	JSONObject* put(const String& key, Object* value);
	JSONObject* put(const String& key, bool value) { return put(key, box(value)); }
	JSONObject* put(const String& key, int value) { return put(key, box(value)); }
	template<class U> JSONObject* put(const String& key, Collection<U>* elements) { return put(key, static_cast<Object*>(new JSONArray(static_cast<Iterable<U>*>(elements)))); }
	String toString() override { return toString(0); }
	String toString(int indentFactor);
};

} // namespace runtime

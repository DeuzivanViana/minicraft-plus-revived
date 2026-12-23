#pragma once

#include "runtime/String.h"

#include <type_traits>
#include <typeinfo>

namespace runtime {

int hashOf(double value);
int hashOf(float value);
inline int hashOf(int value) { return value; }
inline int hashOf(int16_t value) { return value; }
inline int hashOf(int8_t value) { return value; }
inline int hashOf(char16_t value) { return value; }
inline int hashOf(bool value) { return value ? 1231 : 1237; }
inline int hashOf(int64_t value) { return static_cast<int>(value ^ static_cast<int64_t>(static_cast<uint64_t>(value) >> 32)); }

/** A primitive value that can also be null, such as the elements of a collection of numbers. */
template<class T> class Box {
	T value = T();
	bool present = false;

public:
	using Primitive = T;

	Box() = default;
	Box(std::nullptr_t) {}
	Box(T value) : value(value), present(true) {}

	operator T() const {
		if (!present) throwNullPointer();
		return value;
	}
	bool isNull() const { return !present; }
	bool operator==(std::nullptr_t) const { return !present; }
	bool equals(const Box& other) const { return present == other.present && value == other.value; }
	int hashCode() const { return hashOf(value); }
	int compareTo(const Box& other) const { return value < other.value ? -1 : value > other.value ? 1 : 0; }
	String toString() const { return present ? str(value) : u"null"_s; }
	int intValue() const { return static_cast<int>(value); }
	double doubleValue() const { return static_cast<double>(value); }
	static int compare(T a, T b) { return a < b ? -1 : a > b ? 1 : 0; }
};

struct Integer : Box<int> {
	using Box::Box;
	static constexpr int MAX_VALUE = INT32_MAX;
	static constexpr int MIN_VALUE = INT32_MIN;
	static int parseInt(const String& text, int radix = 10);
	static Integer valueOf(const String& text) { return parseInt(text); }
	static Integer valueOf(int value) { return value; }
	static String toString(int value) { return str(value); }
	using Box::toString;
};
struct Long : Box<int64_t> {
	using Box::Box;
	static int64_t parseLong(const String& text);
};
struct Short : Box<int16_t> {
	using Box::Box;
	static int16_t parseShort(const String& text);
};
struct Byte : Box<int8_t> {
	using Box::Box;
};
struct Float : Box<float> {
	using Box::Box;
	static constexpr float NEGATIVE_INFINITY = -__builtin_inff();
	static constexpr float MAX_VALUE = 3.4028235e38f;
	static float parseFloat(const String& text);
};
struct Double : Box<double> {
	using Box::Box;
	static double parseDouble(const String& text);
};
struct Boolean : Box<bool> {
	using Box::Box;
	static bool parseBoolean(const String& text) { return !text.isNull() && text.equalsIgnoreCase(u"true"_s); }
};
struct Character : Box<char16_t> {
	using Box::Box;
	static bool isWhitespace(int c);
	static char16_t toTitleCase(char16_t c);
	static char16_t toUpperCase(char16_t c);
	static char16_t toLowerCase(char16_t c);
};

template<class T> struct BoxOf { using Type = T; };
template<> struct BoxOf<int> { using Type = Integer; };
template<> struct BoxOf<int64_t> { using Type = Long; };
template<> struct BoxOf<int16_t> { using Type = Short; };
template<> struct BoxOf<int8_t> { using Type = Byte; };
template<> struct BoxOf<float> { using Type = Float; };
template<> struct BoxOf<double> { using Type = Double; };
template<> struct BoxOf<bool> { using Type = Boolean; };
template<> struct BoxOf<char16_t> { using Type = Character; };

template<class T> constexpr bool isBoxType = requires { typename T::Primitive; };

inline int hashOf(const String& value) { return value.isNull() ? 0 : value.hashCode(); }
template<class T> requires isBoxType<T> int hashOf(const T& value) { return value.isNull() ? 0 : value.hashCode(); }
template<class T> int hashOf(const Array<T>& value) { return static_cast<int>(reinterpret_cast<intptr_t>(value.data()) >> 4); }
template<class T> int hashOf(T* value) {
	Object* object = toObject(value);
	return object ? object->hashCode() : 0;
}

template<class T> bool equalsOf(const T& a, const T& b) {
	if constexpr (std::is_pointer_v<T>) {
		if (a == b) return true;
		return a && b && toObject(a)->equals(toObject(b));
	} else if constexpr (isBoxType<T>) return a.equals(b);
	else return a == b;
}

/** Holds a value where an object is expected. */
template<class T> class BoxedValue final : public Object {
public:
	T value;

	explicit BoxedValue(T value) : value(value) {}
	bool equals(Object* other) override {
		auto* box = dynamic_cast<BoxedValue*>(other);
		return box && equalsOf(value, box->value);
	}
	int hashCode() override { return hashOf(value); }
	String toString() override {
		if constexpr (requires { str(value); }) return str(value);
		else return u"[array]"_s;
	}
};

/** Wraps a value into an object. Null values become null pointers. */
template<class T> Object* box(const T& value) {
	if constexpr (std::is_pointer_v<T>) return toObject(value);
	else {
		using B = typename BoxOf<T>::Type;
		B boxed(value);
		if (boxed == nullptr) return nullptr;
		return new BoxedValue<B>(boxed);
	}
}

template<class T> bool isBoxed(Object* object) { return dynamic_cast<BoxedValue<typename BoxOf<T>::Type>*>(object) != nullptr; }

[[noreturn]] void throwClassCast(Object* object, const char* type);

/** Reads back a value that was wrapped by `box`. */
template<class T> T unbox(Object* object) {
	using B = typename BoxOf<T>::Type;
	if (!object) {
		if constexpr (std::is_same_v<T, B>) return T();
		else throwNullPointer();
	}
	auto* boxed = dynamic_cast<BoxedValue<B>*>(object);
	if (!boxed) throwClassCast(object, typeid(T).name());
	return boxed->value;
}

/** Checked conversion between classes. Null stays null. */
template<class T, class S> T* cast(S* object) {
	if constexpr (std::is_convertible_v<S*, T*>) return object;
	else {
		if (!object) return nullptr;
		T* result = dynamic_cast<T*>(object);
		if (!result) throwClassCast(toObject(object), typeid(T).name());
		return result;
	}
}

template<class T, class S> bool instanceOf(S* object) {
	if constexpr (std::is_convertible_v<S*, T*>) return object != nullptr;
	else return dynamic_cast<T*>(object) != nullptr;
}

/** Whether two containers store their elements in the same way. */
template<class A, class B> struct SameLayout : std::true_type {};
template<class A, class B> constexpr bool sameElement = std::is_same_v<A, B>;
template<class A, class B> constexpr bool sameElement<A*, B*> = SameLayout<A, B>::value;
template<template<class...> class C, class... A, template<class...> class D, class... B> struct SameLayout<C<A...>, D<B...>>
	: std::bool_constant<(sameElement<A, B> && ...)> {};

/** Views a container of a class as a container of one of its base classes. */
template<class To, class From> To* genericCast(From* container) {
	static_assert(SameLayout<To, From>::value, "The elements of the containers are stored in different ways");
	return reinterpret_cast<To*>(container);
}
template<class U, class T> Array<U> arrayCast(const Array<T>& array) {
	if constexpr (sameElement<T, U>) return *reinterpret_cast<const Array<U>*>(&array);
	else {
		if (array == nullptr) return nullptr;
		Array<U> result(array.length);
		for (int i = 0; i < array.length; i++) {
			if constexpr (std::is_pointer_v<U>) result[i] = box(array[i]);
			else result[i] = unbox<U>(array[i]);
		}
		return result;
	}
}

int compareObjects(Object* a, Object* b);

} // namespace runtime

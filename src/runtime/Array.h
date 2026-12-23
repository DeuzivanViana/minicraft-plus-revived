#pragma once

#include "runtime/Object.h"

#include <initializer_list>
#include <new>
#include <type_traits>

namespace runtime {

[[noreturn]] void throwIndexOutOfBounds(int index, int length);
[[noreturn]] void throwNullPointer();

/** Types whose memory never holds pointers to collected objects. */
template<class T> constexpr bool isPlainData = std::is_arithmetic_v<T> || std::is_enum_v<T>;

/**
 * A reference to a fixed size array with checked access. Copies share the same elements, and it can be null.
 */
template<class T> class Array {
	T* elements = nullptr;

public:
	int length = 0;

	Array() = default;
	Array(std::nullptr_t) {}
	explicit Array(int length) : length(length) {
		std::size_t bytes = sizeof(T) * static_cast<std::size_t>(length > 0 ? length : 1);
		elements = static_cast<T*>(isPlainData<T> ? allocateAtomic(bytes) : allocate(bytes));
		for (int i = 0; i < length; i++) new (elements + i) T();
	}
	Array(std::initializer_list<T> values) : Array(static_cast<int>(values.size())) {
		int i = 0;
		for (const T& value : values) elements[i++] = value;
	}

	T& operator[](int index) const {
		if (static_cast<unsigned>(index) >= static_cast<unsigned>(length)) {
			if (!elements) throwNullPointer();
			throwIndexOutOfBounds(index, length);
		}
		return elements[index];
	}

	T* data() const { return elements; }
	T* begin() const { return elements; }
	T* end() const { return elements + length; }
	Array clone() const {
		Array copy(length);
		for (int i = 0; i < length; i++) copy.elements[i] = elements[i];
		return copy;
	}

	bool operator==(const Array& other) const { return elements == other.elements; }
	bool operator==(std::nullptr_t) const { return elements == nullptr; }

};

template<class T> struct ArrayElement;
template<class T> struct ArrayElement<Array<T>> { using Type = T; };

/** Creates an array of the given element type. The extra sizes create the nested arrays. */
template<class T> Array<T> newArray(int length) { return Array<T>(length); }
template<class T, class... Sizes> Array<T> newArray(int length, int next, Sizes... sizes) {
	Array<T> array(length);
	for (int i = 0; i < length; i++) array[i] = newArray<typename ArrayElement<T>::Type>(next, sizes...);
	return array;
}

} // namespace runtime

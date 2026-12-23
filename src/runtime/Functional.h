#pragma once

#include "runtime/Object.h"

#include <utility>

namespace runtime {

/** Creates an implementation of a functional interface from a lambda. */
template<class I, class F> I* lambda(F function) {
	using Implementation = typename I::template Lambda<F>;
	return ::new (allocate(sizeof(Implementation))) Implementation(std::move(function)); // Interfaces have no operator new of their own.
}

/** Declares a functional interface whose method is called `method`. */
#define FUNCTIONAL_INTERFACE(Name, Result, method, Parameters, Arguments, ...) \
	class Name : public Object { \
	public: \
		virtual Result method Parameters = 0; \
		__VA_ARGS__ \
		template<class F, class Base = Name> class Lambda : public Base { \
			F function; \
		public: \
			explicit Lambda(F function) : function(function) {} \
			Result method Parameters override { return function Arguments; } \
		}; \
	}

FUNCTIONAL_INTERFACE(Runnable, void, run, (), ());
template<class T> FUNCTIONAL_INTERFACE(Supplier, T, get, (), ());
template<class T> FUNCTIONAL_INTERFACE(Consumer, void, accept, (T value), (value));
template<class T, class U> FUNCTIONAL_INTERFACE(BiConsumer, void, accept, (T first, U second), (first, second));
template<class T, class R> FUNCTIONAL_INTERFACE(Function, R, apply, (T value), (value));
template<class T, class U, class R> FUNCTIONAL_INTERFACE(BiFunction, R, apply, (T first, U second), (first, second));
template<class T, class U> FUNCTIONAL_INTERFACE(BiPredicate, bool, test, (T first, U second), (first, second));
template<class T> FUNCTIONAL_INTERFACE(ToIntFunction, int, applyAsInt, (T value), (value));
template<class R> FUNCTIONAL_INTERFACE(IntFunction, R, apply, (int value), (value));
FUNCTIONAL_INTERFACE(IntPredicate, bool, test, (int value), (value));
FUNCTIONAL_INTERFACE(IntSupplier, int, getAsInt, (), ());

template<class T> FUNCTIONAL_INTERFACE(Predicate, bool, test, (T value), (value),
	Predicate* and_(Predicate* other) { return lambda<Predicate>([=, this](T v) { return test(v) && other->test(v); }); });

template<class T> FUNCTIONAL_INTERFACE(Comparator, int, compare, (T first, T second), (first, second),
	static Comparator* comparingInt(ToIntFunction<T>* key) {
		return lambda<Comparator>([=](T a, T b) {
			int x = key->applyAsInt(a), y = key->applyAsInt(b);
			return x < y ? -1 : x > y ? 1 : 0;
		});
	});

} // namespace runtime

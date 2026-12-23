#pragma once

#include "runtime/String.h"

#include <utility>

namespace runtime {

/** The base of everything that is thrown. Exceptions are thrown and caught as pointers. */
class Throwable : public Object {
	String message;
	Throwable* cause = nullptr;

public:
	Throwable();
	explicit Throwable(String message);
	explicit Throwable(Throwable* cause);
	Throwable(String message, Throwable* cause);

	String getMessage() { return message; }
	Throwable* getCause() { return cause; }
	void printStackTrace();
	String toString() override;
};

#define EXCEPTION_CLASS(Name, Base) \
	class Name : public Base { \
	public: \
		using Base::Base; \
		Name() = default; \
	}

EXCEPTION_CLASS(Error, Throwable);
EXCEPTION_CLASS(StackOverflowError, Error);
EXCEPTION_CLASS(Exception, Throwable);
EXCEPTION_CLASS(RuntimeException, Exception);
EXCEPTION_CLASS(IllegalArgumentException, RuntimeException);
EXCEPTION_CLASS(NumberFormatException, IllegalArgumentException);
EXCEPTION_CLASS(InvalidParameterException, IllegalArgumentException);
EXCEPTION_CLASS(InvalidPathException, IllegalArgumentException);
EXCEPTION_CLASS(IllegalStateException, RuntimeException);
EXCEPTION_CLASS(IndexOutOfBoundsException, RuntimeException);
EXCEPTION_CLASS(NullPointerException, RuntimeException);
EXCEPTION_CLASS(ArithmeticException, RuntimeException);
EXCEPTION_CLASS(ClassCastException, RuntimeException);
EXCEPTION_CLASS(SecurityException, RuntimeException);
EXCEPTION_CLASS(UnsupportedOperationException, RuntimeException);
EXCEPTION_CLASS(JSONException, RuntimeException);
EXCEPTION_CLASS(ClassNotFoundException, Exception);
EXCEPTION_CLASS(InterruptedException, Exception);
EXCEPTION_CLASS(DestroyFailedException, Exception);
EXCEPTION_CLASS(IOException, Exception);
EXCEPTION_CLASS(FileNotFoundException, IOException);

/** Runs a function when the scope ends, no matter how. */
template<class F> class Finally {
	F function;

public:
	explicit Finally(F function) : function(std::move(function)) {}
	Finally(const Finally&) = delete;
	~Finally() noexcept(false) { function(); }
};

} // namespace runtime

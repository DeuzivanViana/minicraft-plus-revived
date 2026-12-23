#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Condition : public Interface {
public:
	virtual bool check() = 0;

	/** Implements this interface by calling a lambda. */
	template <class F, class Base = Condition> class Lambda : public Base {
		F function;

	public:
		explicit Lambda(F function) : function(function) {}
		bool check() override { return function(); }
	};
};

} // namespace minicraft

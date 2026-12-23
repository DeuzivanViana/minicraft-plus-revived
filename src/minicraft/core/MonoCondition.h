#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class MonoCondition : public Interface {
public:
	virtual bool check(Object* arg) = 0;

	/** Implements this interface by calling a lambda. */
	template <class F, class Base = MonoCondition> class Lambda : public Base {
		F function;

	public:
		explicit Lambda(F function) : function(function) {}
		bool check(Object* arg) override { return function(arg); }
	};
};

} // namespace minicraft

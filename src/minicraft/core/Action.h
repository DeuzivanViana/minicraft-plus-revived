#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Action : public Interface {
public:
	virtual void act() = 0;

	/** Implements this interface by calling a lambda. */
	template <class F, class Base = Action> class Lambda : public Base {
		F function;

	public:
		explicit Lambda(F function) : function(function) {}
		void act() override { return function(); }
	};
};

} // namespace minicraft

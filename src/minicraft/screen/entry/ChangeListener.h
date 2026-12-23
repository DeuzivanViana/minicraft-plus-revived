#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class ChangeListener : public Interface {
public:
	virtual void onChange(Object* newValue) = 0;

	/** Implements this interface by calling a lambda. */
	template <class F, class Base = ChangeListener> class Lambda : public Base {
		F function;

	public:
		explicit Lambda(F function) : function(function) {}
		void onChange(Object* newValue) override { return function(newValue); }
	};
};

} // namespace minicraft

#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Tickable : public Interface {
public:
	/**
	 * Called every frame before Render() is called. Most game functionality in the game is based on this method.
	 */
	virtual void tick() = 0;

	/** Implements this interface by calling a lambda. */
	template <class F, class Base = Tickable> class Lambda : public Base {
		F function;

	public:
		explicit Lambda(F function) : function(function) {}
		void tick() override { return function(); }
	};
};

} // namespace minicraft

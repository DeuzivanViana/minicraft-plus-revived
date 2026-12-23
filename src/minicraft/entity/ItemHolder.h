#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Inventory;

class ItemHolder : public Interface {
public:
	virtual Inventory* getInventory() = 0;

	/** Implements this interface by calling a lambda. */
	template <class F, class Base = ItemHolder> class Lambda : public Base {
		F function;

	public:
		explicit Lambda(F function) : function(function) {}
		Inventory* getInventory() override { return function(); }
	};
};

} // namespace minicraft

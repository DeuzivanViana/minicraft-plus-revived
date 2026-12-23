#pragma once

#include "minicraft/entity/Tickable.h"
#include "runtime/Runtime.h"

namespace minicraft {

class ClientTickable : public virtual Tickable {
public:
	virtual void clientTick();

	/** Implements this interface by calling a lambda. */
	template <class F, class Base = ClientTickable> class Lambda : public Base {
		F function;

	public:
		explicit Lambda(F function) : function(function) {}
		void tick() override { return function(); }
	};
};

} // namespace minicraft

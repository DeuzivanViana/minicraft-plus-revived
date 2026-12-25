#pragma once

#include "minicraft/mod/ui/ModUi.h"
#include "minicraft/screen/Display.h"

namespace minicraft {

/**
 * Turns what a finger or the mouse does on a screen of a mod into taps, scrolling and dragging.
 *
 * A mouse drags at once. A finger scrolls a part that has more rows than it shows, so it has to rest on an item there before it takes it.
 */
class UiPointer {
	enum class State { Free, Pressed, Scrolling, Dragging };

	State state = State::Free;
	Pointer start {}, now {};
	int rowsScrolled = 0, ticksResting = 0;
	String part = nullptr; // What can be dragged below the start, or null
	int index = -1;
	bool isScrollable = false;
	UiInput waiting; // For the next tick

	void move(UiMemory* memory);

public:
	void add(const Pointer& pointer, UiMemory* memory);
	/** Puts what happened since the last tick into the input. */
	void tick(UiInput& input);
};

} // namespace minicraft

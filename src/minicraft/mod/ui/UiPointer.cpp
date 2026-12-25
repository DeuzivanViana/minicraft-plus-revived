#include "minicraft/mod/ui/UiPointer.h"

#include <cmath>
#include <cstdlib>

namespace minicraft {

using platform::TouchPhase;

/** From this distance a press is no tap, in pixels of the game. */
static constexpr int MOUSE_DISTANCE = 3, FINGER_DISTANCE = 5;
static constexpr int REST_TICKS = 15; // Until a finger takes an item from a part that scrolls

void UiPointer::add(const Pointer& pointer, UiMemory* memory) {
	now = pointer;
	switch (pointer.phase) {
		case TouchPhase::Down: {
			if (state != State::Free) return; // The other button of the mouse
			start = pointer;
			state = State::Pressed;
			rowsScrolled = ticksResting = 0;
			waiting.hovers = pointer.isMouse;
			UiMemory::Place* place = memory->findPlace(pointer.x, pointer.y);
			const bool canDrag = place != nullptr && place->canDrag;
			part = canDrag ? place->id : String(nullptr);
			index = canDrag ? place->index : -1;
			isScrollable = place != nullptr && place->scrolls && !pointer.isMouse;
			break;
		}
		case TouchPhase::Move: move(memory); break;
		case TouchPhase::Up:
			if (state == State::Free || pointer.isSecondButton != start.isSecondButton) return;
			move(memory);
			if (state == State::Pressed) {
				waiting.tapped = true;
				waiting.isSecondTap = start.isSecondButton;
				waiting.tapX = pointer.x;
				waiting.tapY = pointer.y;
			} else if (state == State::Dragging) {
				waiting.dropped = true;
			}
			state = State::Free;
			break;
		case TouchPhase::Cancel: state = State::Free; break;
	}
}

void UiPointer::move(UiMemory* memory) {
	if (state == State::Free) {
		waiting.hovers = now.isMouse;
		return;
	}
	const int distance = Math::max(std::abs(now.x - start.x), std::abs(now.y - start.y));
	if (state == State::Pressed && distance >= (start.isMouse ? MOUSE_DISTANCE : FINGER_DISTANCE)) {
		if (part != nullptr && !isScrollable) {
			state = State::Dragging;
		} else if (!start.isMouse) {
			state = State::Scrolling;
			memory->focusAt(start.x, start.y);
		}
	}
	if (state == State::Scrolling) {
		const int rows = static_cast<int>(std::lround((start.y - now.y) / static_cast<double>(ModUi::CELL)));
		waiting.scroll += rows - rowsScrolled;
		rowsScrolled = rows;
	}
}

void UiPointer::tick(UiInput& input) {
	if (state == State::Pressed && part != nullptr && isScrollable && ++ticksResting >= REST_TICKS) state = State::Dragging;
	input.scroll += waiting.scroll;
	if (waiting.tapped) {
		input.tapped = true;
		input.tapX = waiting.tapX;
		input.tapY = waiting.tapY;
		input.isSecondTap = waiting.isSecondTap;
	}
	input.hovers = waiting.hovers;
	input.dropped = waiting.dropped;
	if (state == State::Dragging || waiting.dropped) {
		input.dragPart = part;
		input.dragIndex = index;
		input.dragsOne = start.isSecondButton;
		input.isFinger = !start.isMouse;
	}
	input.pointerX = now.x;
	input.pointerY = now.y;
	waiting = UiInput();
}

} // namespace minicraft

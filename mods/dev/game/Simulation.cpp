#include "dev/game/Simulation.h"

#include "dev/game/GameActions.h"

#include "minicraft/core/Game.h"

namespace dev {

void Simulation::step() {
	paused = true;
	steps++;
}

bool Simulation::beforeTick() {
	// Menus and the loading of a world need ticks to work.
	bool held = paused && GameActions::isWorldOpen() && minicraft::Game::getDisplay() == nullptr;
	if (held && steps == 0)
		return false;
	if (held)
		steps--;
	tickStart = System::nanoTime();
	return true;
}

void Simulation::afterTick() {
	tickTimes[static_cast<std::size_t>(nextTick)] = static_cast<float>(System::nanoTime() - tickStart) / 1e6f;
	nextTick = (nextTick + 1) % HISTORY;
}

} // namespace dev

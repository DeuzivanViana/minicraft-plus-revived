#include "dev/editor/Editor.h"
#include "dev/editor/ImGuiOverlay.h"
#include "dev/game/Cheats.h"
#include "dev/game/GameActions.h"
#include "dev/game/LogHistory.h"
#include "dev/game/Simulation.h"

#include "minicraft/mod/Mod.h"

namespace dev {

using namespace minicraft;

/** Connects the editor to the game. */
class DevMod : public Mod {
public:
	String getName() override { return u"Developer editor (F10)"_s; }

	void start() override {
		LogHistory::start();
		platform::Window::setOverlay(new ImGuiOverlay(new Editor()));
	}

	bool beforeTick() override {
		GameActions::runPending();
		if (!Simulation::beforeTick())
			return false;
		Cheats::beforeTick();
		return true;
	}

	void afterTick() override {
		Cheats::afterTick();
		Simulation::afterTick();
	}
};

static const ModRegistration registration([]() -> Mod* { return new DevMod(); });

} // namespace dev

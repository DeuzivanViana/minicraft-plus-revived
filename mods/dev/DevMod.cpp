#include "dev/editor/Editor.h"
#include "dev/editor/ImGuiOverlay.h"
#include "dev/game/Cheats.h"
#include "dev/game/GameActions.h"
#include "dev/game/LogHistory.h"
#include "dev/game/ModFiles.h"
#include "dev/game/Simulation.h"

#include "minicraft/core/Updater.h"
#include "minicraft/mod/Mod.h"

namespace dev {

using namespace minicraft;

/** Connects the editor to the game. */
class DevMod : public Mod {
public:
	String getId() override { return u"developer-mode"_s; }
	String getName() override { return u"Developer Mode"_s; }
	String getDescription() override {
		return u"F10 opens an editor that pauses the game, changes the world, edits mods while they run, and creates items, blocks and creatures for them."_s;
	}

	void start() override {
		LogHistory::start();
		platform::Window::setOverlay(new ImGuiOverlay(new Editor()));
	}

	void stop() override {
		platform::Window::setOverlay(nullptr);
		LogHistory::stop();
		Cheats::turnOff();
		Simulation::setPaused(false);
		if (GameActions::isWorldOpen()) {
			Updater::gamespeed = 1;
		}
	}

	bool beforeTick() override {
		GameActions::runPending();
		ModFiles::beforeTick();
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

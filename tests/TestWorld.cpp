#include "TestWorld.h"

#include "TestFramework.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/World.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/screen/WorldSelectDisplay.h"
#include "platform/Platform.h"

using namespace minicraft;

namespace test {

static void enterWorld(const String& name, bool saved) {
	platform::Window::show();
	platform::Window::pollEvents();
	WorldSelectDisplay::setWorldName(name, saved);
	Settings::set(u"tutorials"_s, box(false));
	Settings::set(u"autosave"_s, box(false));
	World::initWorld();
	Game::currentDisplay = nullptr;
	Game::setDisplay(nullptr);
	Updater::saving = false;
}

void createWorld(const String& name) { enterWorld(name, false); }
void loadWorld(const String& name) { enterWorld(name, true); }

void tickUntil(const std::function<bool()>& condition) {
	int64_t start = System::nanoTime();
	while (!condition()) {
		CHECK(System::nanoTime() - start < 60'000'000'000);
		Updater::tick();
		Thread::sleep(1);
	}
}

String worldFolder(const String& name) { return Game::gameDir + u"/saves/"_s + name; }

} // namespace test

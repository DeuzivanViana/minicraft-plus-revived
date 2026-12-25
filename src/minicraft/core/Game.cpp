#include "minicraft/core/Game.h"

#include "minicraft/core/ClassRegistry.h"
#include "minicraft/core/Initializer.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/World.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/SpriteAnimation.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/biome/Biomes.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/mod/ContentMods.h"
#include "minicraft/mod/Mod.h"
#include "minicraft/saveload/Load.h"
#include "minicraft/saveload/SaveWriter.h"
#include "minicraft/saveload/Version.h"
#include "minicraft/mod/ui/ModInterface.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/ModsDisplay.h"
#include "minicraft/screen/ResourcePackDisplay.h"
#include "minicraft/screen/TitleDisplay.h"
#include "minicraft/util/Logging.h"

namespace minicraft {

Version* Game::VERSION = nullptr;
InputHandler* Game::input = nullptr;
Player* Game::player = nullptr;
List<String>* Game::notifications = nullptr;
int Game::MAX_FPS = 0;
Display* Game::currentDisplay = nullptr;
ArrayDeque<Display*>* Game::displayQuery = nullptr;
Array<Level*> Game::levels;
int Game::currentLevel = 3;
String Game::gameDir;
bool Game::gameOver = false;
bool Game::running = true;

void Game::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	VERSION = new Version(u"2.3.0-infdev3"_s);
	notifications = new ArrayList<String>();
	displayQuery = new ArrayDeque<Display*>();
	levels = newArray<Level*>(6);
}

Game::Game() {}

void Game::setDisplay(Display* display) {
	if (display == nullptr) {
		displayQuery->clear();
	} else {
		displayQuery->add(ModInterface::replace(display));
	}
}

void Game::exitDisplay() {
	exitDisplay(1);
}

void Game::exitDisplay(int depth) {
	if (depth < 1) {
		return;
	} // There is nothing needed to exit.
	if (displayQuery->isEmpty()) {
		Logging::GAMEHANDLER->warn(box(u"Game tried to exit display, but no menu is open."_s));
		return;
	}
	Sound::play(u"craft"_s);
	// Exiting the display remaining and checking if there are more displays available.
	// If there are more displays, displays with maximum amount exit.
	for (int i = 0; i < depth && !displayQuery->isEmpty(); i++) {
		Display* parent = displayQuery->peekLast()->getParent();
		if (parent == nullptr) {
			displayQuery->clear();
		} else {
			displayQuery->add(parent);
		}
	}
}

Display* Game::getDisplay() {
	return displayQuery->isEmpty() ? (Display*)nullptr : displayQuery->peekLast();
}

bool Game::isMode(String mode) {
	return unbox<String>(Settings::get(u"mode"_s)).equalsIgnoreCase(mode);
}

void Game::quit() {
	running = false;
}

void Game::load(Array<String> args) {
	Initializer::parseArgs(args); // Parses the command line arguments
	initializeClasses();
	// Applying Game#debug first.

	new Load(true, true);                          // This loads basic saved preferences.
	MAX_FPS = unbox<int>(Settings::get(u"fps"_s)); // DO NOT put this above.

	input = new InputHandler(); // Before the mods, which add keys

	ResourcePackDisplay::initPacks();
	ResourcePackDisplay::reloadResources();

	Tiles::initTileList();
	initializeContentClasses();
	Biomes::initBiomeList();
	ContentMods::loadAll();
	SpriteAnimation::refreshAnimations();
	Renderer::spriteLinker->updateLinkedSheets();

	// Load the selected language.
	Initializer::createAndDisplayFrame();

	setDisplay(new TitleDisplay()); // Sets menu to the title screen.

	Renderer::initScreen();

	World::resetGame(); // "half"-starts a new game, to set up initial variables
	player->eid = 0;
	new Load(true, false); // This loads any saved preferences.

	// Update fullscreen frame if Updater.FULLSCREEN was updated previously
	if (Updater::FULLSCREEN) {
		Updater::updateFullscreen();
	}
}

void Game::main(Array<String> args) {
	load(args);

	ModsDisplay::showErrors();
	ModLoader::startAll();
	Initializer::launchWindow();
	// Actually start the game.
	Initializer::run();
	SaveWriter::waitUntilIdle();

	Logging::GAMEHANDLER->debug(box(u"Main game loop ended; Terminating application..."_s));
	System::exit(0);
}

} // namespace minicraft

#include "minicraft/mod/ModReload.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/level/ChunkGenerator.h"
#include "minicraft/level/Level.h"
#include "minicraft/mod/ContentMods.h"
#include "minicraft/multiplayer/Host.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/saveload/SaveWriter.h"
#include "minicraft/screen/LevelTransitionDisplay.h"
#include "minicraft/screen/LoadingDisplay.h"
#include "minicraft/screen/RemoteGameDisplay.h"
#include "minicraft/screen/TitleDisplay.h"
#include "minicraft/screen/WorldSelectDisplay.h"

namespace minicraft {

bool ModReload::isWorldOpen() {
	return Renderer::readyToRenderGameplay && Game::player != nullptr && Game::levels[Game::currentLevel] != nullptr;
}

bool ModReload::canRun() {
	Display* display = Game::getDisplay();
	if (instanceOf<LoadingDisplay>(display) || instanceOf<LevelTransitionDisplay>(display) || instanceOf<RemoteGameDisplay>(display)) {
		return false;
	}
	return !isWorldOpen() || (Game::player->health > 0 && !Game::player->isRemoved() && !Game::gameOver);
}

ModReload::Result ModReload::run(String id) {
	return ContentMods::reloadInterface(id) ? Result::Applied : run();
}

ModReload::Result ModReload::run() {
	if (!isWorldOpen()) {
		ContentMods::reloadAll();
		return Result::Applied;
	}
	if (ContentMods::applyInterfaces()) {
		return Result::Applied;
	}
	String world = WorldSelectDisplay::getWorldName();
	new Save(world, false);
	if (!SaveWriter::waitUntilSaved()) {
		return Result::SaveFailed; // `SaveWriter::poll` tells the player.
	}
	Host::stop();
	ChunkGenerator::waitUntilIdle(); // While the levels that wait for the chunks are still there
	Renderer::readyToRenderGameplay = false;
	Game::levels = newArray<Level*>(Game::levels.length);
	ContentMods::reloadAll();
	WorldSelectDisplay::setWorldName(world, true);
	Game::setDisplay(nullptr);
	Game::setDisplay(new TitleDisplay()); // Where the player is if the world cannot be opened
	Game::setDisplay(new LoadingDisplay());
	return Result::Reopening;
}

} // namespace minicraft

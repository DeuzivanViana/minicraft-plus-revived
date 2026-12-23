#include "dev/game/GameActions.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/level/Level.h"

namespace dev {

using namespace minicraft;

static ArrayList<Runnable*>* pending = nullptr;
static std::string lastError;

bool GameActions::isWorldOpen() {
	return Renderer::readyToRenderGameplay && Game::player != nullptr && Game::levels[Game::currentLevel] != nullptr
		   && Game::player->getLevel() != nullptr;
}

void GameActions::add(Runnable* action) {
	if (pending == nullptr)
		pending = new ArrayList<Runnable*>();
	pending->add(action);
}

void GameActions::runPending() {
	if (pending == nullptr || pending->isEmpty())
		return;
	ArrayList<Runnable*>* actions = pending;
	pending = nullptr;
	if (!isWorldOpen())
		return;
	for (Runnable* action : *actions) {
		try {
			lastError.clear();
			action->run();
		} catch (Throwable* error) {
			lastError = error->toString().toUtf8();
		}
	}
}

const std::string& GameActions::getLastError() {
	return lastError;
}

} // namespace dev

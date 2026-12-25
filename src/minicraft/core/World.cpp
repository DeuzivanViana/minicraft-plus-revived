#include "minicraft/core/World.h"

#include "minicraft/core/Action.h"
#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/furniture/Bed.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/level/Level.h"
#include "minicraft/mod/ModEvent.h"
#include "minicraft/mod/ModRules.h"
#include "minicraft/mod/WorldNotes.h"
#include "minicraft/multiplayer/Host.h"
#include "minicraft/saveload/Load.h"
#include "minicraft/screen/AchievementsDisplay.h"
#include "minicraft/screen/CraftingDisplay.h"
#include "minicraft/screen/LoadingDisplay.h"
#include "minicraft/screen/PlayerDeathDisplay.h"
#include "minicraft/screen/QuestsDisplay.h"
#include "minicraft/screen/SignDisplay.h"
#include "minicraft/screen/TutorialDisplayHandler.h"
#include "minicraft/screen/WorldGenDisplay.h"
#include "minicraft/screen/WorldSelectDisplay.h"
#include "minicraft/util/AdvancementElement.h"
#include "minicraft/util/Logging.h"

namespace minicraft {

Array<int> World::idxToDepth;
int World::minLevelDepth = 0;
int World::maxLevelDepth = 0;
int World::worldSize = 128;
int World::playerDeadTime = 0;
int World::pendingLevelChange = 0;
int64_t World::seed = 0;
Random* World::random = nullptr;
Action* World::onChangeAction = nullptr;
int64_t World::lastWorldExitTime = 0;
int64_t World::lastWorldEnterTime = 0;

void World::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Game::initClass();

	idxToDepth = Array<int> {-3, -2, -1, 0, 1, -4};

	{
		int min = 0;
		int max = 0;
		min = max = idxToDepth[0];
		for (int depth : idxToDepth) {
			if (depth < min) {
				min = depth;
			}
			if (depth > max) {
				max = depth;
			}
		}
		minLevelDepth = min;
		maxLevelDepth = max;
	}
}

World::World() {}

int World::lvlIdx(int depth) {
	if (depth > maxLevelDepth) {
		return lvlIdx(minLevelDepth);
	}
	if (depth < minLevelDepth) {
		return lvlIdx(maxLevelDepth);
	}

	if (depth == -4) {
		return 5;
	}

	return depth + 3;
}

void World::resetGame() {
	resetGame(true);
}

void World::resetGame(bool keepPlayer) {
	Logging::WORLD->debug(box(u"Resetting..."_s));
	playerDeadTime = 0;
	currentLevel = 3;
	Updater::asTick = 0;
	notifications->clear();

	// Adds a new player
	if (keepPlayer) {
		Player* previous = player;
		player = new Player(previous, input);
		if (previous != nullptr && previous->health <= 0 && ModRules::get().keepItems) {
			player->takeItems(previous);
		}
	} else {
		player = new Player(nullptr, input);
	}

	if (levels[currentLevel] == nullptr) {
		return;
	}

	// "shouldRespawn" is false on hardcore, or when making a new world.
	if (PlayerDeathDisplay::shouldRespawn) { // respawn, don't regenerate level.
		Level* level = levels[currentLevel];
		player->respawn(level);
		level->add(player); // Adds the player to the current level (always surface here)
	}
}

void World::initWorld() {
	// This is a full reset; everything.
	Logging::WORLD->debug(box(u"Resetting world..."_s));
	Host::forgetWorld();
	ModEvent::forgetWorld();
	WorldNotes::open(WorldSelectDisplay::hasLoadedWorld() ? Game::gameDir + u"/saves/"_s + WorldSelectDisplay::getWorldName() : nullptr);

	PlayerDeathDisplay::shouldRespawn = false;
	resetGame();
	player = new Player(nullptr, input);
	Bed::removePlayers();
	Updater::gameTime = 0;
	Updater::unsavedTicks = 0;
	Updater::gamespeed = 1;
	lastWorldEnterTime = System::currentTimeMillis();

	Updater::changeTimeOfDay(Updater::Time::Morning); // Resets tickCount; game starts in the day, so that it's nice and bright.
	gameOver = false;

	levels = newArray<Level*>(6);

	Updater::scoreTime = unbox<Integer>(Settings::get(u"scoretime"_s)) * 60 * Updater::normSpeed;

	LoadingDisplay::setPercentage(0); // This actually isn't necessary, I think; it's just in case.

	Logging::WORLD->trace(box(u"Initializing world non-client..."_s));

	Logging::WORLDNAMED = Logger::tag(u"World/"_s + WorldSelectDisplay::getWorldName().toUpperCase());

	if (WorldSelectDisplay::hasLoadedWorld()) {
		new Load(WorldSelectDisplay::getWorldName());
	} else {
		worldSize = unbox<Integer>(Settings::get(u"size"_s));

		seed = WorldGenDisplay::getSeed()->orElse((new Random())->nextLong());
		random = new Random(seed);

		float loadingInc = 100.0f / (maxLevelDepth - minLevelDepth + 1); // The .002 is for floating point errors, in case they occur.
		for (int i = maxLevelDepth; i >= minLevelDepth; i--) {
			// i = level depth; the array starts from the top because the parent level is used as a reference, so it should be constructed first. It is expected that the highest level will have a null parent.

			Logging::WORLD->trace(box(u"Generating level "_s + i + u"..."_s));

			LoadingDisplay::setMessage(Level::getDepthString(i), false);
			levels[lvlIdx(i)] =
				new Level(worldSize, worldSize, random->nextLong(), i, levels[lvlIdx(i + 1)], !WorldSelectDisplay::hasLoadedWorld());

			LoadingDisplay::progress(loadingInc);
		}

		Logging::WORLD->trace(box(u"Level generation complete."_s));

		Level* level = levels[currentLevel]; // Sets level to the current level (3; surface)
		Updater::pastDay1 = false;
		player->findStartPos(level, seed); // Finds the start level for the player
		level->add(player);
		QuestsDisplay::resetGameQuests();
		CraftingDisplay::resetRecipeUnlocks();
		TutorialDisplayHandler::reset(true);
		AdvancementElement::resetRecipeUnlockingElements();
		SignDisplay::resetSignTexts();
	}

	Renderer::readyToRenderGameplay = true;

	Renderer::signDisplayMenu = nullptr;

	PlayerDeathDisplay::shouldRespawn = true;

	Logging::WORLD->trace(box(u"World initialized."_s));
}

int64_t World::getWorldSeed() {
	return seed;
}

void World::setWorldSeed(int64_t seed) {
	World::seed = seed;
}

void World::scheduleLevelChange(int dir) {
	scheduleLevelChange(dir, (Action*)nullptr);
}

void World::scheduleLevelChange(int dir, Action* changeAction) {
	onChangeAction = changeAction;
	pendingLevelChange = dir;
}

void World::changeLevel(int dir) {
	if (onChangeAction != nullptr) {
		onChangeAction->act();
		onChangeAction = nullptr;
	}

	levels[currentLevel]->remove(player); // Removes the player from the current level.

	int nextLevel = currentLevel + dir;
	if (nextLevel <= -1) {
		nextLevel = levels.length - 1;
	} // Fix accidental level underflow
	if (nextLevel >= levels.length) {
		nextLevel = 0;
	} // Fix accidental level overflow
	Logging::WORLD->trace(u"Setting level from {} to {}"_s, Array<Object*> {box(currentLevel), box(nextLevel)});
	currentLevel = nextLevel;

	player->x = (player->x >> 4) * 16 + 8; // Sets the player's x coord (to center yourself on the stairs)
	player->y = (player->y >> 4) * 16 + 8; // Sets the player's y coord (to center yourself on the stairs)

	levels[currentLevel]->add(player); // Adds the player to the level.

	if (currentLevel == 0) {
		AchievementsDisplay::setAchievement(u"minicraft.achievement.lowest_caves"_s, true);
	} else if (currentLevel == 5) {
		AchievementsDisplay::setAchievement(u"minicraft.achievement.obsidian_dungeon"_s, true);
	}
}

void World::onWorldExits() {
	lastWorldExitTime = System::currentTimeMillis();
}

int64_t World::getLastWorldExitTime() {
	return lastWorldExitTime;
}

int64_t World::getLastWorldEnterTime() {
	return lastWorldEnterTime;
}

} // namespace minicraft

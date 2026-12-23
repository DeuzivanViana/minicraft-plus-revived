#include "dev/game/Creatures.h"

#include "dev/game/GameActions.h"

#include "minicraft/core/Game.h"
#include "minicraft/entity/furniture/Spawner.h"
#include "minicraft/entity/mob/AirWizard.h"
#include "minicraft/entity/mob/Cow.h"
#include "minicraft/entity/mob/Creeper.h"
#include "minicraft/entity/mob/Knight.h"
#include "minicraft/entity/mob/Pig.h"
#include "minicraft/entity/mob/Sheep.h"
#include "minicraft/entity/mob/Skeleton.h"
#include "minicraft/entity/mob/Slime.h"
#include "minicraft/entity/mob/Snake.h"
#include "minicraft/entity/mob/Zombie.h"
#include "minicraft/level/Level.h"

#include <iterator>

namespace dev {

using namespace minicraft;

const char* const Creatures::NAMES[] = {"Cow", "Pig", "Sheep", "Zombie", "Slime", "Creeper", "Skeleton", "Knight", "Snake", "Air Wizard"};
const int Creatures::COUNT = static_cast<int>(std::size(NAMES));

static MobAi* createMob(int creature, int level) {
	switch (creature) {
		case 0:
			return new Cow();
		case 1:
			return new Pig();
		case 2:
			return new Sheep();
		case 3:
			return new Zombie(level);
		case 4:
			return new Slime(level);
		case 5:
			return new Creeper(level);
		case 6:
			return new Skeleton(level);
		case 7:
			return new Knight(level);
		case 8:
			return new Snake(level);
		default:
			return new AirWizard(1);
	}
}

void Creatures::create(int creature, int level, int x, int y) {
	GameActions::run([=]() { Game::levels[Game::currentLevel]->add(createMob(creature, level), x, y); });
}

void Creatures::createSpawner(int creature, int level, int x, int y) {
	GameActions::run([=]() { Game::levels[Game::currentLevel]->add(new Spawner(createMob(creature, level)), x, y); });
}

} // namespace dev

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
#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/ContentMods.h"

namespace dev {

using namespace minicraft;

static const char* const NAMES[] = {"Cow", "Pig", "Sheep", "Zombie", "Slime", "Creeper", "Skeleton", "Knight", "Snake", "Air Wizard"};

ArrayList<String>* Creatures::getNames() {
	auto* names = new ArrayList<String>();
	for (const char* name : NAMES)
		names->add(String::fromUtf8(name));
	for (ContentMod* mod : *ContentMods::getAll()) {
		if (!mod->isLoaded())
			continue;
		for (ModCreature::Kind* kind : *mod->getCreatures())
			names->add(kind->name);
	}
	return names;
}

ModCreature::Kind* Creatures::findKind(String name) {
	for (ContentMod* mod : *ContentMods::getAll()) {
		if (!mod->isLoaded())
			continue;
		for (ModCreature::Kind* kind : *mod->getCreatures()) {
			if (kind->name == name)
				return kind;
		}
	}
	return nullptr;
}

MobAi* Creatures::createMob(String name, int level) {
	if (name == u"Cow"_s)
		return new Cow();
	if (name == u"Pig"_s)
		return new Pig();
	if (name == u"Sheep"_s)
		return new Sheep();
	if (name == u"Zombie"_s)
		return new Zombie(level);
	if (name == u"Slime"_s)
		return new Slime(level);
	if (name == u"Creeper"_s)
		return new Creeper(level);
	if (name == u"Skeleton"_s)
		return new Skeleton(level);
	if (name == u"Knight"_s)
		return new Knight(level);
	if (name == u"Snake"_s)
		return new Snake(level);
	if (name == u"Air Wizard"_s)
		return new AirWizard(1);
	ModCreature::Kind* kind = findKind(name);
	return kind == nullptr ? nullptr : new ModCreature(kind);
}

void Creatures::create(String name, int level, int x, int y) {
	GameActions::run([=]() {
		if (MobAi* mob = createMob(name, level))
			Game::levels[Game::currentLevel]->add(mob, x, y);
	});
}

void Creatures::createSpawner(String name, int level, int x, int y) {
	if (isOfMod(name))
		return;
	GameActions::run([=]() {
		if (MobAi* mob = createMob(name, level))
			Game::levels[Game::currentLevel]->add(new Spawner(mob), x, y);
	});
}

} // namespace dev

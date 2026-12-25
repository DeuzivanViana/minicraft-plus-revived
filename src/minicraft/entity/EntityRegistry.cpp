#include "minicraft/entity/EntityRegistry.h"

#include "minicraft/entity/Arrow.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/ItemEntity.h"
#include "minicraft/entity/furniture/Bed.h"
#include "minicraft/entity/furniture/Chest.h"
#include "minicraft/entity/furniture/Crafter.h"
#include "minicraft/entity/furniture/DeathChest.h"
#include "minicraft/entity/furniture/DungeonChest.h"
#include "minicraft/entity/furniture/KnightStatue.h"
#include "minicraft/entity/furniture/Lantern.h"
#include "minicraft/entity/furniture/Spawner.h"
#include "minicraft/entity/furniture/Tnt.h"
#include "minicraft/entity/mob/AirWizard.h"
#include "minicraft/entity/mob/Cow.h"
#include "minicraft/entity/mob/Creeper.h"
#include "minicraft/entity/mob/Knight.h"
#include "minicraft/entity/mob/ObsidianKnight.h"
#include "minicraft/entity/mob/Pig.h"
#include "minicraft/entity/mob/Sheep.h"
#include "minicraft/entity/mob/Skeleton.h"
#include "minicraft/entity/mob/Slime.h"
#include "minicraft/entity/mob/Snake.h"
#include "minicraft/entity/mob/Zombie.h"
#include "minicraft/entity/particle/FireParticle.h"
#include "minicraft/entity/particle/SmashParticle.h"
#include "minicraft/entity/particle/TextParticle.h"
#include "minicraft/entity/vehicle/Boat.h"
#include "minicraft/item/Items.h"
#include "minicraft/mod/ContentName.h"

namespace minicraft {

HashMap<String, Function<Integer, Entity*>*>* EntityRegistry::factories = nullptr;

/** Adds an entity of the game itself. */
template<class F> static void addVanilla(String name, F create) {
	EntityRegistry::add(name, lambda<Function<Integer, Entity*>>([=](Integer level) -> Entity* { return create(level); }));
}

void EntityRegistry::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	factories = new HashMap<String, Function<Integer, Entity*>*>();
	addVanilla(u"Player"_s, [](int level) -> Entity* { return nullptr; });
	addVanilla(u"RemotePlayer"_s, [](int level) -> Entity* { return nullptr; });
	addVanilla(u"Cow"_s, [](int level) -> Entity* { return new Cow(); });
	addVanilla(u"Sheep"_s, [](int level) -> Entity* { return new Sheep(); });
	addVanilla(u"Pig"_s, [](int level) -> Entity* { return new Pig(); });
	addVanilla(u"Zombie"_s, [](int level) -> Entity* { return new Zombie(level); });
	addVanilla(u"Slime"_s, [](int level) -> Entity* { return new Slime(level); });
	addVanilla(u"Creeper"_s, [](int level) -> Entity* { return new Creeper(level); });
	addVanilla(u"Skeleton"_s, [](int level) -> Entity* { return new Skeleton(level); });
	addVanilla(u"Knight"_s, [](int level) -> Entity* { return new Knight(level); });
	addVanilla(u"Snake"_s, [](int level) -> Entity* { return new Snake(level); });
	addVanilla(u"AirWizard"_s, [](int level) -> Entity* { return level > 1 ? nullptr : new AirWizard(); });
	addVanilla(u"Spawner"_s, [](int level) -> Entity* { return new Spawner(new Zombie(1)); });
	addVanilla(u"Workbench"_s, [](int level) -> Entity* { return new Crafter(Crafter::Type::Workbench); });
	addVanilla(u"Chest"_s, [](int level) -> Entity* { return new Chest(); });
	addVanilla(u"DeathChest"_s, [](int level) -> Entity* { return new DeathChest(); });
	addVanilla(u"DungeonChest"_s, [](int level) -> Entity* { return new DungeonChest((Random*)nullptr); });
	addVanilla(u"Anvil"_s, [](int level) -> Entity* { return new Crafter(Crafter::Type::Anvil); });
	addVanilla(u"Enchanter"_s, [](int level) -> Entity* { return new Crafter(Crafter::Type::Enchanter); });
	addVanilla(u"Loom"_s, [](int level) -> Entity* { return new Crafter(Crafter::Type::Loom); });
	addVanilla(u"Furnace"_s, [](int level) -> Entity* { return new Crafter(Crafter::Type::Furnace); });
	addVanilla(u"Oven"_s, [](int level) -> Entity* { return new Crafter(Crafter::Type::Oven); });
	addVanilla(u"Bed"_s, [](int level) -> Entity* { return new Bed(); });
	addVanilla(u"Tnt"_s, [](int level) -> Entity* { return new Tnt(); });
	addVanilla(u"Lantern"_s, [](int level) -> Entity* { return new Lantern(Lantern::Type::NORM); });
	addVanilla(u"Arrow"_s, [](int level) -> Entity* { return new Arrow(new Skeleton(0), 0, 0, Direction::NONE, 0); });
	addVanilla(u"ItemEntity"_s, [](int level) -> Entity* { return new ItemEntity(Items::get(u"unknown"_s), 0, 0); });
	addVanilla(u"FireParticle"_s, [](int level) -> Entity* { return new FireParticle(0, 0); });
	addVanilla(u"SmashParticle"_s, [](int level) -> Entity* { return new SmashParticle(0, 0); });
	addVanilla(u"TextParticle"_s, [](int level) -> Entity* { return new TextParticle(u""_s, 0, 0, 0); });
	addVanilla(u"KnightStatue"_s, [](int level) -> Entity* { return new KnightStatue(0); });
	addVanilla(u"ObsidianKnight"_s, [](int level) -> Entity* { return new ObsidianKnight(0); });
	addVanilla(u"DyeVat"_s, [](int level) -> Entity* { return new Crafter(Crafter::Type::DyeVat); });
	addVanilla(u"Boat"_s, [](int level) -> Entity* { return new Boat(Direction::NONE); });
}

void EntityRegistry::add(String name, Function<Integer, Entity*>* factory) {
	if (factories->containsKey(name) || (name.contains(u"/"_s) && !ContentName::isFromMod(name))) {
		throw new IllegalArgumentException(u"The name of the entity is invalid or already used: "_s + name);
	}
	factories->put(name, factory);
}

void EntityRegistry::removeMods() {
	for (String name : *new ArrayList<String>(factories->keySet())) {
		if (ContentName::isFromMod(name)) {
			factories->remove(name);
		}
	}
}

bool EntityRegistry::contains(String name) {
	return factories->containsKey(name);
}

Entity* EntityRegistry::create(String name, int mobLevel) {
	Function<Integer, Entity*>* factory = factories->get(name);
	return factory == nullptr ? nullptr : factory->apply(Integer(mobLevel));
}

} // namespace minicraft

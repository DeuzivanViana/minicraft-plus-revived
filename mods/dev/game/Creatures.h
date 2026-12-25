#pragma once

#include "minicraft/mod/ModCreature.h"

namespace dev {

/** The creatures that the editor can create: those of the game, then those of mods. */
class Creatures {
public:
	static minicraft::ArrayList<minicraft::String>* getNames();
	/** Whether a mod adds it. Such creatures have no strength and no spawner. */
	static bool isOfMod(minicraft::String name) { return findKind(name) != nullptr; }

	/** Creates a creature on the current level. The level of peaceful creatures is ignored. */
	static void create(minicraft::String name, int level, int x, int y);
	/** Creates a block that keeps creating a creature. */
	static void createSpawner(minicraft::String name, int level, int x, int y);

private:
	static minicraft::ModCreature::Kind* findKind(minicraft::String name);
	/** Null if no creature has this name, such as after its mod was turned off. */
	static minicraft::MobAi* createMob(minicraft::String name, int level);
};

} // namespace dev

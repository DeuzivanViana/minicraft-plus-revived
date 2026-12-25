#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Entity;

/** Creates the entities of a save from their names. The names are case sensitive. */
class EntityRegistry : public Object {
	static HashMap<String, Function<Integer, Entity*>*>* factories;

public:
	/** Adds a kind of entity. The factory gets the level of the mob, and may return null to leave the entity out. */
	static void add(String name, Function<Integer, Entity*>* factory);
	/** Forgets the kinds of mods. */
	static void removeMods();
	static bool contains(String name);
	static Set<String>* getNames() { return factories->keySet(); }
	/** Creates an entity that is not in a world yet. Returns null if the name is unknown. */
	static Entity* create(String name, int mobLevel);

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft

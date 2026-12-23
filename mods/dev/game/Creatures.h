#pragma once

namespace dev {

/** The creatures that the menu can create. */
class Creatures {
public:
	static const char* const NAMES[];
	static const int COUNT;

	/** Creates a creature on the current level. The level of peaceful creatures is ignored. */
	static void create(int creature, int level, int x, int y);
	/** Creates a block that keeps creating a creature. */
	static void createSpawner(int creature, int level, int x, int y);
};

} // namespace dev

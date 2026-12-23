#pragma once

#include "dev/Runtime.h"

namespace minicraft {
class Entity;
class Level;
} // namespace minicraft

namespace dev {

/** The entity or block that the inspector shows. */
class Selection : public Object {
	minicraft::Entity* entity = nullptr;
	minicraft::Level* tileLevel = nullptr;

public:
	int tileX = 0, tileY = 0;

	void select(minicraft::Entity* newEntity);
	void selectTile(int x, int y);
	/** Returns the selected entity, or null if there is none or it left the current level. */
	minicraft::Entity* getEntity();
	/** Returns whether a block of the current level is selected. */
	bool hasTile();
};

} // namespace dev

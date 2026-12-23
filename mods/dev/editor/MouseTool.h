#pragma once

#include "dev/Runtime.h"

namespace minicraft {
class Entity;
class Tile;
} // namespace minicraft

namespace dev {

class Selection;
class WorldView;

/** What the mouse does over the game. */
class MouseTool : public Object {
public:
	enum Mode { SELECT, PAINT, RECTANGLE, CREATE, TELEPORT };

	int mode = SELECT;
	minicraft::Tile* tile = nullptr; // The block that is placed
	int brushRadius = 0;             // In blocks
	int creature = 0;                // Its index in `Creatures`
	int creatureLevel = 1;

	void drawChoice();
	/** Follows the mouse over the world. */
	void update(WorldView* view, Selection* selection);

private:
	int startX = 0, startY = 0; // The block where the button was pressed
	int lastX = 0, lastY = 0;   // The last block that was painted
	bool active = false;        // The button was pressed over the world and is still held
	int grabX = 0, grabY = 0;   // From the entity to the mouse
	minicraft::Entity* dragged = nullptr;

	void select(Selection* selection, int x, int y);
};

} // namespace dev

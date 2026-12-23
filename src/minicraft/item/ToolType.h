#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class ToolType : public Enum {
public:
	/** The ordinals of the constants, to be used in switch statements. */
	enum Ordinal {
		ORD_Shovel,
		ORD_Hoe,
		ORD_Sword,
		ORD_Pickaxe,
		ORD_Axe,
		ORD_Bow,
		ORD_Claymore,
		ORD_Shears,
	};

	static ToolType* Shovel;
	static ToolType* Hoe;
	static ToolType* Sword;
	static ToolType* Pickaxe;
	static ToolType* Axe;
	static ToolType* Bow;
	static ToolType* Claymore;
	static ToolType* Shears;

	static Array<ToolType*> values();
	static ToolType* valueOf(String name);

	int xPos = 0; // X Position of origin
	int yPos = 0; // Y position of origin
	int durability = 0;
	bool noLevel = false;

	/**
	 * Create a tool with four levels: wood, stone, iron, gold, and gem.
	 * All these levels are added automatically but sprites have to be added manually.
	 * Uses line 14 in the item spritesheet.
	 * @param xPos X position of the starting sprite in the spritesheet.
	 * @param dur Durabiltity of the tool.
	 */
	ToolType(String enumName, int enumOrdinal, int xPos, int dur);

	/**
	 * Create a tool without a specified level.
	 * Uses line 13 in the items spritesheet.
	 * @param xPos X position of the sprite in the spritesheet.
	 * @param dur Durabiltity of the tool.
	 * @param noLevel If the tool has only one level.
	 */
	ToolType(String enumName, int enumOrdinal, int xPos, int dur, bool noLevel);

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft

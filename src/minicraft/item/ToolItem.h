#pragma once

#include "minicraft/item/Item.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Entity;
class ToolType;

class ToolItem : public Item {
public:
	static ArrayList<Item*>* getAllInstances();

private:
	Random* random = nullptr;

public:
	static Array<String> LEVEL_NAMES; // The names of the different levels. A later level means a stronger tool.
	ToolType* type = nullptr;         // Type of tool (Sword, hoe, axe, pickaxe, shovel)
	int level = 0;                    // Level of said tool
	int dur = 0;                      // The durability of the tool

private:
	int damage = 0; // The damage of the tool
	static String getSpriteName(String typeName, String level);

public:
	/**
	 * Tool Item, requires a tool type (ToolType.Sword, ToolType.Axe, ToolType.Hoe, etc) and a level (0 = wood, 2 = iron, 4 = gem, etc)
	 */
	ToolItem(ToolType* type, int level);
	explicit ToolItem(ToolType* type);

	/**
	 * Gets the name of this tool (and it's type) as a display string.
	 */
	String getDisplayName() override;
	bool isDepleted() override;

	/**
	 * You can attack mobs with tools.
	 */
	bool canAttack() override;
	bool payDurability();
	int getDamage();

	/**
	 * Gets the attack damage bonus from an item/tool (sword/axe)
	 */
	int getAttackDamageBonus(Entity* e);
	String getData() override;

	/**
	 * Sees if this item equals another.
	 */
	bool equals(Item* item) override;
	int hashCode() override;
	ToolItem* copy() override;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft

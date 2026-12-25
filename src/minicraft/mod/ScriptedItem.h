#pragma once

#include "minicraft/item/StackableItem.h"
#include "minicraft/item/ToolItem.h"

namespace minicraft {

class ModScripts;

/** The script of a kind of item. Without functions, the item is as if it had none. */
struct ItemScript {
	ModScripts* scripts = nullptr;
	String name = nullptr;

	/** Tells the script that a player uses the item. Returns whether that costs something. */
	bool use(Item* item, Player* player) const;
	void hit(Item* item, Player* player, Mob* target, int damage) const;
};

/** A material that does something when it is used. */
class ScriptedItem : public StackableItem {
	ItemScript script;

public:
	ScriptedItem(String name, SpriteLinker::LinkedSprite* sprite, int count, ItemScript script) : StackableItem(name, sprite, count), script(script) {}
	bool interactsWithWorld() override { return false; }
	bool interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) override;
	ScriptedItem* copy() override { return new ScriptedItem(getName(), sprite, count, script); }
	using StackableItem::interactOn;
};

/** A tool that does something more than a tool of the game. */
class ScriptedTool : public ToolItem {
	ItemScript script;

public:
	ScriptedTool(String name, SpriteLinker::LinkedSprite* sprite, ToolType* type, int level, int durability, int extraAttack, ItemScript script)
		: ToolItem(name, sprite, type, level, durability, extraAttack), script(script) {}
	void onSwing(Player* player) override;
	void onHit(Player* player, Mob* target, int damage) override;
	ScriptedTool* copy() override;
};

} // namespace minicraft

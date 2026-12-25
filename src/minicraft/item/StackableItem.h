#pragma once

#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "runtime/Runtime.h"

namespace minicraft {

// Some items are direct instances of this class; those instances are the true "items", like stone, wood, wheat, or coal; you can't do anything with them besides use them to make something else.
class StackableItem : public Item {
public:
	static ArrayList<Item*>* getAllInstances();
	int count = 0;
	int maxCount = 100;
	StackableItem(String name, SpriteLinker::LinkedSprite* sprite);
	StackableItem(String name, SpriteLinker::LinkedSprite* sprite, int count);
	virtual bool stacksWith(Item* other);

protected:
	// This is used by (most) subclasses, to standardize the count decrement behavior. This is not the normal interactOn method.
	bool interactOn(bool subClassSuccess);

public:
	/**
	 * Called to determine if this item should be removed from an inventory.
	 */
	bool isDepleted() override;
	StackableItem* copy() override;
	String toString() override;
	String getData() override;
	String getDisplayName() override;
	using Item::interactOn;
};

} // namespace minicraft

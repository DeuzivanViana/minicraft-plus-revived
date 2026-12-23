#pragma once

#include "minicraft/screen/entry/ListEntry.h"
#include "runtime/Runtime.h"

namespace minicraft {

class InputHandler;
class Item;
class Screen;

class ItemEntry : public ListEntry {
public:
	static Array<ItemEntry*> useItems(List<Item*>* items);

private:
	Item* item = nullptr;

public:
	explicit ItemEntry(Item* i);
	Item* getItem();
	void tick(InputHandler* input) override;
	void render(Screen* screen, int x, int y, bool isSelected) override;

	// If you add to the length of the string, and therefore the width of the entry, then it will actually move the entry RIGHT in the inventory, instead of the intended left, because it is auto-positioned to the left side.
	String toString() override;
	using ListEntry::render;
};

} // namespace minicraft

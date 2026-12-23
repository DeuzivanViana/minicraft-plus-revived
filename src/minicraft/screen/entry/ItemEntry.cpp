#include "minicraft/screen/entry/ItemEntry.h"

#include "minicraft/core/io/InputHandler.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/item/Item.h"

namespace minicraft {

Array<ItemEntry*> ItemEntry::useItems(List<Item*>* items) {
	Array<ItemEntry*> entries = newArray<ItemEntry*>(items->size());
	for (int i = 0; i < items->size(); i++) {
		entries[i] = new ItemEntry(items->get(i));
	}
	return entries;
}

ItemEntry::ItemEntry(Item* i) {
	this->item = i;
}

Item* ItemEntry::getItem() {
	return item;
}

void ItemEntry::tick(InputHandler* input) {}

void ItemEntry::render(Screen* screen, int x, int y, bool isSelected) {
	ListEntry::render(screen, x, y, true);
	screen->render(x, y, item->sprite);
}

String ItemEntry::toString() {
	return item->getDisplayName();
}

} // namespace minicraft

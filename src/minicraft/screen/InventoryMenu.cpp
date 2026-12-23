#include "minicraft/screen/InventoryMenu.h"

#include "minicraft/core/Action.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/StackableItem.h"
#include "minicraft/level/Level.h"
#include "minicraft/screen/ItemListMenu.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/entry/ItemEntry.h"
#include "minicraft/screen/entry/ListEntry.h"

namespace minicraft {

InventoryMenu::InventoryMenu(Entity* holder, Inventory* inv, String title, RelPos* entryPos, Action* onStackUpdateListener)
	: InventoryMenu(holder, inv, title, entryPos, false, onStackUpdateListener) {}

InventoryMenu::InventoryMenu(Entity* holder, Inventory* inv, String title, RelPos* entryPos, bool creativeInv)
	: InventoryMenu(holder, inv, title, entryPos, creativeInv, (Action*)nullptr) {}

InventoryMenu::InventoryMenu(
	Entity* holder, Inventory* inv, String title, RelPos* entryPos, bool creativeInv, Action* onStackUpdateListener)
	: ItemListMenu(ItemListMenu::getBuilder(entryPos), ItemEntry::useItems(inv->getItems()), title) {
	this->inv = inv;
	this->holder = holder;
	this->title = title;
	this->entryPos = entryPos;
	this->creativeInv = creativeInv;
	this->onStackUpdateListener = onStackUpdateListener;
}

InventoryMenu::InventoryMenu(InventoryMenu* model)
	: ItemListMenu(ItemListMenu::getBuilder(model->entryPos), ItemEntry::useItems(model->inv->getItems()), model->title) {
	this->inv = model->inv;
	this->holder = model->holder;
	this->creativeInv = model->creativeInv;
	this->title = model->title;
	this->entryPos = model->entryPos;
	this->onStackUpdateListener = model->onStackUpdateListener;
	setSelection(model->getSelection());
}

void InventoryMenu::tick(InputHandler* input) {
	ItemListMenu::tick(input);

	bool dropOne = input->inputPressed(u"drop-one"_s);

	if (getNumOptions() > 0 && (dropOne || input->inputPressed(u"drop-stack"_s))) {
		ItemEntry* entry = (cast<ItemEntry>(getCurEntry()));
		if (entry == nullptr) {
			return;
		}
		Item* invItem = entry->getItem();
		Item* drop = invItem->copy();

		if (!creativeInv) {
			if (!dropOne || !(instanceOf<StackableItem>(drop)) || cast<StackableItem>(drop)->count <= 1) {
				// drop the whole item.
				removeSelectedEntry();
			} else {
				// just drop one from the stack
				cast<StackableItem>(drop)->count = 1;
				cast<StackableItem>(invItem)->count--;
			}

			if (onStackUpdateListener != nullptr) {
				onStackUpdateListener->act();
			}
		}

		if (holder->getLevel() != nullptr) {
			holder->getLevel()->dropItem(holder->x, holder->y, drop);
		}
	}
}

void InventoryMenu::removeSelectedEntry() {
	inv->remove(getSelection());
	ItemListMenu::removeSelectedEntry();
}

} // namespace minicraft

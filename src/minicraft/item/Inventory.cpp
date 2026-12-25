#include "minicraft/item/Inventory.h"

#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/PowerGloveItem.h"
#include "minicraft/item/StackableItem.h"
#include "minicraft/util/Logging.h"

namespace minicraft {

Inventory::Inventory() {
	items = new ArrayList<Item*>();
}

int Inventory::getMaxSlots() {
	return maxItem;
}

List<Item*>* Inventory::getItems() {
	return new ArrayList<Item*>(items);
}

void Inventory::clearInv() {
	items->clear();
}

int Inventory::invSize() {
	return items->size();
}

Item* Inventory::get(int idx) {
	return items->get(idx);
}

Item* Inventory::remove(int idx) {
	return items->remove(idx);
}

void Inventory::swap(int first, int second) {
	Item* item = items->get(first);
	items->set(first, items->get(second));
	items->set(second, item);
}

void Inventory::move(int from, int to) {
	items->add(to, items->remove(from));
}

void Inventory::sort(Comparator<Item*>* order) {
	items->sort(order);
}

List<Item*>* Inventory::add(Item* item, int num) {
	ArrayList<Item*>* remaining = new ArrayList<Item*>();
	for (int i = 0; i < num; i++) {
		Item* remain = add(item->copy());
		if (remain != nullptr) {
			remaining->add(remain);
		}
	}
	return remaining;
}

Item* Inventory::add(Item* item) {
	if (item == nullptr) {
		return nullptr;
	}
	// Do not add to inventory if it is a PowerGlove
	if (instanceOf<PowerGloveItem>(item)) {
		Logging::INVENTORY->warn(u"Tried to add power glove to inventory. stack trace:"_s, Array<Object*> {new Exception()});
		return nullptr;
	}

	if (instanceOf<StackableItem>(item)) {                 // If the item is a item...
		StackableItem* toTake = cast<StackableItem>(item); // ...convert it into a StackableItem object.
		for (Item* value : *items) {
			if (toTake->stacksWith(value)) {
				StackableItem* stack = cast<StackableItem>(value);
				if (!unlimited) {
					if (stack->count < stack->maxCount) {
						int r = stack->maxCount - stack->count;
						if (r >= toTake->count) {
							// Matching implies that the other item is stackable, too.
							stack->count += toTake->count;
							return nullptr;
						} else {
							toTake->count -= r;
							stack->count += r;
						}
					}
				} else {
					stack->count += toTake->count;
					return nullptr;
				}
			}
		}

		if (!unlimited) {
			if (items->size() < maxItem) {
				while (toTake->count > 0) {
					if (items->size() == maxItem) {
						return toTake;
					}
					StackableItem* adding = toTake->copy();
					adding->count = Math::min(toTake->count, toTake->maxCount);
					items->add(adding); // Add the item to the items list
					toTake->count -= adding->count;
				}
				return nullptr;
			} else {
				return toTake;
			}
		} else {
			items->add(toTake);
			return nullptr;
		}
	}

	if (!unlimited) {
		if (items->size() < maxItem) {
			items->add(item); // Add the item to the items list
			return nullptr;
		} else {
			return item;
		}
	} else {
		items->add(item);
		return nullptr;
	}
}

int Inventory::removeFromStack(StackableItem* given, int count) {
	int removed = 0; // To keep track of amount removed.
	for (int i = 0; i < items->size(); i++) {
		if (!(instanceOf<StackableItem>(items->get(i)))) {
			continue;
		}
		StackableItem* curItem = cast<StackableItem>(items->get(i));
		if (!curItem->stacksWith(given)) {
			continue;
		} // Can't do equals, becuase that includes the stack size.
		// equals; and current item is stackable.
		int amountRemoving = Math::min(
			count - removed, curItem->count); // This is the number of items that are being removed from the stack this run-through.
		curItem->count -= amountRemoving;
		if (curItem->count == 0) { // Remove the item from the inventory if its stack is empty.
			remove(i);
			i--;
		}
		removed += amountRemoving;
		if (removed == count) {
			break;
		}
		if (removed > count) { // Just in case...
			Logging::INVENTORY->info(box(u"SCREW UP while removing items from stack: "_s + (removed - count) + u" too many."_s));
			break;
		}
		// If not all have been removed, look for another stack.
	}

	if (removed < count) {
		Logging::INVENTORY->info(box(u"Inventory: could not remove all items; "_s + (count - removed) + u" left."_s));
	}
	return removed;
}

void Inventory::removeItem(Item* i) {
	//if (Game.debug) System.out.println("original item: " + i);
	if (instanceOf<StackableItem>(i)) {
		removeItems(i->copy(), cast<StackableItem>(i)->count);
	} else {
		removeItems(i->copy(), 1);
	}
}

void Inventory::removeItems(Item* given, int count) {
	if (instanceOf<StackableItem>(given)) {
		count -= removeFromStack(cast<StackableItem>(given), count);
	} else {
		for (int i = 0; i < items->size(); i++) {
			Item* curItem = items->get(i);
			if (curItem->equals(given)) {
				remove(i);
				count--;
				if (count == 0) {
					break;
				}
			}
		}
	}

	if (count > 0) {
		Logging::INVENTORY->warn(
			box(u"Could not remove "_s + count + u" "_s + given + (count > 1 ? u"s"_s : u""_s) + u" from inventory"_s));
	}
}

int Inventory::count(Item* given) {
	if (given == nullptr) {
		return 0;
	} // null requests get no items. :)

	int found = 0; // Initialize counting var
	// Assign current item
	for (Item* curItem : *items) { // Loop though items in inv
		// If the item can be a stack...
		if (instanceOf<StackableItem>(curItem) && cast<StackableItem>(curItem)->stacksWith(given)) {
			found += cast<StackableItem>(curItem)->count;
		} else if (curItem->equals(given)) {
			// Add however many items are in the stack.

			found++;
		} // Otherwise, just add 1 to the found count.
	}

	return found;
}

String Inventory::getItemData() {
	StringBuilder* itemdata = new StringBuilder();
	for (Item* i : *items) {
		itemdata->append(i->getData())->append(u":"_s);
	}

	if (itemdata->length() > 0) {
		itemdata = new StringBuilder(itemdata->substring(0, itemdata->length() - 1));
	} // Remove extra ",".

	return itemdata->toString();
}

void Inventory::updateInv(String items) {
	clearInv();

	if (items.length() == 0) {
		return;
	} // There are no items to add.

	for (String item : items.split(u":"_s)) {
		// This still generates a 1-item array when "items" is blank... [""].
		add(Items::get(item));
	}
}

void Inventory::tryAdd(Random* random, int chance, Item* item, int num, bool allOrNothing) {
	if (!allOrNothing || random->nextInt(chance) == 0) {
		for (int i = 0; i < num; i++) {
			if (allOrNothing || random->nextInt(chance) == 0) {
				add(item->copy());
			}
		}
	}
}

void Inventory::tryAdd(Random* random, int chance, Item* item, int num) {
	if (item == nullptr) {
		return;
	}
	if (instanceOf<StackableItem>(item)) {
		cast<StackableItem>(item)->count *= num;
		tryAdd(random, chance, item, 1, true);
	} else {
		tryAdd(random, chance, item, num, false);
	}
}

} // namespace minicraft

#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Item;
class StackableItem;

class Inventory : public Object {
public:
	Inventory();

private:
	List<Item*>* items = nullptr; // The list of items that is in the inventory.

protected:
	int maxItem = 27;
	bool unlimited = false;

public:
	int getMaxSlots();

	/**
	 * Returns all the items which are in this inventory.
	 * @return ArrayList containing all the items in the inventory.
	 */
	List<Item*>* getItems();
	virtual void clearInv();
	int invSize();

	/**
	 * Get one item in this inventory.
	 * @param idx The index of the item in the inventory's item array.
	 * @return The specified item.
	 */
	Item* get(int idx);

	/**
	 * Remove an item in this inventory.
	 * @param idx The index of the item in the inventory's item array.
	 * @return The removed item.
	 */
	virtual Item* remove(int idx);

	/** Exchanges the places of two items. */
	void swap(int first, int second);
	/** Moves an item to another place, and those between them by one. */
	void move(int from, int to);
	/** Sorts the items. Those that are equal keep their order. */
	void sort(Comparator<Item*>* order);

	/**
	 * Adds several copies of the same item to the end of the inventory.
	 * @param item Item to be added.
	 * @param num Amount of items to add.
	 * @return the remaining item not being added; empty if whole stack of items has been added successfully
	 */
	List<Item*>* add(Item* item, int num);

	/**
	 * Adds an item at the end of the inventory.
	 * @param item Item to be added.
	 * @return the remaining item not being added; `null` if whole stack of items has been added successfully
	 */
	virtual Item* add(Item* item);

private:
	/**
	 * Removes items from your inventory; looks for stacks, and removes from each until reached count. returns amount removed.
	 */
	int removeFromStack(StackableItem* given, int count);

public:
	/**
	 * Removes the item from the inventory entirely, whether it's a stack, or a lone item.
	 */
	void removeItem(Item* i);

	/**
	 * Removes items from this inventory. Note, if passed a stackable item, this will only remove a max of count from the stack.
	 * @param given Item to remove.
	 * @param count Max amount of the item to remove.
	 */
	virtual void removeItems(Item* given, int count);

	/**
	 * Returns the how many of an item you have in the inventory.
	 */
	int count(Item* given);

	/**
	 * Generates a string representation of all the items in the inventory which can be sent
	 * over the network.
	 * @return String representation of all the items in the inventory.
	 */
	String getItemData();

	/**
	 * Replaces all the items in the inventory with the items in the string.
	 * @param items String representation of an inventory.
	 */
	virtual void updateInv(String items);

	/**
	 * Tries to add an item to the inventory.
	 * @param random The `Random` number generator.
	 * @param chance Chance for the item to be added.
	 * @param item Item to be added.
	 * @param num How many of the item.
	 * @param allOrNothing if true, either all items will be added or none, if false its possible to add
	 * 	between 0-num items.
	 */
	void tryAdd(Random* random, int chance, Item* item, int num, bool allOrNothing);
	void tryAdd(Random* random, int chance, Item* item, int num);
};

} // namespace minicraft

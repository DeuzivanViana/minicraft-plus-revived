#pragma once

#include "minicraft/item/Inventory.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Item;

class Items : public Object {
public:
	class CreativeModeInventory;

private:
	// I've checked -- this is only used for making the creative inventory, and in Load.java.
	// ...well, that used to be true...

	/**
	 * Ok, so here's the actual big idea:
	 * <p>
	 * This class is meant to define all the different kinds of items in minicraft. Item(Type).java might be what maps the different item sprites in the spritesheet to a name, but it doesn't really define anything final. This class has all the items you could possibly have, and every form of them, more or less.
	 * <p>
	 * If you want to access one of those items, you do it through this class, by calling get("item name"); casing does not matter.
	 */
	static ArrayList<Item*>* items;
	/** The items by their names in upper case, for a fast search. */
	static HashMap<String, Item*>* itemsByName;
	static void addVanilla(Item* i);
	static void addAll(ArrayList<Item*>* items);

public:
	static ArrayList<Item*>* getAll();

	/** Adds an item of a mod. */
	static void add(Item* item);
	/** Forgets the items of mods. */
	static void removeMods();
	/** Whether there is an item with this name, in any case. */
	static bool contains(String name);

	/**
	 * fetches an item from the list given its name.
	 */
	static Item* get(String name);
	static Item* get(String name, bool allowNull);
	static Item* arrowItem;
	static int getCount(Item* item);
	static Items::CreativeModeInventory* getCreativeModeInventory();
	class CreativeModeInventory : public Inventory {
	public:
		CreativeModeInventory();
	};

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft

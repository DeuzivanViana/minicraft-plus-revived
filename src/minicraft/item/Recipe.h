#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Item;
class Player;

class Recipe : public Object {
	TreeMap<String, Integer>* costs = nullptr; // A list of costs for the recipe
	String product;                            // The result item of the recipe
	int amount = 0;
	bool canCraft = false; // Checks if the player can craft the recipe

public:
	bool alwaysUnlocked = false; // Whether players know it from the start, like the recipes of mods

	Recipe(String createdItem, Array<String> reqItems);
	Item* getProduct();
	Map<String, Integer>* getCosts();
	int getAmount();
	bool getCanCraft();
	bool checkCanCraft(Player* player);

private:
	/**
	 * Checks if the player can craft the recipe
	 */
	bool getCanCraft(Player* player);

public:
	// (WAS) abstract method given to the sub-recipe classes.
	bool craft(Player* player);
	bool equals(Object* obj) override;
	int hashCode() override;
	String toString() override;
};

} // namespace minicraft

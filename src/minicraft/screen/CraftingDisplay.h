#pragma once

#include "minicraft/screen/Display.h"
#include "minicraft/screen/Menu.h"
#include "runtime/Runtime.h"

namespace minicraft {

class InputHandler;
class ItemListing;
class OnScreenKeyboardMenu;
class Player;
class Recipe;
class RecipeMenu;
class Screen;

class CraftingDisplay : public Display {
	Player* player = nullptr;
	String title;
	Array<Recipe*> recipes;
	List<Recipe*>* availableRecipes = nullptr;
	RecipeMenu* recipeMenu = nullptr;
	Menu::Builder* itemCountMenu = nullptr;
	Menu::Builder* costsMenu = nullptr;
	bool isPersonalCrafter = false;
	static HashSet<Recipe*>* unlockedRecipes;

public:
	CraftingDisplay(List<Recipe*>* recipes, String title, Player* player);
	CraftingDisplay(List<Recipe*>* recipes, String title, Player* player, bool isPersonal);

private:
	void refreshDisplayRecipes();
	void refreshData();
	int getCurItemCount();
	Array<ItemListing*> getCurItemCosts();

public:
	OnScreenKeyboardMenu* onScreenKeyboardMenu = nullptr;
	void render(Screen* screen) override;
	void tick(InputHandler* input) override;

private:
	static void refreshInstanceIfNeeded();

public:
	static void resetRecipeUnlocks();
	static void unlockRecipe(Recipe* recipe);
	static Set<Recipe*>* getUnlockedRecipes();
	static void loadUnlockedRecipes(Collection<Recipe*>* recipes);

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft

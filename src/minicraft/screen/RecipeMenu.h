#pragma once

#include "minicraft/screen/ItemListMenu.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Player;
class Recipe;
class RecipeEntry;

class RecipeMenu : public ItemListMenu {
	static Array<RecipeEntry*> getAndSortRecipes(List<Recipe*>* recipes, Player* player);

public:
	RecipeMenu(List<Recipe*>* recipes, String title, Player* player);
};

} // namespace minicraft

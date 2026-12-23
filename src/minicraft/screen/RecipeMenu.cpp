#include "minicraft/screen/RecipeMenu.h"

#include "minicraft/entity/mob/Player.h"
#include "minicraft/item/Recipe.h"
#include "minicraft/screen/entry/RecipeEntry.h"

namespace minicraft {

Array<RecipeEntry*> RecipeMenu::getAndSortRecipes(List<Recipe*>* recipes, Player* player) {
	recipes->sort(lambda<Comparator<Recipe*>>([=](Recipe* r1, Recipe* r2) -> int {
		bool craft1 = r1->checkCanCraft(player);
		bool craft2 = r2->checkCanCraft(player);
		if (craft1 == craft2) {
			return 0;
		}
		if (craft1) {
			return -1;
		}
		if (craft2) {
			return 1;
		}

		return 0; // should never actually be reached
	}));

	return RecipeEntry::useRecipes(recipes);
}

RecipeMenu::RecipeMenu(List<Recipe*>* recipes, String title, Player* player)
	: ItemListMenu(arrayCast<ItemEntry*>(getAndSortRecipes(recipes, player)), title) {}

} // namespace minicraft

#include "minicraft/screen/entry/RecipeEntry.h"

#include "minicraft/core/io/InputHandler.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Recipe.h"

namespace minicraft {

Array<RecipeEntry*> RecipeEntry::useRecipes(List<Recipe*>* recipes) {
	Array<RecipeEntry*> entries = newArray<RecipeEntry*>(recipes->size());
	for (int i = 0; i < recipes->size(); i++) {
		entries[i] = new RecipeEntry(recipes->get(i));
	}
	return entries;
}

RecipeEntry::RecipeEntry(Recipe* r) : ItemEntry(r->getProduct()) {
	this->recipe = r;
}

void RecipeEntry::tick(InputHandler* input) {}

void RecipeEntry::render(Screen* screen, int x, int y, bool isSelected) {
	if (isVisible()) {
		Font::draw(toString(), screen, x, y, recipe->getCanCraft() ? COL_SLCT : COL_UNSLCT);
		screen->render(x, y, getItem()->sprite);
	}
}

String RecipeEntry::toString() {
	return ItemEntry::toString() + (recipe->getAmount() > 1 ? u" x"_s + recipe->getAmount() : u""_s);
}

} // namespace minicraft

#pragma once

#include "minicraft/screen/entry/ItemEntry.h"
#include "runtime/Runtime.h"

namespace minicraft {

class InputHandler;
class Recipe;
class Screen;

class RecipeEntry : public ItemEntry {
public:
	static Array<RecipeEntry*> useRecipes(List<Recipe*>* recipes);

private:
	Recipe* recipe = nullptr;

public:
	explicit RecipeEntry(Recipe* r);
	void tick(InputHandler* input) override;
	void render(Screen* screen, int x, int y, bool isSelected) override;
	String toString() override;
	using ListEntry::render;
};

} // namespace minicraft

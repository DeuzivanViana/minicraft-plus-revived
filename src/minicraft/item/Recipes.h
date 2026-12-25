#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Recipe;

class Recipes : public Object {
public:
	static ArrayList<Recipe*>* anvilRecipes;
	static ArrayList<Recipe*>* ovenRecipes;
	static ArrayList<Recipe*>* furnaceRecipes;
	static ArrayList<Recipe*>* workbenchRecipes;
	static ArrayList<Recipe*>* enchantRecipes;
	static ArrayList<Recipe*>* craftRecipes;
	static ArrayList<Recipe*>* loomRecipes;
	static ArrayList<Recipe*>* dyeVatRecipes;

	/** The recipes of a station by its name, such as `dye vat`, or `hands`. Returns null if there is no such station. */
	static ArrayList<Recipe*>* getStation(String name);

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft

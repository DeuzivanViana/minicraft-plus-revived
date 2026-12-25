#include "minicraft/screen/CraftingDisplay.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/ControllerButton.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/MinicraftImage.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/Rectangle.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/Recipe.h"
#include "minicraft/screen/AchievementsDisplay.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/OnScreenKeyboardMenu.h"
#include "minicraft/screen/RecipeMenu.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/entry/ItemListing.h"
#include "minicraft/screen/entry/ListEntry.h"

namespace minicraft {

HashSet<Recipe*>* CraftingDisplay::unlockedRecipes = nullptr;

void CraftingDisplay::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	unlockedRecipes = new HashSet<Recipe*>();
}

CraftingDisplay::CraftingDisplay(List<Recipe*>* recipes, String title, Player* player) : CraftingDisplay(recipes, title, player, false) {}

CraftingDisplay::CraftingDisplay(List<Recipe*>* recipes, String title, Player* player, bool isPersonal) {
	availableRecipes = new ArrayList<Recipe*>();
	for (Recipe* recipe : *recipes) {
		recipe->checkCanCraft(player);
	}
	this->player = player;
	this->title = title;
	this->isPersonalCrafter = isPersonal;
	availableRecipes->addAll(recipes);

	itemCountMenu = (new Menu::Builder(true, 0, RelPos::LEFT, Array<ListEntry*>()))
						->setTitle(u"minicraft.displays.crafting.container_title.have"_s)
						->setTitlePos(RelPos::TOP_LEFT);

	costsMenu = (new Menu::Builder(true, 0, RelPos::LEFT, Array<ListEntry*>()))
					->setTitle(u"minicraft.displays.crafting.container_title.cost"_s)
					->setTitlePos(RelPos::TOP_LEFT);
	refreshDisplayRecipes();
}

void CraftingDisplay::refreshDisplayRecipes() {
	List<Recipe*>* recipes =
		availableRecipes->stream()
			->filter(lambda<Predicate<Recipe*>>([=](Recipe* arg) -> bool { return isUnlocked(arg); }))
			->collect(Collectors::toList());
	recipeMenu = new RecipeMenu(recipes, title, player);
	this->recipes = recipes->toArray(newArray<Recipe*>(0));
	itemCountMenu->setPositioning(
		new Point(recipeMenu->getBounds()->getRight() + MinicraftImage::boxWidth, recipeMenu->getBounds()->getTop()), RelPos::BOTTOM_RIGHT);
	costsMenu->setPositioning(
		new Point(itemCountMenu->createMenu()->getBounds()->getLeft(), recipeMenu->getBounds()->getBottom()), RelPos::TOP_RIGHT);

	menus = Array<Menu*> {recipeMenu, itemCountMenu->createMenu(), costsMenu->createMenu()};
	refreshData();

	onScreenKeyboardMenu = OnScreenKeyboardMenu::checkAndCreateMenu();
	if (onScreenKeyboardMenu != nullptr) {
		onScreenKeyboardMenu->setVisible(false);
	}
}

void CraftingDisplay::refreshData() {
	if (recipes.length == 0) {
		return;
	}

	Menu* prev = menus[2];
	menus[2] = costsMenu->setEntries(arrayCast<ListEntry*>(getCurItemCosts()))->createMenu();
	menus[2]->setColors(prev);

	menus[1] = itemCountMenu
				   ->setEntries(Array<ListEntry*> {
					   new ItemListing(recipes[recipeMenu->getSelection()]->getProduct(), String::valueOf(getCurItemCount()))})
				   ->createMenu();
	menus[1]->setColors(prev);
}

int CraftingDisplay::getCurItemCount() {
	return player->getInventory()->count(recipes[recipeMenu->getSelection()]->getProduct());
}

Array<ItemListing*> CraftingDisplay::getCurItemCosts() {
	ArrayList<ItemListing*>* costList = new ArrayList<ItemListing*>();
	if (recipes.length == 0) {
		return newArray<ItemListing*>(0);
	}

	Map<String, Integer>* costMap = recipes[recipeMenu->getSelection()]->getCosts();
	for (String itemName : *costMap->keySet()) {
		Item* cost = Items::get(itemName);
		costList->add(new ItemListing(cost, player->getInventory()->count(cost) + u"/"_s + costMap->get(itemName)));
	}

	return costList->toArray(newArray<ItemListing*>(0));
}

void CraftingDisplay::render(Screen* screen) {
	Display::render(screen);
	if (onScreenKeyboardMenu != nullptr) {
		onScreenKeyboardMenu->render(screen);
	}
}

void CraftingDisplay::tick(InputHandler* input) {
	bool acted = false; // Checks if typing action is needed to be handled.
	bool mainMethod = false;

	if (onScreenKeyboardMenu == nullptr || (!recipeMenu->isSearcherBarActive() && !onScreenKeyboardMenu->isVisible())) {
		if (input->inputPressed(u"menu"_s) || (isPersonalCrafter && input->inputPressed(u"craft"_s))) {
			Game::exitDisplay();
			return;
		}

		mainMethod = true;
	} else {
		try {
			onScreenKeyboardMenu->tick(input);
		} catch (OnScreenKeyboardMenu::OnScreenKeyboardMenuTickActionCompleted* e) {
			(void)e;
			acted = true;
		} catch (OnScreenKeyboardMenu::OnScreenKeyboardMenuBackspaceButtonActed* e) {
			(void)e;
			acted = true;
		}

		if (!acted) {
			recipeMenu->tick(input);
		}

		if (input->getMappedKey(u"menu"_s)->isClicked() || (isPersonalCrafter && input->inputPressed(u"craft"_s))) {
			Game::exitDisplay();
			return;
		}

		if (recipeMenu->isSearcherBarActive()) {
			if (input->buttonPressed(ControllerButton::X)) { // Hide the keyboard.
				onScreenKeyboardMenu->setVisible(!onScreenKeyboardMenu->isVisible());
			}
		} else {
			onScreenKeyboardMenu->setVisible(false);
		}
	}

	if (mainMethod || !onScreenKeyboardMenu->isVisible()) {
		int previousSelection = recipeMenu->getSelection();
		Display::tick(input);
		if (previousSelection != recipeMenu->getSelection()) {
			refreshData();
		}

		if ((input->inputPressed(u"select"_s) || input->inputPressed(u"attack"_s)) && recipeMenu->getSelection() >= 0) {
			// check the selected recipe
			if (recipes.length == 0) {
				return;
			}
			Recipe* selectedRecipe = recipes[recipeMenu->getSelection()];
			if (craft(selectedRecipe, player)) {
				Sound::play(u"craft"_s);

				refreshData();
				for (Recipe* recipe : recipes) {
					recipe->checkCanCraft(player);
				}
			}
		}
	}
}

bool CraftingDisplay::isUnlocked(Recipe* recipe) {
	return recipe->alwaysUnlocked || unlockedRecipes->contains(recipe);
}

bool CraftingDisplay::craft(Recipe* selectedRecipe, Player* player) {
	if (!selectedRecipe->checkCanCraft(player)) {
		return false;
	}
	if (selectedRecipe->getProduct()->equals(Items::get(u"Workbench"_s))) {
		AchievementsDisplay::setAchievement(u"minicraft.achievement.benchmarking"_s, true);
	} else if (selectedRecipe->getProduct()->equals(Items::get(u"Plank"_s))) {
		AchievementsDisplay::setAchievement(u"minicraft.achievement.planks"_s, true);
	} else if (selectedRecipe->getProduct()->equals(Items::get(u"Wood Door"_s))) {
		AchievementsDisplay::setAchievement(u"minicraft.achievement.doors"_s, true);
	} else if (selectedRecipe->getProduct()->equals(Items::get(u"Rock Sword"_s))
			   || selectedRecipe->getProduct()->equals(Items::get(u"Rock Pickaxe"_s))
			   || selectedRecipe->getProduct()->equals(Items::get(u"Rock Axe"_s))
			   || selectedRecipe->getProduct()->equals(Items::get(u"Rock Shovel"_s))
			   || selectedRecipe->getProduct()->equals(Items::get(u"Rock Hoe"_s))
			   || selectedRecipe->getProduct()->equals(Items::get(u"Rock Bow"_s))
			   || selectedRecipe->getProduct()->equals(Items::get(u"Rock Claymore"_s))) {
		AchievementsDisplay::setAchievement(u"minicraft.achievement.upgrade"_s, true);
	} else if (selectedRecipe->getProduct()->equals(Items::get(u"blue clothes"_s))
			   || selectedRecipe->getProduct()->equals(Items::get(u"green clothes"_s))
			   || selectedRecipe->getProduct()->equals(Items::get(u"yellow clothes"_s))
			   || selectedRecipe->getProduct()->equals(Items::get(u"black clothes"_s))
			   || selectedRecipe->getProduct()->equals(Items::get(u"orange clothes"_s))
			   || selectedRecipe->getProduct()->equals(Items::get(u"purple clothes"_s))
			   || selectedRecipe->getProduct()->equals(Items::get(u"cyan clothes"_s))
			   || selectedRecipe->getProduct()->equals(Items::get(u"reg clothes"_s))) {
		AchievementsDisplay::setAchievement(u"minicraft.achievement.clothes"_s, true);
	} else if (selectedRecipe->getProduct()->equals(Items::get(u"Boat"_s))) {
		AchievementsDisplay::setAchievement(u"minicraft.achievement.boat"_s, true);
	}

	return selectedRecipe->craft(player);
}

void CraftingDisplay::refreshInstanceIfNeeded() {
	Display* display = Game::getDisplay();
	if (instanceOf<CraftingDisplay>(display)) {
		cast<CraftingDisplay>(display)->refreshDisplayRecipes();
	}
}

void CraftingDisplay::resetRecipeUnlocks() {
	unlockedRecipes->clear();
}

void CraftingDisplay::unlockRecipe(Recipe* recipe) {
	unlockedRecipes->add(recipe);
	refreshInstanceIfNeeded();
}

Set<Recipe*>* CraftingDisplay::getUnlockedRecipes() {
	return new HashSet<Recipe*>(unlockedRecipes);
}

void CraftingDisplay::loadUnlockedRecipes(Collection<Recipe*>* recipes) {
	resetRecipeUnlocks();
	unlockedRecipes->addAll(recipes);
}

} // namespace minicraft

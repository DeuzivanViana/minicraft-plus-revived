#include "minicraft/mod/ui/ModScreen.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/entity/furniture/Chest.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/item/Recipe.h"
#include "minicraft/item/Recipes.h"
#include "minicraft/mod/script/ModScripts.h"
#include "minicraft/mod/ui/ModInterface.h"
#include "minicraft/screen/ContainerDisplay.h"
#include "minicraft/screen/CraftingDisplay.h"
#include "minicraft/touch/TouchControls.h"

namespace minicraft {

ModScreen::ModScreen(ModScripts* scripts, String script, String function, Display* original, String argument)
	: Display(false, false), scripts(scripts), script(script), function(function), argument(argument), original(original) {}

bool ModScreen::isPressed(String action) {
	if (currentInput == nullptr) return false;
	if (wasTyping) {
		static const Array<String> ALLOWED = Array<String> {u"TAB"_s, u"SELECT"_s, u"PAGE-UP"_s, u"PAGE-DOWN"_s, u"CURSOR-UP"_s, u"CURSOR-DOWN"_s};
		bool allowed = false;
		for (String name : ALLOWED) allowed |= name.equalsIgnoreCase(action);
		if (!allowed) return false;
	}
	return currentInput->inputPressed(action);
}

bool ModScreen::isDown(String action) { return currentInput != nullptr && !wasTyping && currentInput->inputDown(action); }

UiInput ModScreen::readInput(InputHandler* input) {
	UiInput read;
	auto pressed = [&](String action) { return input->inputPressed(action) ? 1 : 0; };
	String typed = input->takeTyped(); // Also forgets the letter that opened the screen
	if (ui != nullptr) read.typed = typed;
	read.moveY = pressed(u"cursor-down"_s) - pressed(u"cursor-up"_s);
	read.turn = pressed(u"page-down"_s) - pressed(u"page-up"_s);
	read.confirm = pressed(u"select"_s) != 0;
	if (!wasTyping) {
		read.moveX = pressed(u"cursor-right"_s) - pressed(u"cursor-left"_s);
		read.turn += (input->rightTriggerPressed() ? 1 : 0) - (input->leftTriggerPressed() ? 1 : 0);
		read.confirm |= pressed(u"attack"_s) != 0;
	}
	read.scroll = waitingScroll;
	read.tapped = tapped;
	read.tapX = tapX;
	read.tapY = tapY;
	read.isTouch = input->getLastInputType() == 2;
	uiPointer.tick(read);
	waitingScroll = 0;
	tapped = false;
	return read;
}

void ModScreen::fail() {
	if (original == nullptr) {
		Game::exitDisplay();
		return;
	}
	Display* next = ModInterface::replace(original); // Another mod may show it.
	next->init(getParent());
	Game::setDisplay(next);
}

void ModScreen::tick(InputHandler* input) {
	wasTyping = memory->isTyping;
	Chest* chest = getChest();
	if (chest != nullptr && chest->isRemoved()) {
		Game::setDisplay(nullptr);
		return;
	}
	bool leaves = input->inputPressed(u"exit"_s);
	if (ui != nullptr && !wasTyping && original != nullptr) { // Before, the key that opened it can still be pressed.
		leaves |= input->inputPressed(u"menu"_s);
		leaves |= instanceOf<CraftingDisplay>(original) && cast<CraftingDisplay>(original)->isPersonal() && input->inputPressed(u"craft"_s);
	}
	if (leaves) {
		Game::exitDisplay();
		return;
	}
	auto* next = new ModUi(memory, readInput(input), Screen::w, Screen::h);
	recipes = nullptr;
	currentInput = input;
	scripts->runUi(script, function, next, this, argument);
	currentInput = nullptr;
	if (scripts->isStopped()) {
		fail();
		return;
	}
	next->finish();
	ui = next;
	if (closing && Game::getDisplay() == this) Game::exitDisplay();
	closing = false;
}

void ModScreen::render(Screen* screen) {
	Display::render(screen); // What is behind it
	if (ui != nullptr) ui->render(screen);
}

Array<TouchAction*> ModScreen::getTouchActions() { return memory->touchActions; }

String ModScreen::tap(int x, int y) {
	tapped = true;
	tapX = x;
	tapY = y;
	return nullptr;
}

void ModScreen::scroll(int rows) { waitingScroll += rows; }

Chest* ModScreen::getChest() { return instanceOf<ContainerDisplay>(original) ? cast<ContainerDisplay>(original)->getChest() : nullptr; }

ArrayList<Recipe*>* ModScreen::getRecipes() {
	if (recipes != nullptr) return recipes;
	List<Recipe*>* all = instanceOf<CraftingDisplay>(original) ? cast<CraftingDisplay>(original)->getAvailableRecipes() : Recipes::craftRecipes;
	recipes = new ArrayList<Recipe*>();
	for (Recipe* recipe : *all) {
		if (CraftingDisplay::isUnlocked(recipe)) recipes->add(recipe);
	}
	return recipes;
}

} // namespace minicraft

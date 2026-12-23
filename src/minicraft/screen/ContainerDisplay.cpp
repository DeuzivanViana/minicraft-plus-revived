#include "minicraft/screen/ContainerDisplay.h"

#include "minicraft/core/Action.h"
#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/io/ControllerButton.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/ItemHolder.h"
#include "minicraft/entity/furniture/Chest.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Rectangle.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/StackableItem.h"
#include "minicraft/screen/InventoryMenu.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/OnScreenKeyboardMenu.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/touch/TouchControls.h"

namespace minicraft {

ContainerDisplay::ContainerDisplay(Player* player, Chest* chest) {
	counterSheet = Renderer::spriteLinker->getSheet(SpriteLinker::SpriteType::Gui, u"inventory_counter"_s);
	menus = Array<Menu*> {new InventoryMenu(player, player->getInventory(), u"minicraft.display.menus.inventory"_s, RelPos::RIGHT,
							  lambda<Action>([=, this]() { update(); })),
		new InventoryMenu(chest, chest->getInventory(), chest->name, RelPos::LEFT, lambda<Action>([=, this]() { update(); }))};
	this->player = player;
	this->chest = chest;

	onScreenKeyboardMenu = OnScreenKeyboardMenu::checkAndCreateMenu();
	if (onScreenKeyboardMenu != nullptr) {
		onScreenKeyboardMenu->setVisible(false);
	}

	menus[1]->translate(menus[0]->getBounds()->getWidth() + padding, 0);

	if (menus[1]->getNumOptions() == 0) {
		onSelectionChange(1, 0);
	}
}

void ContainerDisplay::onSelectionChange(int oldSel, int newSel) {
	Display::onSelectionChange(oldSel, newSel);

	if (oldSel == newSel) {
		return;
	} // this also serves as a protection against access to menus[0] when such may not exist.

	int shift = 0;

	if (newSel == 0) {
		shift = padding - menus[0]->getBounds()->getLeft();
	}
	if (newSel == 1) {
		shift = (Screen::w - padding) - menus[1]->getBounds()->getRight();
	}

	for (Menu* m : menus) {
		m->translate(shift, 0);
	}
}

int ContainerDisplay::getOtherIdx() {
	return selection ^ 1;
}

void ContainerDisplay::render(Screen* screen) {
	Display::render(screen);
	if (onScreenKeyboardMenu != nullptr) {
		onScreenKeyboardMenu->render(screen);
	}

	// It would be better if this could be made into InventoryMenu, but not possible at the moment.
	if (selection == 0) {
		// LHS is focused
		Rectangle* boundsLeft = menus[0]->getBounds();
		int sizeLeft = player->getInventory()->invSize();
		int capLeft = player->getInventory()->getMaxSlots();
		// Expanded counter
		if (sizeLeft < 10) { // At the moment at most just 2 digits and always 2 digits for capacity (no worry yet)
			// Background
			screen->render(boundsLeft->getRight() + 2 - (23 - 5), boundsLeft->getTop() - 3, 12, 12, 3, 13, counterSheet);
			// Skips the middle part as that is for more digits
			screen->render(boundsLeft->getRight() + 2 - 15, boundsLeft->getTop() - 3, 20, 12, 15, 13, counterSheet);

			// Digits
			renderCounterNumber(screen, boundsLeft->getRight() + 2 - 16, boundsLeft->getTop() - 1, 5, 5, 7, sizeLeft,
				colorByHeaviness(calculateHeaviness(sizeLeft, capLeft), true));
			renderCounterNumber(screen, boundsLeft->getRight() + 2 - 10, boundsLeft->getTop() + 3, 0, 4, 5, capLeft, Color::GRAY);
		} else {
			// Background
			screen->render(boundsLeft->getRight() + 2 - 23, boundsLeft->getTop() - 3, 12, 12, 23, 13, counterSheet);

			// Digits
			renderCounterNumber(screen, boundsLeft->getRight() + 2 - 21, boundsLeft->getTop() - 1, 5, 5, 7, sizeLeft,
				colorByHeaviness(calculateHeaviness(sizeLeft, capLeft), true));
			renderCounterNumber(screen, boundsLeft->getRight() + 2 - 10, boundsLeft->getTop() + 3, 0, 4, 5, capLeft, Color::GRAY);
		}

		// RHS is not focused
		Rectangle* boundsRight = menus[1]->getBounds();
		int sizeRight = chest->getInventory()->invSize();
		int capRight = chest->getInventory()->getMaxSlots();
		// Minimized counter
		if (sizeRight < 10) { // no worry yet, really
			// Background
			screen->render(boundsRight->getLeft() + 4, boundsRight->getTop() - 1, 0, 12, 4, 9, counterSheet);
			// Skips the middle part as that is for more digits
			screen->render(boundsRight->getLeft() + 8, boundsRight->getTop() - 1, 8, 12, 4, 9, counterSheet);

			// Digits
			renderCounterNumber(screen, boundsRight->getLeft() + 4 + 2, boundsRight->getTop() + 1, 0, 4, 5, sizeRight,
				fadeColor(colorByHeaviness(calculateHeaviness(sizeRight, capRight), false)));
		} else {
			// Background
			screen->render(boundsRight->getLeft() + 4, boundsRight->getTop() - 1, 0, 12, 12, 9, counterSheet);

			// Digits
			renderCounterNumber(screen, boundsRight->getLeft() + 4 + 2, boundsRight->getTop() + 1, 0, 4, 5, sizeRight,
				fadeColor(colorByHeaviness(calculateHeaviness(sizeRight, capRight), false)));
		}
	} else { // assert selection == 1
		// LHS is not focused
		Rectangle* boundsLeft = menus[0]->getBounds();
		int sizeLeft = player->getInventory()->invSize();
		int capLeft = player->getInventory()->getMaxSlots();
		// Minimized counter
		if (sizeLeft < 10) {
			// Background
			screen->render(boundsLeft->getRight() - 4 - 8, boundsLeft->getTop() - 1, 0, 12, 4, 9, counterSheet);
			// Skips the middle part as that is for more digits
			screen->render(boundsLeft->getRight() - 4 - 4, boundsLeft->getTop() - 1, 8, 12, 4, 9, counterSheet);

			// Digits
			renderCounterNumber(screen, boundsLeft->getRight() - 4 - 6, boundsLeft->getTop() + 1, 0, 4, 5, sizeLeft,
				fadeColor(colorByHeaviness(calculateHeaviness(sizeLeft, capLeft), false)));
		} else {
			// Background
			screen->render(boundsLeft->getRight() - 4 - 12, boundsLeft->getTop() - 1, 0, 12, 12, 9, counterSheet);

			// Digits
			renderCounterNumber(screen, boundsLeft->getRight() - 4 - 10, boundsLeft->getTop() + 1, 0, 4, 5, sizeLeft,
				fadeColor(colorByHeaviness(calculateHeaviness(sizeLeft, capLeft), false)));
		}

		// RHS is focused
		Rectangle* boundsRight = menus[1]->getBounds();
		int sizeRight = chest->getInventory()->invSize();
		int capRight = chest->getInventory()->getMaxSlots();
		// Expanded counter (background horizontally mirrored)
		if (sizeRight < 10) {
			// Background
			screen->render(boundsRight->getLeft() - 2 + (20 - 5), boundsRight->getTop() - 3, 12, 12, 3, 13, counterSheet, 1);
			// Skips the middle part as that is for more digits
			screen->render(boundsRight->getLeft() - 2, boundsRight->getTop() - 3, 20, 12, 15, 13, counterSheet, 1);

			// Digits
			renderCounterNumber(screen, boundsRight->getLeft() - 2 + 11, boundsRight->getTop() - 1, 5, 5, 7, sizeRight,
				colorByHeaviness(calculateHeaviness(sizeRight, capRight), true));
			renderCounterNumber(screen, boundsRight->getLeft(), boundsRight->getTop() + 3, 0, 4, 5, capRight, Color::GRAY);
		} else {
			// Background
			screen->render(boundsRight->getLeft() - 2, boundsRight->getTop() - 3, 12, 12, 23, 13, counterSheet, 1);

			// Digits
			renderCounterNumber(screen, boundsRight->getLeft() - 2 + 11, boundsRight->getTop() - 1, 5, 5, 7, sizeRight,
				colorByHeaviness(calculateHeaviness(sizeRight, capRight), true));
			renderCounterNumber(screen, boundsRight->getLeft(), boundsRight->getTop() + 3, 0, 4, 5, capRight, Color::GRAY);
		}
	}
}

void ContainerDisplay::renderCounterNumber(Screen* screen, int xp, int yp, int ys, int w, int h, int n, int color) {
	String display = String::valueOf(n);
	for (int i = 0; i < display.length(); ++i) {
		screen->render(xp + i * w, yp, w * (display.charAt(i) - u'0'), ys, w, h, counterSheet, 0, color);
	}
}

float ContainerDisplay::calculateHeaviness(int n, int cap) {
	// Formula: -(x - 1)^2 + 1 # always positive as (co-)domain=[0,1]
	float inner = (float)n / cap - 1;
	return constrainDecimal(-(inner * inner) + 1);
}

float ContainerDisplay::constrainDecimal(float val) {
	if (val > 1) {
		return 1;
	}
	if (val < 0) {
		return 0;
	}
	return val;
}

int ContainerDisplay::colorByHeaviness(float val, bool main) {
	if (main) {
		if (val < 0.5) {
			// From green (0) to yellow (.5) linearly
			return (toInt(val / 0.5f * 255) << 16) | 0x100FF00;
		} else {
			// From yellow (.5) to red (1) linearly
			return (toInt((1 - val) / 0.5f * 255) << 8) | 0x1FF0000;
		}
	} else {
		if (val < 0.3) {
			// From white (0) to yellow (.3) linearly
			return toInt(val / 0.3f * 255) | 0x1FFFF00;
		} else {
			// From yellow (.3) to red (1) linearly
			return (toInt((1 - val) / 0.7f * 255) << 8) | 0x1FF0000;
		}
	}
}

int ContainerDisplay::fadeColor(int color) {
	/*
	 * Z = X + (Y - X) * P # Source: https://stackoverflow.com/a/12228643
	 * where Z: new color value, X: background, Y: overlay color value, P: overlay opacity
	 */
	float P = 0.35f;
	int r = (color >> 16) & 0xFF;
	int g = (color >> 8) & 0xFF;
	int b = color & 0xFF;

	// New color values
	int nr = 0x2A + toInt((r - 0x2A) * P);
	int ng = 0x32 + toInt((g - 0x32) * P);
	int nb = 0x99 + toInt((b - 0x99) * P);
	return 0x1000000 | (nr << 16) | (ng << 8) | nb;
}

Array<TouchAction*> ContainerDisplay::getTouchActions() {
	return Array<TouchAction*> {new TouchAction(u"minicraft.touch.action.stack"_s, u"SHIFT ATTACK"_s), new TouchAction(u"minicraft.touch.action.drop"_s, u"DROP-ONE"_s, u"DROP-STACK"_s), new TouchAction(u"minicraft.touch.action.search"_s, u"SEARCHER-BAR"_s)};
}

void ContainerDisplay::tick(InputHandler* input) {
	bool acted = false; // Checks if typing action is needed to be handled.
	bool mainMethod = false;

	Menu* curMenu = menus[selection];
	int otherIdx = getOtherIdx();
	if (onScreenKeyboardMenu == nullptr || (!curMenu->isSearcherBarActive() && !onScreenKeyboardMenu->isVisible())) {
		Display::tick(input);

		if (input->inputPressed(u"menu"_s) || chest->isRemoved()) {
			Game::setDisplay(nullptr);
			return;
		}

		curMenu = menus[selection];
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
			curMenu->tick(input);
		}

		if (input->getMappedKey(u"menu"_s)->isClicked() || chest->isRemoved()) {
			Game::setDisplay(nullptr);
			return;
		}

		if (curMenu->isSearcherBarActive()) {
			if (input->buttonPressed(ControllerButton::X)) { // Hide the keyboard.
				onScreenKeyboardMenu->setVisible(!onScreenKeyboardMenu->isVisible());
			}
		} else {
			onScreenKeyboardMenu->setVisible(false);
		}
	}

	if (mainMethod || !onScreenKeyboardMenu->isVisible()) {
		if (input->inputPressed(u"attack"_s)) {
			if (curMenu->getEntries().length == 0) {
				return;
			}

			// switch inventories
			Inventory* from = nullptr;
			Inventory* to = nullptr;
			if (selection == 0) {
				from = player->getInventory();
				to = chest->getInventory();
			} else {
				from = chest->getInventory();
				to = player->getInventory();
			}

			int toSel = menus[otherIdx]->getSelection();
			int fromSel = curMenu->getSelection();

			Item* fromItem = from->get(fromSel);

			bool transferAll = input->getMappedKey(u"shift"_s)->isDown() || !(instanceOf<StackableItem>(fromItem))
							   || cast<StackableItem>(fromItem)->count == 1;

			Item* toItem = fromItem->copy();

			if (instanceOf<StackableItem>(fromItem)) {
				int move = 1;
				if (!transferAll) {
					cast<StackableItem>(toItem)->count = 1;
				} else {
					move = cast<StackableItem>(toItem)->count;
				}

				if (to->add(toItem) != nullptr) {
					cast<StackableItem>(fromItem)->count -= move - cast<StackableItem>(toItem)->count;
				} else if (!transferAll) {
					cast<StackableItem>(fromItem)->count--;
				} else {
					from->remove(fromSel);
				}
				update();
			} else {
				if (to->add(toItem) == nullptr) {
					from->remove(fromSel);
					update();
				}
			}
		}
	}
}

void ContainerDisplay::onInvUpdate(ItemHolder* holder) {
	if (toObject(holder) == toObject(player) || toObject(holder) == toObject(chest)) {
		update();
	}
}

void ContainerDisplay::update() {
	menus[0] = new InventoryMenu(cast<InventoryMenu>(menus[0]));
	menus[1] = new InventoryMenu(cast<InventoryMenu>(menus[1]));
	menus[1]->translate(menus[0]->getBounds()->getWidth() + padding, 0);
	onSelectionChange(0, selection);
}

} // namespace minicraft

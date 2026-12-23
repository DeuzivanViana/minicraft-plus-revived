#include "minicraft/screen/PlayerInvDisplay.h"

#include "minicraft/core/Action.h"
#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/io/ControllerButton.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/Rectangle.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/StackableItem.h"
#include "minicraft/screen/InventoryMenu.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/OnScreenKeyboardMenu.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/entry/ListEntry.h"
#include "minicraft/screen/entry/StringEntry.h"
#include "minicraft/util/Logging.h"
#include "minicraft/touch/TouchControls.h"

namespace minicraft {

PlayerInvDisplay::PlayerInvDisplay(Player* player) {
	counterSheet = Renderer::spriteLinker->getSheet(SpriteLinker::SpriteType::Gui, u"inventory_counter"_s);
	menus = Array<Menu*> {new InventoryMenu(
		player, player->getInventory(), u"minicraft.display.menus.inventory"_s, RelPos::LEFT, lambda<Action>([=, this]() { update(); }))};
	this->player = player;
	descriptionMenuBuilder = new Menu::Builder(true, 3, RelPos::TOP_LEFT, Array<ListEntry*>());
	creativeMode = Game::isMode(u"minicraft.settings.mode.creative"_s);
	itemDescription = getDescription();
	Menu* descriptionMenu =
		descriptionMenuBuilder->setPositioning(new Point(padding, menus[0]->getBounds()->getBottom() + 8), RelPos::BOTTOM_RIGHT)
			->setEntries(arrayCast<ListEntry*>(StringEntry::useLines(Color::WHITE, false, itemDescription.split(u"\n"_s))))
			->setSelectable(false)
			->createMenu();
	if (creativeMode) {
		creativeInv = Items::getCreativeModeInventory();
		menus = Array<Menu*> {menus[0],
			new InventoryMenu(player, creativeInv, u"minicraft.displays.player_inv.container_title.items"_s, RelPos::RIGHT, true),
			descriptionMenu};

		menus[1]->translate(menus[0]->getBounds()->getWidth() + padding, 0);
		update();

		if (menus[0]->getNumOptions() == 0) {
			onSelectionChange(0, 1);
		}
	} else {
		creativeInv = nullptr;
		menus = Array<Menu*> {menus[0], descriptionMenu};
	}

	onScreenKeyboardMenu = OnScreenKeyboardMenu::checkAndCreateMenu();
	if (onScreenKeyboardMenu != nullptr) {
		onScreenKeyboardMenu->setVisible(false);
	}
}

String PlayerInvDisplay::getDescription() {
	if (selection == 0) {
		Inventory* inv = player->getInventory();
		return inv->invSize() == 0 ? u""_s : inv->get(menus[0]->getSelection())->getDescription();
	} else {
		return creativeInv->invSize() == 0 ? u""_s : creativeInv->get(menus[1]->getSelection())->getDescription();
	}
}

Array<TouchAction*> PlayerInvDisplay::getTouchActions() {
	if (!creativeMode) {
		return Array<TouchAction*> {new TouchAction(u"minicraft.touch.action.drop"_s, u"DROP-ONE"_s, u"DROP-STACK"_s), new TouchAction(u"minicraft.touch.action.search"_s, u"SEARCHER-BAR"_s)};
	}
	if (selection == 0) {
		return Array<TouchAction*> {new TouchAction(u"minicraft.touch.action.drop"_s, u"DROP-ONE"_s, u"DROP-STACK"_s), new TouchAction(u"minicraft.touch.action.search"_s, u"SEARCHER-BAR"_s), new TouchAction(u"minicraft.touch.action.delete"_s, u"D"_s, u"SHIFT-D"_s)};
	}
	return Array<TouchAction*> {new TouchAction(u"minicraft.touch.action.stack"_s, u"SHIFT-SELECT"_s), new TouchAction(u"minicraft.touch.action.search"_s, u"SEARCHER-BAR"_s)};
}

void PlayerInvDisplay::tick(InputHandler* input) {
	bool acted = false; // Checks if typing action is needed to be handled.
	bool mainMethod = false;

	itemDescription = getDescription();
	Menu* curMenu = menus[selection];
	if (onScreenKeyboardMenu == nullptr || (!curMenu->isSearcherBarActive() && !onScreenKeyboardMenu->isVisible())) {
		Display::tick(input);

		if (input->inputPressed(u"menu"_s)) {
			Game::exitDisplay();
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

		if (input->getMappedKey(u"menu"_s)->isClicked()) { // Should not listen button press.
			Game::exitDisplay();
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
		if (creativeMode) {
			int otherIdx = getOtherIdx();

			if (curMenu->getNumOptions() == 0) {
				return;
			}

			Inventory* from = nullptr;
			Inventory* to = nullptr;
			if (selection == 0) {
				if (input->inputPressed(u"attack"_s) && menus[0]->getNumOptions() > 0) {
					player->activeItem = player->getInventory()->remove(menus[0]->getSelection());
					Game::exitDisplay();
					return;
				}

				from = player->getInventory();

				int fromSel = curMenu->getSelection();
				Item* fromItem = from->get(fromSel);

				bool deleteAll = false;
				if (input->getMappedKey(u"SHIFT-D"_s)->isClicked() || input->buttonPressed(ControllerButton::Y)) {
					deleteAll = true;
				} else if (input->getMappedKey(u"D"_s)->isClicked() || input->buttonPressed(ControllerButton::X)) {
					deleteAll = !(instanceOf<StackableItem>(fromItem)) || cast<StackableItem>(fromItem)->count == 1;
				} else {
					return;
				}

				if (deleteAll) {
					from->remove(fromSel);
				} else {
					cast<StackableItem>(fromItem)->count--; // this is known to be valid.
				}

				update();
			} else {
				from = creativeInv;
				to = player->getInventory();

				int toSel = menus[otherIdx]->getSelection();
				int fromSel = curMenu->getSelection();

				Item* fromItem = from->get(fromSel);

				bool transferAll = false;
				if (input->getMappedKey(u"SHIFT-SELECT"_s)->isClicked()) {
					transferAll = true;
				} else if (input->inputPressed(u"SELECT"_s)) { // If stack limit is available, this can transfer whole stack
					transferAll = !(instanceOf<StackableItem>(fromItem));
				} else {
					return;
				}

				Item* toItem = fromItem->copy();
				if (instanceOf<StackableItem>(toItem) && transferAll) {
					cast<StackableItem>(toItem)->count = cast<StackableItem>(toItem)->maxCount;
				}

				if (to->add(toItem) != nullptr) {
					Logging::PLAYER->trace(
						u"Item {} cannot be added to the player inventory because max slot reached."_s, Array<Object*> {toItem});
				}

				update();
			}
		} else {
			if (input->inputPressed(u"attack"_s) && menus[0]->getNumOptions() > 0) {
				player->activeItem = player->getInventory()->remove(menus[0]->getSelection());
				Game::exitDisplay();
			}
		}
	}
}

void PlayerInvDisplay::render(Screen* screen) {
	if (itemDescription.isEmpty()) {
		menus[creativeMode ? 2 : 1]->shouldRender_ = false;
	} else {
		menus[creativeMode ? 2 : 1] =
			descriptionMenuBuilder->setEntries(arrayCast<ListEntry*>(StringEntry::useLines(Color::WHITE, itemDescription.split(u"\n"_s))))
				->createMenu(); // This resizes menu
	}

	Display::render(screen);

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
	} else if (creativeMode) { // assert selection == 1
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
	}

	// Searcher help text
	String text = Localization::getLocalized(
		u"minicraft.displays.player_inv.display.help"_s, Array<Object*> {box(Game::input->getMapping(u"SEARCHER-BAR"_s))});
	Font::draw(text, screen, selection == 0 ? 12 : Screen::w - 12 - Font::textWidth(text),
		menus[creativeMode ? 2 : 1]->getBounds()->getBottom() + 8, Color::WHITE);

	if (onScreenKeyboardMenu != nullptr) {
		onScreenKeyboardMenu->render(screen);
	}
}

void PlayerInvDisplay::renderCounterNumber(Screen* screen, int xp, int yp, int ys, int w, int h, int n, int color) {
	String display = String::valueOf(n);
	for (int i = 0; i < display.length(); ++i) {
		screen->render(xp + i * w, yp, w * (display.charAt(i) - u'0'), ys, w, h, counterSheet, 0, color);
	}
}

float PlayerInvDisplay::calculateHeaviness(int n, int cap) {
	// Formula: -(x - 1)^2 + 1 # always positive as (co-)domain=[0,1]
	float inner = (float)n / cap - 1;
	return constrainDecimal(-(inner * inner) + 1);
}

float PlayerInvDisplay::constrainDecimal(float val) {
	if (val > 1) {
		return 1;
	}
	if (val < 0) {
		return 0;
	}
	return val;
}

int PlayerInvDisplay::colorByHeaviness(float val, bool main) {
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

int PlayerInvDisplay::fadeColor(int color) {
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

void PlayerInvDisplay::onSelectionChange(int oldSel, int newSel) {
	Display::onSelectionChange(oldSel, newSel);
	if (creativeMode) {
		// Hide Items Inventory when not selecting it.
		if (selection == 0) {
			menus[1]->shouldRender_ = false;
		} else {
			menus[1]->shouldRender_ = true;
		}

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
		menus[0]->translate(shift, 0);
		menus[1]->translate(shift, 0);
		if (newSel == 0) {
			descriptionMenuBuilder->setPositioning(new Point(padding, menus[0]->getBounds()->getBottom() + 8), RelPos::BOTTOM_RIGHT);
		}
		if (newSel == 1) {
			descriptionMenuBuilder->setPositioning(
				new Point(Screen::w - padding, menus[1]->getBounds()->getBottom() + 8), RelPos::BOTTOM_LEFT);
		}
	}
}

int PlayerInvDisplay::getOtherIdx() {
	return (selection + 1) % 2;
}

void PlayerInvDisplay::update() {
	menus[0] = new InventoryMenu(cast<InventoryMenu>(menus[0]));
	if (creativeMode) {
		menus[1] = new InventoryMenu(cast<InventoryMenu>(menus[1]));
		menus[1]->translate(menus[0]->getBounds()->getWidth() + padding, 0);
		onSelectionChange(0, selection);
	}
	itemDescription = getDescription();
}

} // namespace minicraft

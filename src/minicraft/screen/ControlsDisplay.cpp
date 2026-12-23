#include "minicraft/screen/ControlsDisplay.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/entry/ListEntry.h"
#include "minicraft/screen/entry/StringEntry.h"
#include "minicraft/touch/TouchControls.h"

namespace minicraft {

ControlsDisplay::ControlsDisplay()
	: Display(true, true,
		  Array<Menu*> {(new Menu::Builder(false, 0, RelPos::CENTER, Array<ListEntry*>()))
				  ->setSelectable(true)
				  ->setPositioning(new Point(Screen::w / 2, 20), RelPos::BOTTOM)
				  ->setDisplayLength(17)
				  ->createMenu()}) {
	initKeyControls();
	initControllerControls();
	initTouchControls();

	displaying = Game::input->getLastInputType();
	switchingControls();
}

void ControlsDisplay::initKeyControls() {
	ArrayList<ListEntry*>* entries = new ArrayList<ListEntry*>(23);
	for (int i = 0; i < 23; i++) {
		entries->addAll(genericCast<Collection<ListEntry*>>(Arrays::asList<StringEntry*>(StringEntry::useLines(
			Array<String> {String::format(u"minicraft.displays.controls.display.keyboard.%02d"_s, Array<Object*> {box(i)})}))));
	}
	entries->forEach(lambda<Consumer<ListEntry*>>([=, this](ListEntry* e) { e->setSelectable(true); }));
	keyControls = entries->toArray(newArray<ListEntry*>(0));
}

void ControlsDisplay::initControllerControls() {
	ArrayList<ListEntry*>* entries = new ArrayList<ListEntry*>(16);
	for (int i = 0; i < 16; i++) {
		entries->addAll(genericCast<Collection<ListEntry*>>(Arrays::asList<StringEntry*>(StringEntry::useLines(
			Array<String> {String::format(u"minicraft.displays.controls.display.controller.%02d"_s, Array<Object*> {box(i)})}))));
	}
	entries->forEach(lambda<Consumer<ListEntry*>>([=, this](ListEntry* e) { e->setSelectable(true); }));
	controllerControls = entries->toArray(newArray<ListEntry*>(0));
}

void ControlsDisplay::initTouchControls() {
	ArrayList<ListEntry*>* entries = new ArrayList<ListEntry*>();
	for (int i = 0; i < 9; i++) {
		entries->addAll(genericCast<Collection<ListEntry*>>(Arrays::asList<StringEntry*>(
			StringEntry::useLines(Array<String> {String::format(u"minicraft.displays.controls.display.touch.%02d"_s, Array<Object*> {box(i)})}))));
	}
	entries->forEach(lambda<Consumer<ListEntry*>>([=, this](ListEntry* e) { e->setSelectable(true); }));
	touchControls = entries->toArray(newArray<ListEntry*>(0));
}

void ControlsDisplay::switchingControls() {
	menus[0]->setEntries(displaying == 0 ? keyControls : displaying == 1 ? controllerControls : touchControls);
	menus[0]->setSelection(0);
}

void ControlsDisplay::render(Screen* screen) {
	Display::render(screen);

	Font::drawCentered(Localization::getLocalized(u"minicraft.displays.controls"_s, Array<Object*>()), screen, 0, Color::WHITE);
	Font::drawCentered(Localization::getLocalized(displaying == 0   ? u"minicraft.displays.controls.display.keyboard"_s
												 : displaying == 1 ? u"minicraft.displays.controls.display.controller"_s
																   : u"minicraft.displays.controls.display.touch"_s,
						   Array<Object*>()),
		screen, 10, Color::WHITE);

	if (displaying == 0) { // If displaying keyboard mappings.
		Font::drawCentered(Localization::getLocalized(u"minicraft.displays.controls.display.keyboard.desc"_s, Array<Object*>()), screen,
			Screen::h - 16, Color::GRAY);
	} else if (displaying == 1) { // If displaying controller mappings.
		Font::drawCentered(Localization::getLocalized(u"minicraft.displays.controls.display.controller.desc.0"_s, Array<Object*>()), screen,
			Screen::h - 24, Color::GRAY);
		Font::drawCentered(Localization::getLocalized(u"minicraft.displays.controls.display.controller.desc.1"_s, Array<Object*>()), screen,
			Screen::h - 16, Color::GRAY);
	}

	Font::drawCentered(
		Localization::getLocalized(u"minicraft.displays.controls.display.help.0"_s,
			Array<Object*> {box(Game::input->getMapping(u"cursor-left"_s)), box(Game::input->getMapping(u"cursor-right"_s))}),
		screen, Screen::h - 8, Color::GRAY);
}

void ControlsDisplay::tick(InputHandler* input) {
	Display::tick(input);

	bool left = input->inputPressed(u"cursor-left"_s);
	if (left || input->inputPressed(u"cursor-right"_s)) {
		int pages = TouchControls::isAvailable() ? 3 : 2;
		displaying = modulo(displaying + (left ? pages - 1 : 1), pages);
		switchingControls();
	}
}

} // namespace minicraft

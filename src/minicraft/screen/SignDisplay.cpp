#include "minicraft/screen/SignDisplay.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/ClipboardHandler.h"
#include "minicraft/core/io/ControllerButton.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Dimension.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/MinicraftImage.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/Rectangle.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/level/Level.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/OnScreenKeyboardMenu.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/entry/ListEntry.h"
#include "minicraft/util/Logging.h"

namespace minicraft {

HashMap<MapEntry<Integer, Point*>*, List<String>*>* SignDisplay::signTexts = nullptr;

void SignDisplay::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	signTexts = new HashMap<MapEntry<Integer, Point*>*, List<String>*>();
}

void SignDisplay::resetSignTexts() {
	signTexts->clear();
}

void SignDisplay::loadSignTexts(Map<MapEntry<Integer, Point*>*, List<String>*>* signTexts) {
	SignDisplay::signTexts->clear();
	signTexts->forEach(
		lambda<BiConsumer<MapEntry<Integer, Point*>*, List<String>*>>([=](MapEntry<Integer, Point*>* pt, List<String>* texts) {
			SignDisplay::signTexts->put(pt, Collections::unmodifiableList(new ArrayList<String>(texts)));
		}));
}

Map<MapEntry<Integer, Point*>*, List<String>*>* SignDisplay::getSignTexts() {
	return new HashMap<MapEntry<Integer, Point*>*, List<String>*>(signTexts);
}

void SignDisplay::updateSign(int levelDepth, int x, int y, List<String>* lines) {
	signTexts->put(new SimpleEntry<Integer, Point*>(Integer(levelDepth), new Point(x, y)),
		Collections::unmodifiableList(new ArrayList<String>(lines)));
}

void SignDisplay::removeSign(int levelDepth, int x, int y) {
	if (signTexts->remove(new SimpleEntry<Integer, Point*>(Integer(levelDepth), new Point(x, y))) == nullptr) {
		Logging::WORLDNAMED->warn(u"Sign at ({}, {}) does not exist to be removed."_s, Array<Object*> {box(x), box(y)});
	}
}

List<String>* SignDisplay::getSign(int levelDepth, int x, int y) {
	return signTexts->get(new SimpleEntry<Integer, Point*>(Integer(levelDepth), new Point(x, y)));
}

SignDisplay::SignDisplay(Level* level, int x, int y)
	: Display(false, Array<Menu*> {(new Menu::Builder(true, 3, RelPos::CENTER, Array<ListEntry*>()))
							 ->setPositioning(new Point(Screen::w / 2, 6), RelPos::BOTTOM)
							 ->setMenuSize(new Dimension(
								 MinicraftImage::boxWidth * (MAX_TEXT_LENGTH + 2), MinicraftImage::boxWidth * (MAX_ROW_COUNT + 2)))
							 ->setSelectable(false)
							 ->createMenu()}) {
	this->levelDepth = level->depth;
	this->x = x;
	this->y = y;
	editor = new SignDisplay::SignEditor(this, getSign(levelDepth, x, y));
	onScreenKeyboardMenu = OnScreenKeyboardMenu::checkAndCreateMenu();
	if (onScreenKeyboardMenu != nullptr) {
		onScreenKeyboardMenu->setVisible(false);
	}
}

void SignDisplay::render(Screen* screen) {
	Display::render(screen);
	Rectangle* bounds = menus[0]->getBounds();
	Font::drawCentered(
		Localization::getLocalized(u"Use SHIFT-ENTER to confirm input."_s, Array<Object*>()), screen, bounds->getBottom() + 8, Color::GRAY);
	editor->render(screen);
	if (onScreenKeyboardMenu != nullptr) {
		onScreenKeyboardMenu->render(screen);
	}
}

void SignDisplay::tick(InputHandler* input) {
	bool acted = false; // Checks if typing action is needed to be handled.
	bool mainMethod = false;
	if (onScreenKeyboardMenu == nullptr || !onScreenKeyboardMenu->isVisible()) {
		if (input->inputPressed(u"exit"_s) || input->getMappedKey(u"SHIFT-ENTER"_s)->isClicked()) {
			updateSign(levelDepth, x, y, editor->getLines());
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

		if (acted) {
			editor->tick(input);
		}

		if (input->getMappedKey(u"exit"_s)->isClicked()
			|| input->getMappedKey(u"SHIFT-ENTER"_s)->isClicked()) { // Should not listen button press
			updateSign(levelDepth, x, y, editor->getLines());
			Game::exitDisplay();
			return;
		}

		if (input->buttonPressed(ControllerButton::X)) { // Hide the keyboard.
			onScreenKeyboardMenu->setVisible(!onScreenKeyboardMenu->isVisible());
		}
	}

	if (mainMethod || !onScreenKeyboardMenu->isVisible()) {
		editor->tick(input);
	}
}

SignDisplay::SignEditor::SignEditor(SignDisplay* outer, List<String>* lines) : outer(outer) {
	clipboard = new ClipboardHandler();
	rows = new ArrayList<StringBuilder*>();
	if (lines != nullptr) {
		lines->forEach(lambda<Consumer<String>>([=, this](String l) { rows->add(new StringBuilder(l)); }));
	}
	while (rows->size() < MAX_ROW_COUNT) {
		rows->add(new StringBuilder());
	}
}

List<String>* SignDisplay::SignEditor::getLines() {
	return rows->stream()
		->map<String>(lambda<Function<StringBuilder*, String>>([=, this](StringBuilder* arg) -> String { return arg->toString(); }))
		->collect(Collectors::toList());
}

void SignDisplay::SignEditor::tick(InputHandler* input) {
	if (caretFrameCountDown-- == 0) { // Caret flashing animation
		caretFrameCountDown = 30;
		caretShown = !caretShown;
	}

	insertChars(input->getKeysTyped((String) nullptr));
	if (input->getMappedKey(u"PAGE-UP"_s)->isClicked()) {
		cursorX = rows->get(cursorY = 0)->length();
		updateCaretAnimation();
	} else if (input->getMappedKey(u"PAGE-DOWN"_s)->isClicked()) {
		cursorX = rows->get(cursorY = rows->size() - 1)->length();
		updateCaretAnimation();
	} else if (input->getMappedKey(u"HOME"_s)->isClicked()) {
		cursorX = 0;
		updateCaretAnimation();
	} else if (input->getMappedKey(u"END"_s)->isClicked()) {
		cursorX = rows->get(cursorY)->length();
		updateCaretAnimation();

		// Cursor navigating
		// As lines are centered, the character above in rendering would not always be the one in indices.
		// The position is set to the end of line when the cursor moved upward or downward.
	} else if (input->inputPressed(u"CURSOR-UP"_s)) {
		cursorX = rows->get(cursorY == 0 ? (cursorY = rows->size() - 1) : --cursorY)->length();
		updateCaretAnimation();
	} else if (input->inputPressed(u"CURSOR-DOWN"_s) || input->getMappedKey(u"ENTER"_s)->isClicked()) {
		cursorX = rows->get(cursorY == rows->size() - 1 ? (cursorY = 0) : ++cursorY)->length();
		updateCaretAnimation();
	} else if (input->inputPressed(u"CURSOR-LEFT"_s)) {
		if (cursorX > 0) {
			cursorX--;
		}
		updateCaretAnimation();
	} else if (input->inputPressed(u"CURSOR-RIGHT"_s)) {
		if (cursorX < rows->get(cursorY)->length()) {
			cursorX++;
		}
		updateCaretAnimation();

		// Clipboard operations
	} else if (input->getMappedKey(u"CTRL-X"_s)->isClicked()) {
		cursorX = 0;
		clipboard->setClipboardContents(rows->get(cursorY)->toString());
		rows->set(cursorY, new StringBuilder());
		updateCaretAnimation();
	} else if (input->getMappedKey(u"CTRL-C"_s)->isClicked()) {
		clipboard->setClipboardContents(rows->get(cursorY)->toString());
		updateCaretAnimation();
	} else if (input->getMappedKey(u"CTRL-V"_s)->isClicked()) {
		insertChars(clipboard->getClipboardContents());
	}
}

void SignDisplay::SignEditor::render(Screen* screen) {
	Rectangle* bounds = outer->menus[0]->getBounds();
	int yPos = bounds->getTop() + MinicraftImage::boxWidth; // Upper border
	int centeredX = bounds->getLeft() + bounds->getWidth() / 2;
	for (StringBuilder* row : *rows) {
		Font::drawCentered(row->toString(), screen, yPos, Color::WHITE);

		yPos += MinicraftImage::boxWidth;
	}

	// Cursor rendering
	if (caretShown) {
		int lineWidth = rows->get(this->cursorY)->length() * MinicraftImage::boxWidth;
		int displayX = this->cursorX * MinicraftImage::boxWidth;
		int displayY = this->cursorY * MinicraftImage::boxWidth;
		int lineBeginning = centeredX - lineWidth / 2;
		int cursorX = lineBeginning + displayX;
		int cursorY = bounds->getTop() + MinicraftImage::boxWidth + displayY;
		if (this->cursorX == rows->get(this->cursorY)->length()) { // Replace cursor
			screen->drawLineSpecial(cursorX, cursorY + MinicraftImage::boxWidth - 1, 0, MinicraftImage::boxWidth);
		} else { // Insert cursor
			screen->drawLineSpecial(cursorX, cursorY, 1, MinicraftImage::boxWidth);
		}
	}
}

void SignDisplay::SignEditor::updateCaretAnimation() {
	caretShown = true;
	caretFrameCountDown = 120;
}

void SignDisplay::SignEditor::insertChars(String chars) {
	chars = InputHandler::handleBackspaceChars(chars, true); // Reduce the number of unnecessary operations.
	if (chars.isEmpty()) {
		return;
	}
	updateCaretAnimation();
	for (int i = 0; i < chars.length(); i++) {
		char16_t c = chars.charAt(i);
		if (!insertChar(c)) {
			break;
		} // Terminates the processing of characters if no more character can be proceeded.
	}
}

bool SignDisplay::SignEditor::insertChar(char16_t c) {
	if (c == u'\b') { // Backspace
		if (cursorX == 0) {
			return true;
		} else {
			// No effect; valid behaviour; handled
			// cursorX > 0
			rows->get(cursorY)->deleteCharAt(--cursorX); // Remove the char in front of the cursor.
		}

		return true;         // A backspace is always not limited by the line count limit, and it could reduce characters when appropriate.
	} else if (c == u'\n') { // Line break
		return true;         // No effect; the char is ignored; handled
	} else {
		// If the current line has spaces to expand, or else a new line would be required.
		if (rows->get(cursorY)->length() < MAX_TEXT_LENGTH) {
			rows->get(cursorY)->insert(cursorX++, c);
			return true;
		} else {
			return false;
		} // No more chars are accepted to expand at the current cursor position.
	}
}

} // namespace minicraft

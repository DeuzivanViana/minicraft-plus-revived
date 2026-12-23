#include "minicraft/screen/OnScreenKeyboardMenu.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/io/ControllerButton.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Dimension.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/MinicraftImage.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/Rectangle.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/entry/ListEntry.h"

namespace minicraft {

Menu::Builder* OnScreenKeyboardMenu::builder = nullptr;

void OnScreenKeyboardMenu::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	RelPos::initClass();
	Renderer::initClass();
	SpriteLinker::SpriteType::initClass();
	Color::initClass();
	Menu::Builder::initClass();
	Screen::initClass();

	builder = getBuilder();
}

Menu::Builder* OnScreenKeyboardMenu::getBuilder() {
	return (new Menu::Builder(false, 0, RelPos::CENTER, Array<ListEntry*>()))
		->setPositioning(new Point(0, Screen::h), RelPos::TOP_RIGHT)
		->setMenuSize(new Dimension(Screen::w, 59));
}

OnScreenKeyboardMenu::OnScreenKeyboardMenu() : Menu(builder->createMenu()) {
	initKeyboard();
}

OnScreenKeyboardMenu* OnScreenKeyboardMenu::checkAndCreateMenu() {
	if (Game::input->anyControllerConnected()) {
		return new OnScreenKeyboardMenu();
	}

	return nullptr;
}

void OnScreenKeyboardMenu::initKeyboard() {
	InputHandler* input = Game::input;

	spaceBar = new OnScreenKeyboardMenu::VirtualKey(this, u' ');
	backspace = new OnScreenKeyboardMenu::VirtualKey(this, u'\b');
	shiftKey =
		new OnScreenKeyboardMenu::StickyVirtualKey(this, lambda<Consumer<Boolean>>([=, this](Boolean arg) { setShiftPressed(arg); }));

	keysF = newArray<Array<OnScreenKeyboardMenu::VirtualKey*>>(4);
	keysF[0] = newArray<OnScreenKeyboardMenu::VirtualKey*>(10);
	keysF[1] = newArray<OnScreenKeyboardMenu::VirtualKey*>(10);
	keysF[2] = newArray<OnScreenKeyboardMenu::VirtualKey*>(9);
	keysF[3] = newArray<OnScreenKeyboardMenu::VirtualKey*>(3);
	keysF[0][0] = new OnScreenKeyboardMenu::VirtualKey(this, u'Q');
	keysF[0][1] = new OnScreenKeyboardMenu::VirtualKey(this, u'W');
	keysF[0][2] = new OnScreenKeyboardMenu::VirtualKey(this, u'E');
	keysF[0][3] = new OnScreenKeyboardMenu::VirtualKey(this, u'R');
	keysF[0][4] = new OnScreenKeyboardMenu::VirtualKey(this, u'T');
	keysF[0][5] = new OnScreenKeyboardMenu::VirtualKey(this, u'Y');
	keysF[0][6] = new OnScreenKeyboardMenu::VirtualKey(this, u'U');
	keysF[0][7] = new OnScreenKeyboardMenu::VirtualKey(this, u'I');
	keysF[0][8] = new OnScreenKeyboardMenu::VirtualKey(this, u'O');
	keysF[0][9] = new OnScreenKeyboardMenu::VirtualKey(this, u'P');
	keysF[1][0] = new OnScreenKeyboardMenu::VirtualKey(this, u'A');
	keysF[1][1] = new OnScreenKeyboardMenu::VirtualKey(this, u'S');
	keysF[1][2] = new OnScreenKeyboardMenu::VirtualKey(this, u'D');
	keysF[1][3] = new OnScreenKeyboardMenu::VirtualKey(this, u'F');
	keysF[1][4] = new OnScreenKeyboardMenu::VirtualKey(this, u'G');
	keysF[1][5] = new OnScreenKeyboardMenu::VirtualKey(this, u'H');
	keysF[1][6] = new OnScreenKeyboardMenu::VirtualKey(this, u'J');
	keysF[1][7] = new OnScreenKeyboardMenu::VirtualKey(this, u'K');
	keysF[1][8] = new OnScreenKeyboardMenu::VirtualKey(this, u'L');
	keysF[1][9] = backspace;
	keysF[2][0] = shiftKey;
	keysF[2][1] = new OnScreenKeyboardMenu::VirtualKey(this, u'Z');
	keysF[2][2] = new OnScreenKeyboardMenu::VirtualKey(this, u'X');
	keysF[2][3] = new OnScreenKeyboardMenu::VirtualKey(this, u'C');
	keysF[2][4] = new OnScreenKeyboardMenu::VirtualKey(this, u'V');
	keysF[2][5] = new OnScreenKeyboardMenu::VirtualKey(this, u'B');
	keysF[2][6] = new OnScreenKeyboardMenu::VirtualKey(this, u'N');
	keysF[2][7] = new OnScreenKeyboardMenu::VirtualKey(this, u'M');
	keysF[2][8] = shiftKey;
	keysF[3][0] = new OnScreenKeyboardMenu::VirtualKey(this, u'/');
	keysF[3][1] = new OnScreenKeyboardMenu::VirtualKey(this, u'?');
	//		keysF[3][2] = new VirtualKey("`", input.getKey("`"));
	//		keysF[3][3] = new VirtualKey("~", input.getKey("~"));
	keysF[3][2] = spaceBar;

	keysB = newArray<Array<OnScreenKeyboardMenu::VirtualKey*>>(4, 10);
	keysB[0][0] = new OnScreenKeyboardMenu::VirtualKey(this, u'1');
	keysB[0][1] = new OnScreenKeyboardMenu::VirtualKey(this, u'2');
	keysB[0][2] = new OnScreenKeyboardMenu::VirtualKey(this, u'3');
	keysB[0][3] = new OnScreenKeyboardMenu::VirtualKey(this, u'4');
	keysB[0][4] = new OnScreenKeyboardMenu::VirtualKey(this, u'5');
	keysB[0][5] = new OnScreenKeyboardMenu::VirtualKey(this, u'6');
	keysB[0][6] = new OnScreenKeyboardMenu::VirtualKey(this, u'7');
	keysB[0][7] = new OnScreenKeyboardMenu::VirtualKey(this, u'8');
	keysB[0][8] = new OnScreenKeyboardMenu::VirtualKey(this, u'9');
	keysB[0][9] = new OnScreenKeyboardMenu::VirtualKey(this, u'0');
	keysB[1][0] = new OnScreenKeyboardMenu::VirtualKey(this, u'!');
	keysB[1][1] = new OnScreenKeyboardMenu::VirtualKey(this, u'@');
	keysB[1][2] = new OnScreenKeyboardMenu::VirtualKey(this, u'#');
	keysB[1][3] = new OnScreenKeyboardMenu::VirtualKey(this, u'$');
	keysB[1][4] = new OnScreenKeyboardMenu::VirtualKey(this, u'%');
	keysB[1][5] = new OnScreenKeyboardMenu::VirtualKey(this, u'^');
	keysB[1][6] = new OnScreenKeyboardMenu::VirtualKey(this, u'&');
	keysB[1][7] = new OnScreenKeyboardMenu::VirtualKey(this, u'*');
	keysB[1][8] = new OnScreenKeyboardMenu::VirtualKey(this, u'(');
	keysB[1][9] = new OnScreenKeyboardMenu::VirtualKey(this, u')');
	keysB[2][0] = new OnScreenKeyboardMenu::VirtualKey(this, u'-');
	keysB[2][1] = new OnScreenKeyboardMenu::VirtualKey(this, u'=');
	keysB[2][2] = new OnScreenKeyboardMenu::VirtualKey(this, u'_');
	keysB[2][3] = new OnScreenKeyboardMenu::VirtualKey(this, u'+');
	keysB[2][4] = new OnScreenKeyboardMenu::VirtualKey(this, u'[');
	keysB[2][5] = new OnScreenKeyboardMenu::VirtualKey(this, u']');
	keysB[2][6] = new OnScreenKeyboardMenu::VirtualKey(this, u'{');
	keysB[2][7] = new OnScreenKeyboardMenu::VirtualKey(this, u'}');
	keysB[2][8] = new OnScreenKeyboardMenu::VirtualKey(this, u'\\');
	keysB[2][9] = new OnScreenKeyboardMenu::VirtualKey(this, u'|');
	keysB[3][0] = shiftKey;
	keysB[3][1] = new OnScreenKeyboardMenu::VirtualKey(this, u';');
	keysB[3][2] = new OnScreenKeyboardMenu::VirtualKey(this, u':');
	keysB[3][3] = new OnScreenKeyboardMenu::VirtualKey(this, u'\'');
	keysB[3][4] = new OnScreenKeyboardMenu::VirtualKey(this, u'"');
	keysB[3][5] = new OnScreenKeyboardMenu::VirtualKey(this, u',');
	keysB[3][6] = new OnScreenKeyboardMenu::VirtualKey(this, u'<');
	keysB[3][7] = new OnScreenKeyboardMenu::VirtualKey(this, u'.');
	keysB[3][8] = new OnScreenKeyboardMenu::VirtualKey(this, u'>');
	keysB[3][9] = spaceBar;
}

void OnScreenKeyboardMenu::setShiftPressed(bool pressed) {
	this->shiftPressed = pressed;
	x = 0;
	if (pressed) {
		y = 3;
	} else {
		y = 2;
	}
}

void OnScreenKeyboardMenu::tick(InputHandler* input) {
	if (keyPressed > 0) {
		keyPressed--;
	} // Resetting rendered pressing status.

	// This is only controllable by controller.
	if (visible) {
		Array<Array<OnScreenKeyboardMenu::VirtualKey*>> keys = shiftPressed ? keysB : keysF;
		if (input->buttonPressed(ControllerButton::A)) { // Select
			keys[y][x]->press();
			Sound::play(u"select"_s); // Lack of sounds.
			keyPressed = 5;
		} else if (input->buttonPressed(ControllerButton::B)) { // Backspace
			backspace->press();
			Sound::play(u"confirm"_s);
			throw new OnScreenKeyboardMenu::OnScreenKeyboardMenuBackspaceButtonActed();
		} else if (input->buttonPressed(ControllerButton::DPAD_UP)) {
			if (y > 0) {
				y--;
				if (x >= keys[y].length) {
					x = keys[y].length - 1;
				}

				Sound::play(u"select"_s);
			}

			throw new OnScreenKeyboardMenu::OnScreenKeyboardMenuTickActionCompleted();
		} else if (input->buttonPressed(ControllerButton::DPAD_DOWN)) {
			if (y < keys.length - 1) {
				y++;
				if (x >= keys[y].length) {
					x = keys[y].length - 1;
				}

				Sound::play(u"select"_s);
			}

			throw new OnScreenKeyboardMenu::OnScreenKeyboardMenuTickActionCompleted();
		} else if (input->buttonPressed(ControllerButton::DPAD_LEFT)) {
			if (x > 0) {
				x--;
				Sound::play(u"select"_s);
			}

			throw new OnScreenKeyboardMenu::OnScreenKeyboardMenuTickActionCompleted();
		} else if (input->buttonPressed(ControllerButton::DPAD_RIGHT)) {
			if (x < keys[y].length - 1) {
				x++;
				Sound::play(u"select"_s);
			}

			throw new OnScreenKeyboardMenu::OnScreenKeyboardMenuTickActionCompleted();
		}
	}
}

void OnScreenKeyboardMenu::setVisible(bool visible) {
	if (this->visible != visible) {
		Rectangle* rec = getBounds();
		translate(0, visible ? -rec->getHeight() : rec->getHeight());
		this->visible = visible;
	}

	keyPressed = 0;
}

bool OnScreenKeyboardMenu::isVisible() {
	return visible;
}

void OnScreenKeyboardMenu::render(Screen* screen) {
	Menu::render(screen);

	Rectangle* bounds = getBounds();
	int width = bounds->getWidth();
	int height = bounds->getHeight();
	int top = bounds->getTop();
	// Rendering background.
	screen->fillRect(0, top, width, height, 0x1CFCFCF);
	// Rendering upper edge.
	screen->fillRect(0, top, width, 2, 0x1EFEFEF);

	int keyHeight = 14;
	int keyWidth = 16;
	Array<Array<OnScreenKeyboardMenu::VirtualKey*>> keys = shiftPressed ? keysB : keysF;
	MinicraftImage* sheet = Renderer::spriteLinker->getSheet(SpriteLinker::SpriteType::Gui, u"osk"_s);
	for (int r = 0; r < keys.length; r++) {
		int totalLength = (keys[r].length * keyWidth);
		totalLength += keyWidth * 2
					   * (int)Stream<OnScreenKeyboardMenu::VirtualKey*>::of(keys[r])
							 ->filter(lambda<Predicate<OnScreenKeyboardMenu::VirtualKey*>>(
								 [=, this](OnScreenKeyboardMenu::VirtualKey* k) -> bool { return k == spaceBar; }))
							 ->count();
		totalLength += keyWidth
					   * (int)Stream<OnScreenKeyboardMenu::VirtualKey*>::of(keys[r])
							 ->filter(lambda<Predicate<OnScreenKeyboardMenu::VirtualKey*>>(
								 [=, this](OnScreenKeyboardMenu::VirtualKey* k) -> bool { return k == shiftKey; }))
							 ->count();
		int xOffset = (Screen::w - totalLength) / 2;
		int y = top + 2 + r * keyHeight;
		int x = xOffset;
		for (int c = 0; c < keys[r].length; c++) {
			OnScreenKeyboardMenu::VirtualKey* key = keys[r][c];
			int color = keyPressed > 0 && r == this->y && c == this->x ? 0x1EFEFF0 : 0x1FDFDFD;
			if (key == backspace) {
				screen->render(x, y, 0, 0, keyWidth, keyHeight, sheet, color);
			} else if (key == shiftKey) {
				screen->render(x, y, keyWidth, 0, keyWidth, keyHeight, sheet, color);
			} else if (key == spaceBar) {
				screen->render(x, y, 0, keyHeight, keyWidth, keyHeight, sheet, color);
			} else {
				Font::draw(String::valueOf(key->output), screen, x + keyWidth / 2 - 3, y + keyHeight / 2 - 3, color);
			}

			screen->drawRect(x, y, keyWidth, keyHeight, 0x1BCBCBC); // border

			if (this->x == c && this->y == r) {
				color = keyPressed > 0 ? 0x1EFEFF0 : 0x1DFDFE0;
				screen->drawRect(x + 1, y + 1, keyWidth - 2, keyHeight - 2, color); // border
			}

			x += keyWidth;
		}
	}
}

OnScreenKeyboardMenu::VirtualKey::VirtualKey(OnScreenKeyboardMenu* outer, char16_t out) : outer(outer) {
	this->output = out;
}

void OnScreenKeyboardMenu::VirtualKey::press() {
	Game::input->keyTyped(output);
}

OnScreenKeyboardMenu::StickyVirtualKey::StickyVirtualKey(OnScreenKeyboardMenu* outer, Consumer<Boolean>* stickyListener)
	: OnScreenKeyboardMenu::VirtualKey(outer, u'\0'), outer(outer) {
	this->stickyListener = stickyListener;
}

void OnScreenKeyboardMenu::StickyVirtualKey::press() {
	stickyListener->accept(Boolean(sticky = !sticky));
}

} // namespace minicraft

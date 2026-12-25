#include "minicraft/touch/TouchControls.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/mod/ui/ModInterface.h"
#include "minicraft/touch/TouchArrangement.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/entry/ArrayEntry.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace minicraft {

using platform::TouchPhase;

namespace {

constexpr int HOLD_TICKS = 25;        // Until a held button does its second action
constexpr int REPEAT_TICKS = 30;      // Until a held button repeats, like a key
constexpr int REPEAT_INTERVAL = 4;    // Between the repetitions
constexpr int SLOP = 5;               // How far outside of a button a finger can be, on the grid
constexpr float DRAG_DISTANCE = 5;    // From this distance a touch is no tap, in pixels of the game
constexpr float PAD_DEAD_ZONE = 6;    // The middle of the pad, on the grid
constexpr int STICK_SLOP = 14;        // A stick is not looked at, so it can be missed by more.
constexpr float KNOB_WAY = 20;        // How far the knob of a stick follows the finger
constexpr int EMPTY = 0xFF00FF;       // Marks the pixels without a symbol

using ActionNames = std::set<std::u16string>;

struct Finger {
	enum Target { Nothing, Button, Extra, Action, View };
	Target target = Nothing;
	int index = 0; // Of the button or the action
	float x = 0, y = 0;
	float startX = 0, startY = 0;
	int ticks = 0;
	int rowsScrolled = 0;
	bool dragged = false;
	bool isPointer = false; // The display gets all that it does.
	bool lifted = false;
	bool ignored = false; // The finger was already down when a display opened.
	bool holdDone = false;
};

bool available = false;
bool hiddenByController = false;
bool inUse = false;
TouchArrangement* arrangement = nullptr; // Of a mod, or null
TouchLayout layout(TouchLayout::GAME_WIDTH, TouchLayout::GAME_HEIGHT, TouchLayout::SidePanels, 0, {}, false);
std::map<int64_t, Finger> fingers;
ActionNames down;    // The actions that are pressed
ActionNames pulses;  // Pressed for the next tick only
Object* lastTarget = nullptr;
platform::Image* image = nullptr;
platform::Image* symbols = nullptr;
Screen* symbolScreen = nullptr;

void addActions(ActionNames& names, const String& actions) {
	for (String action : actions.split(u" "_s)) {
		const auto text = action.toUpperCase().toCharArray();
		names.emplace(text.data(), text.length);
	}
}

String toString(const std::u16string& name) {
	StringBuilder* text = new StringBuilder();
	for (char16_t c : name) text->append(c);
	return text->toString();
}

Array<TouchAction*> getActions() {
	Display* display = Game::getDisplay();
	return display == nullptr ? newArray<TouchAction*>(0) : display->getTouchActions();
}

/** What the buttons act on, or null while the game runs without a menu. */
Object* getTarget() {
	Display* display = Game::getDisplay();
	return display == nullptr ? nullptr : display->getTouchTarget();
}

bool isShown(TouchLayout::Button button) {
	return getTarget() == nullptr || TouchLayout::isInMenus(button);
}

Array<TouchArrangement::Extra*> getExtras() {
	const auto mode = layout.isFullScreen() ? TouchLayout::FullScreen : TouchLayout::SidePanels;
	return arrangement == nullptr || getTarget() != nullptr ? newArray<TouchArrangement::Extra*>(0) : arrangement->get(mode).extras;
}

bool isNear(TouchLayout::Rect area, float x, float y, int slop) {
	return x >= area.x - slop && y >= area.y - slop && x < area.x + area.width + slop && y < area.y + area.height + slop;
}

float distance(TouchLayout::Rect area, float x, float y) {
	const float dx = std::max({area.x - x, x - area.x - area.width, 0.0f}), dy = std::max({area.y - y, y - area.y - area.height, 0.0f});
	return dx * dx + dy * dy;
}

/** Finds the button for a finger that was just put on the screen. */
void findTarget(Finger& finger) {
	const float x = layout.toGridX(finger.x), y = layout.toGridY(finger.y);
	float best = INFINITY;
	auto consider = [&](TouchLayout::Rect area, Finger::Target target, int index) {
		const bool isStick = target == Finger::Button && index == TouchLayout::Pad && layout.isStick();
		if (!isNear(area, x, y, isStick ? STICK_SLOP : SLOP) || distance(area, x, y) >= best) return;
		best = distance(area, x, y);
		finger.target = target;
		finger.index = index;
	};
	for (int i = 0; i < TouchLayout::BUTTON_COUNT; i++) {
		auto button = static_cast<TouchLayout::Button>(i);
		if (isShown(button)) consider(layout.getButton(button), Finger::Button, i);
	}
	for (int i = 0; i < getExtras().length; i++) consider(layout.getExtra(i), Finger::Extra, i);
	const int actions = Math::min(getActions().length, TouchLayout::MAX_ACTIONS);
	for (int i = 0; i < actions; i++) consider(layout.getAction(i), Finger::Action, i);
	if (finger.target == Finger::Nothing && layout.getGameArea().contains(finger.x, finger.y)) finger.target = Finger::View;
}

float getScale() { return layout.getGameArea().height / static_cast<float>(TouchLayout::GAME_HEIGHT); }

/** Converts a place of the window to a place of a display, which is always as wide as on a PC. */
int toDisplayX(float x) {
	const TouchLayout::Rect game = layout.getGameArea();
	const int side = (layout.getGameWidth() - TouchLayout::GAME_WIDTH) / 2;
	return static_cast<int>(std::floor((x - game.x) * layout.getGameWidth() / game.width)) - side;
}
int toDisplayY(float y) {
	const TouchLayout::Rect game = layout.getGameArea();
	return static_cast<int>(std::floor((y - game.y) * TouchLayout::GAME_HEIGHT / game.height));
}

void addPadActions(const Finger& finger, ActionNames& names) {
	const TouchLayout::Rect pad = layout.getButton(TouchLayout::Pad);
	const float dx = layout.toGridX(finger.x) - (pad.x + pad.width / 2.0f), dy = layout.toGridY(finger.y) - (pad.y + pad.height / 2.0f);
	if (dx * dx + dy * dy < PAD_DEAD_ZONE * PAD_DEAD_ZONE) return;
	const float ax = std::abs(dx), ay = std::abs(dy);
	if (getTarget() != nullptr) { // Menus have no diagonals.
		if (ax > ay) names.insert(dx < 0 ? u"CURSOR-LEFT" : u"CURSOR-RIGHT");
		else names.insert(dy < 0 ? u"CURSOR-UP" : u"CURSOR-DOWN");
		return;
	}
	constexpr float DIAGONAL = 0.4142f; // Eight directions of the same size
	if (ax >= ay * DIAGONAL) names.insert(dx < 0 ? u"MOVE-LEFT" : u"MOVE-RIGHT");
	if (ay >= ax * DIAGONAL) names.insert(dy < 0 ? u"MOVE-UP" : u"MOVE-DOWN");
}

/** The actions of a button while it is held. */
void addButtonActions(int button, ActionNames& names) {
	switch (button) {
		case TouchLayout::Main:
			if (getTarget() == nullptr) names.insert(u"ATTACK");
			else names.insert({u"ATTACK", u"SELECT", u"ENTER"}); // The enter key does all of these.
			break;
		case TouchLayout::Menu: names.insert(u"MENU"); break;
		case TouchLayout::Craft: names.insert(u"CRAFT"); break;
		case TouchLayout::Pickup: names.insert(u"PICKUP"); break;
		case TouchLayout::Pause:
			if (getTarget() == nullptr) names.insert({u"PAUSE", u"EXIT"});
			else names.insert({u"PAUSE", u"EXIT", u"ESCAPE"});
			break;
		default: break;
	}
}

/** A button with another action when it is held acts when the finger is lifted. */
void tickHold(Finger& finger, const String& action, const String& heldAction) {
	if (finger.holdDone) return;
	if (finger.lifted) {
		addActions(pulses, action);
	} else if (finger.ticks == HOLD_TICKS && heldAction != nullptr) {
		addActions(pulses, heldAction);
		finger.holdDone = true;
	}
}

void tickFinger(Finger& finger, ActionNames& names) {
	if (finger.ignored) return;
	const bool repeats = finger.ticks >= REPEAT_TICKS && (finger.ticks - REPEAT_TICKS) % REPEAT_INTERVAL == 0;
	switch (finger.target) {
		case Finger::Button:
			if (finger.index == TouchLayout::Pad) {
				if (getTarget() == nullptr || !repeats) addPadActions(finger, names); // Released for a moment to repeat
			} else if (finger.index == TouchLayout::Drop) {
				tickHold(finger, u"DROP-ONE"_s, u"DROP-STACK"_s);
			} else if (finger.index != TouchLayout::Main || !repeats) {
				addButtonActions(finger.index, names);
			}
			break;
		case Finger::Extra:
			if (finger.index < getExtras().length) addActions(names, getExtras()[finger.index]->action);
			break;
		case Finger::Action: {
			Array<TouchAction*> actions = getActions();
			if (finger.index < actions.length) tickHold(finger, actions[finger.index]->action, actions[finger.index]->heldAction);
			break;
		}
		default: break;
	}
}

void sendPointer(const Finger& finger, TouchPhase phase) {
	Game::getDisplay()->pointer({phase, toDisplayX(finger.x), toDisplayY(finger.y)});
	if (phase == TouchPhase::Up && TouchControls::isTyping()) platform::Window::showKeyboard(); // The player may have closed it.
}

/** Only one finger at a time is a pointer. */
bool hasPointer() {
	return std::any_of(fingers.begin(), fingers.end(), [](const auto& entry) { return entry.second.isPointer && !entry.second.lifted && !entry.second.ignored; });
}

void tap(const Finger& finger) {
	Display* display = Game::getDisplay();
	if (display == nullptr && ModInterface::tapHud(toDisplayX(finger.x), toDisplayY(finger.y))) return;
	if (display != nullptr) {
		String action = display->tap(toDisplayX(finger.x), toDisplayY(finger.y));
		if (action != nullptr) addActions(pulses, action);
		if (TouchControls::isTyping()) platform::Window::showKeyboard(); // The player may have closed it.
	} else if (String action = TouchControls::getTapAction(toDisplayY(finger.y)); action != nullptr) {
		addActions(pulses, action);
	}
}

void drag(Finger& finger) {
	const float dx = (finger.x - finger.startX) / getScale(), dy = (finger.y - finger.startY) / getScale();
	if (!finger.dragged && dx * dx + dy * dy < DRAG_DISTANCE * DRAG_DISTANCE) return;
	finger.dragged = true;
	Display* display = Game::getDisplay();
	if (display == nullptr) return;
	const int rows = static_cast<int>(std::lround(-dy / display->getTouchRowHeight()));
	if (rows == finger.rowsScrolled) return;
	display->scroll(rows - finger.rowsScrolled);
	finger.rowsScrolled = rows;
}

} // namespace

bool TouchControls::isAvailable() { return available; }

void TouchControls::setAvailable(bool newAvailable) {
	available = newAvailable;
	inUse = newAvailable;
	hiddenByController = false;
}

bool TouchControls::isVisible() { return available && !hiddenByController; }

void TouchControls::controllerUsed() {
	hiddenByController = true;
	inUse = false;
}

bool TouchControls::isInUse() { return available && inUse; }

String TouchControls::getTapAction(int y) {
	if (y >= TouchLayout::GAME_HEIGHT / 2) return nullptr; // The hints and the effects are at the top.
	const bool effects = Game::player != nullptr && !Game::player->potioneffects->isEmpty();
	return effects ? u"POTIONEFFECTS"_s : u"EXPANDQUESTDISPLAY"_s;
}

String TouchControls::getMapping(String action) {
	if (!isInUse()) return nullptr;
	String key = u"minicraft.touch.button."_s + action.toLowerCase();
	String name = Localization::getLocalized(key, Array<Object*>());
	return name.equals(key) ? String(nullptr) : name;
}

void TouchControls::update(int windowWidth, int windowHeight, TouchLayout::Insets cutouts) {
	auto mode = available ? static_cast<TouchLayout::Mode>(Settings::getIdx(u"touchlayout"_s)) : TouchLayout::SidePanels;
	int margin = unbox<int>(Settings::get(u"touchmargin"_s));
	arrangement = ModInterface::getTouchArrangement();
	const bool isArranged = arrangement != nullptr && arrangement->get(mode).isGiven;
	if (!isArranged) arrangement = nullptr;
	layout = TouchLayout(windowWidth, windowHeight, mode, margin, cutouts, isVisible(), isArranged ? &arrangement->get(mode).places : nullptr);
}

const TouchLayout& TouchControls::getLayout() { return layout; }

int TouchControls::getTopRightInset() { return isVisible() ? layout.getTopRightInset() : 0; }

void TouchControls::touch(int64_t id, TouchPhase phase, float x, float y) {
	if (phase == TouchPhase::Down) {
		const bool wasVisible = isVisible();
		if (!available) setAvailable(true);
		hiddenByController = false;
		inUse = true;
		Finger finger;
		finger.x = finger.startX = x;
		finger.y = finger.startY = y;
		if (wasVisible) findTarget(finger); // The first touch only shows the buttons.
		if (finger.target == Finger::View && Game::getDisplay() != nullptr && Game::getDisplay()->usesPointer()) {
			if (hasPointer()) finger.target = Finger::Nothing;
			else finger.isPointer = true;
		}
		fingers[id] = finger;
		if (finger.isPointer) sendPointer(finger, phase);
		return;
	}
	auto entry = fingers.find(id);
	if (entry == fingers.end() || entry->second.lifted) return;
	Finger& finger = entry->second;
	const bool isPointer = finger.isPointer && !finger.ignored && Game::getDisplay() != nullptr;
	if (phase == TouchPhase::Cancel) {
		if (isPointer) sendPointer(finger, phase);
		fingers.erase(entry);
		return;
	}
	finger.x = x;
	finger.y = y;
	if (isPointer) {
		sendPointer(finger, phase);
	} else if (finger.target == Finger::View && !finger.ignored && !finger.isPointer) {
		drag(finger);
		if (phase == TouchPhase::Up && !finger.dragged) tap(finger);
	}
	if (phase == TouchPhase::Up) finger.lifted = true; // Removed after the next tick, so that a short touch is not lost
}

void TouchControls::mouse(TouchPhase phase, bool isSecondButton, float x, float y) {
	Display* display = Game::getDisplay();
	if (display != nullptr) display->pointer({phase, toDisplayX(x), toDisplayY(y), true, isSecondButton});
	else if (phase == TouchPhase::Down && !isSecondButton) ModInterface::tapHud(toDisplayX(x), toDisplayY(y));
}

void TouchControls::tick() {
	Object* target = getTarget();
	if (target != lastTarget) {
		// What was held for the previous display or for the game must not act in the new display. Walking goes on after a menu.
		for (auto& [id, finger] : fingers) {
			finger.ignored = finger.ticks > 0 && !(target == nullptr && finger.target == Finger::Button && finger.index == TouchLayout::Pad);
		}
		lastTarget = target;
	}

	ActionNames wanted;
	for (auto entry = fingers.begin(); entry != fingers.end();) {
		Finger& finger = entry->second;
		if (!finger.lifted || finger.ticks == 0 || finger.target == Finger::Action || finger.index == TouchLayout::Drop) tickFinger(finger, wanted);
		finger.ticks++;
		entry = finger.lifted ? fingers.erase(entry) : std::next(entry);
	}
	wanted.merge(pulses);
	pulses.clear();

	for (const auto& name : down)
		if (!wanted.count(name)) Game::input->setAction(toString(name), false);
	for (const auto& name : wanted)
		if (!down.count(name)) Game::input->setAction(toString(name), true);
	down = wanted;

	if (available) {
		const TouchLayout::Rect game = layout.getGameArea();
		const int bottom = isTyping() ? game.y + Game::getDisplay()->getTypingBottom() * game.height / Screen::h : 0;
		platform::Window::setTyping(isTyping(), bottom);
	}
}

void TouchControls::releaseAll() {
	fingers.clear();
	pulses.clear();
	for (const auto& name : down) Game::input->setAction(toString(name), false);
	down.clear();
}

void TouchControls::addSettings(List<ListEntry*>* entries) {
	if (!available) return;
	entries->add(Settings::getEntry(u"touchlayout"_s));
	entries->add(Settings::getEntry(u"touchmargin"_s));
}

bool TouchControls::isTyping() { return Game::getDisplay() != nullptr && Game::getDisplay()->isTyping(); }

namespace {

constexpr int FILL = 0x18188C, FILL_PRESSED = 0x4A4AD0, FRAME = 0xEBEBEB, OUTLINE = 0x141428;

/** Draws the frame of a button, with cut corners like the frames of the menus. */
void drawPanel(TouchLayout::Rect area, bool pressed, int alpha) {
	int* pixels = image->getPixels().data();
	for (int y = 0; y < area.height; y++) {
		for (int x = 0; x < area.width; x++) {
			const int px = area.x + x, py = area.y + y;
			if (px < 0 || py < 0 || px >= image->getWidth() || py >= image->getHeight()) continue;
			const int dx = std::min(x, area.width - 1 - x), dy = std::min(y, area.height - 1 - y);
			if (dx + dy < 2) continue;
			const int color = dx == 0 || dy == 0 || dx + dy == 2 ? OUTLINE
							  : dx == 1 || dy == 1 || dx + dy == 4 ? FRAME
							  : pressed						   ? FILL_PRESSED
																   : FILL;
			pixels[py * image->getWidth() + px] = alpha << 24 | color;
		}
	}
}

/** Draws a disc with a frame. */
void drawDisc(float cx, float cy, float radius, int fill, int alpha) {
	int* pixels = image->getPixels().data();
	const int left = std::max(0, static_cast<int>(cx - radius)), right = std::min(image->getWidth() - 1, static_cast<int>(cx + radius));
	const int top = std::max(0, static_cast<int>(cy - radius)), bottom = std::min(image->getHeight() - 1, static_cast<int>(cy + radius));
	for (int y = top; y <= bottom; y++) {
		for (int x = left; x <= right; x++) {
			const float dx = x + 0.5f - cx, dy = y + 0.5f - cy, distance = std::sqrt(dx * dx + dy * dy);
			if (distance > radius) continue;
			pixels[y * image->getWidth() + x] = alpha << 24 | (distance > radius - 1 ? OUTLINE : distance > radius - 2 ? FRAME : fill);
		}
	}
}

void drawButton(TouchLayout::Rect area, bool isRound, bool pressed, int alpha) {
	if (!isRound) return drawPanel(area, pressed, alpha);
	drawDisc(area.x + area.width / 2.0f, area.y + area.height / 2.0f, std::min(area.width, area.height) / 2.0f, pressed ? FILL_PRESSED : FILL, alpha);
}

/** The knob is where the finger is, but never leaves the base. */
void drawStick(TouchLayout::Rect area, int alpha) {
	const float radius = area.width / 2.0f, cx = area.x + radius, cy = area.y + area.height / 2.0f;
	drawDisc(cx, cy, radius, OUTLINE, alpha / 2);
	float dx = 0, dy = 0;
	bool pressed = false;
	for (const auto& [id, finger] : fingers) {
		if (finger.target != Finger::Button || finger.index != TouchLayout::Pad || finger.ignored) continue;
		dx = layout.toGridX(finger.x) - cx;
		dy = layout.toGridY(finger.y) - cy;
		const float distance = std::sqrt(dx * dx + dy * dy), way = std::min(KNOB_WAY, radius - 12);
		if (distance > way) dx *= way / distance, dy *= way / distance;
		pressed = true;
	}
	drawDisc(cx + dx, cy + dy, radius * 0.4f, pressed ? FILL_PRESSED : FILL, alpha);
}

void drawArrow(TouchLayout::Rect area, int dirX, int dirY) {
	const int cx = area.x + area.width / 2, cy = area.y + area.height / 2;
	for (int i = 0; i < 5; i++) { // From the point to the base
		if (dirX == 0) symbolScreen->fillRect(cx - i - 1, cy + (dirY < 0 ? i - 2 : 1 - i), 2 * i + 2, 1, Color::WHITE);
		else symbolScreen->fillRect(cx + (dirX < 0 ? i - 2 : 1 - i), cy - i - 1, 1, 2 * i + 2, Color::WHITE);
	}
}

void drawText(TouchLayout::Rect area, String text) {
	const int length = area.width / 8;
	if (text.length() > length) text = text.substring(0, length);
	Font::draw(text, symbolScreen, area.x + (area.width - Font::textWidth(text)) / 2, area.y + (area.height - 8) / 2, Color::WHITE);
}

std::vector<TouchLayout::Rect> largeIcons; // Where a sprite is that has to be drawn with double size

void drawIcon(TouchLayout::Rect area, SpriteLinker::LinkedSprite* sprite) {
	const TouchLayout::Rect place {area.x + (area.width - 8) / 2, area.y + (area.height - 8) / 2, 8, 8};
	symbolScreen->render(place.x, place.y, sprite);
	if (arrangement != nullptr && std::min(area.width, area.height) >= 24) largeIcons.push_back(place);
}

/** Doubles the pixels around the middle of each large icon. */
void enlargeIcons(Array<int> pixels) {
	const int width = image->getWidth(), height = image->getHeight();
	for (const TouchLayout::Rect& place : largeIcons) {
		int icon[8][8];
		auto isInside = [&](int x, int y) { return x >= 0 && y >= 0 && x < width && y < height; };
		for (int y = 0; y < 8; y++)
			for (int x = 0; x < 8; x++) icon[y][x] = isInside(place.x + x, place.y + y) ? pixels[(place.y + y) * width + place.x + x] : EMPTY;
		for (int y = 0; y < 16; y++) {
			for (int x = 0; x < 16; x++) {
				const int px = place.x - 4 + x, py = place.y - 4 + y;
				if (isInside(px, py)) pixels[py * width + px] = icon[y / 2][x / 2];
			}
		}
	}
	largeIcons.clear();
}

bool isPressed(Finger::Target target, int index) {
	return std::any_of(fingers.begin(), fingers.end(),
		[&](const auto& entry) { return entry.second.target == target && entry.second.index == index && !entry.second.ignored; });
}

} // namespace

platform::Image* TouchControls::render() {
	if (image == nullptr || image->getWidth() != layout.getGridWidth() || image->getHeight() != layout.getGridHeight()) {
		image = new platform::Image(layout.getGridWidth(), layout.getGridHeight());
		symbols = new platform::Image(layout.getGridWidth(), layout.getGridHeight());
		symbolScreen = new Screen(symbols);
	}
	static SpriteLinker::LinkedSprite* chest = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"chest"_s);
	static SpriteLinker::LinkedSprite* workbench = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"workbench"_s);

	Array<int> pixels = image->getPixels();
	Arrays::fill(pixels, 0);
	symbolScreen->clear(EMPTY);
	const int alpha = layout.isFullScreen() ? 150 : 255;
	const bool inMenu = getTarget() != nullptr;

	const TouchLayout::Rect pad = layout.getButton(TouchLayout::Pad);
	const int size = pad.width / 3;
	if (layout.isStick()) drawStick(pad, alpha);
	for (int i = 0; i < 4 && !layout.isStick(); i++) {
		constexpr int DIRECTIONS[4][2] = {{0, -1}, {-1, 0}, {1, 0}, {0, 1}};
		constexpr const char16_t* NAMES[4] = {u"UP", u"LEFT", u"RIGHT", u"DOWN"};
		const int dx = DIRECTIONS[i][0], dy = DIRECTIONS[i][1];
		const TouchLayout::Rect area {pad.x + (dx + 1) * size, pad.y + (dy + 1) * size, size, size};
		drawPanel(area, down.count(std::u16string(u"MOVE-") + NAMES[i]) || down.count(std::u16string(u"CURSOR-") + NAMES[i]), alpha);
		drawArrow(area, dx, dy);
	}

	for (int i = TouchLayout::Main; i < TouchLayout::BUTTON_COUNT; i++) {
		auto button = static_cast<TouchLayout::Button>(i);
		if (!isShown(button)) continue;
		const TouchLayout::Rect area = layout.getButton(button);
		drawButton(area, layout.isRound(button), isPressed(Finger::Button, i), alpha);
		switch (button) {
			case TouchLayout::Main:
				if (inMenu) drawText(area, getMapping(u"select"_s));
				else if (Game::getDisplay() == nullptr && Game::player != nullptr && Game::player->activeItem != nullptr) drawIcon(area, Game::player->activeItem->sprite);
				else drawText(area, getMapping(u"attack"_s));
				break;
			case TouchLayout::Menu: drawIcon(area, chest); break;
			case TouchLayout::Craft: drawIcon(area, workbench); break;
			case TouchLayout::Pickup: drawText(area, getMapping(u"pickup"_s)); break;
			case TouchLayout::Drop: drawText(area, getMapping(u"drop-one"_s)); break;
			case TouchLayout::Pause:
				if (inMenu) {
					drawArrow({area.x - 2, area.y, area.width, area.height}, -1, 0);
					symbolScreen->fillRect(area.x + area.width / 2, area.y + area.height / 2 - 2, 6, 3, Color::WHITE);
				} else {
					symbolScreen->fillRect(area.x + area.width / 2 - 4, area.y + area.height / 2 - 4, 3, 8, Color::WHITE);
					symbolScreen->fillRect(area.x + area.width / 2 + 2, area.y + area.height / 2 - 4, 3, 8, Color::WHITE);
				}
				break;
			default: break;
		}
	}

	Array<TouchArrangement::Extra*> extras = getExtras();
	for (int i = 0; i < extras.length; i++) {
		const TouchLayout::Rect area = layout.getExtra(i);
		drawButton(area, layout.isExtraRound(i), isPressed(Finger::Extra, i), alpha);
		Item* icon = extras[i]->icon.isEmpty() ? nullptr : Items::get(extras[i]->icon, true);
		if (icon != nullptr && icon->sprite != nullptr) drawIcon(area, icon->sprite);
		else drawText(area, extras[i]->label);
	}

	Array<TouchAction*> actions = getActions();
	for (int i = 0; i < Math::min(actions.length, TouchLayout::MAX_ACTIONS); i++) {
		const TouchLayout::Rect area = layout.getAction(i);
		drawPanel(area, isPressed(Finger::Action, i), alpha);
		drawText(area, Localization::getLocalized(actions[i]->label, Array<Object*>()));
	}

	symbolScreen->flush();
	enlargeIcons(symbols->getPixels());
	const int* symbol = symbols->getPixels().data();
	for (int i = 0; i < pixels.length; i++) {
		if ((symbol[i] & 0xFFFFFF) != EMPTY) pixels[i] = symbol[i] | static_cast<int>(0xFF000000);
	}
	return image;
}

} // namespace minicraft

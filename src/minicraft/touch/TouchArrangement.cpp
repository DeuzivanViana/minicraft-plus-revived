#include "minicraft/touch/TouchArrangement.h"

#include "minicraft/mod/JsonReader.h"

#include <vector>

namespace minicraft {

using Placement = TouchLayout::Placement;

static constexpr int MAX_BUTTONS = 20, MIN_SIZE = 14, MAX_SIZE = 80, MAX_OFFSET = 300;

static int indexOf(const char* const* names, int count, String name) {
	for (int i = 0; i < count; i++) {
		if (name.equals(String::fromUtf8(names[i]))) return i;
	}
	return -1;
}

static Placement readPlace(JsonReader* entry) {
	static constexpr const char* CORNERS[] = {"top-left", "top-right", "bottom-left", "bottom-right"}; // Like the enum
	Placement place;
	const int corner = indexOf(CORNERS, 4, entry->getText(u"corner"_s, 20));
	if (corner < 0) throw new IOException(u"\"corner\" has to be top-left, top-right, bottom-left or bottom-right"_s);
	place.corner = static_cast<Placement::Corner>(corner);
	place.x = entry->getInt(u"x"_s, 0, MAX_OFFSET, 0);
	place.y = entry->getInt(u"y"_s, 0, MAX_OFFSET, 0);
	const int size = entry->has(u"size"_s) ? entry->getInt(u"size"_s, MIN_SIZE, MAX_SIZE) : 0;
	place.width = size > 0 ? size : entry->getInt(u"width"_s, MIN_SIZE, MAX_SIZE);
	place.height = size > 0 ? size : entry->getInt(u"height"_s, MIN_SIZE, MAX_SIZE);
	return place;
}

/** Lays the buttons out for the smallest phone, with the smallest and the largest margin. */
static void check(const TouchLayout::Arrangement& places, TouchLayout::Mode mode) {
	for (int margin : {0, 40}) {
		// Just as wide and as high as the grid can be at least
		const TouchLayout layout(3143, 1920, mode, margin, {}, true, &places);
		std::vector<TouchLayout::Rect> game, menu; // What is shown together
		for (int i = 0; i < TouchLayout::BUTTON_COUNT; i++) {
			auto button = static_cast<TouchLayout::Button>(i);
			game.push_back(layout.getButton(button));
			if (TouchLayout::isInMenus(button)) menu.push_back(layout.getButton(button));
		}
		for (size_t i = 0; i < places.extras.size(); i++) game.push_back(layout.getExtra(static_cast<int>(i)));
		for (int i = 0; i < TouchLayout::MAX_ACTIONS; i++) menu.push_back(layout.getAction(i));
		for (const auto& shown : {game, menu}) {
			for (size_t i = 0; i < shown.size(); i++) {
				const TouchLayout::Rect a = shown[i];
				if (a.x < 0 || a.y < 0 || a.x + a.width > layout.getGridWidth() || a.y + a.height > layout.getGridHeight()) {
					throw new IOException(u"A button would be outside of the screen of a small phone"_s);
				}
				for (size_t j = 0; j < i; j++) {
					const TouchLayout::Rect b = shown[j];
					if (a.x < b.x + b.width && b.x < a.x + a.width && a.y < b.y + b.height && b.y < a.y + a.height) {
						throw new IOException(u"Two buttons would be on top of each other on a small phone"_s);
					}
				}
			}
		}
	}
}

static TouchArrangement::Side readSide(JSONObject* object, String mod, TouchLayout::Mode mode) {
	static constexpr const char* NAMES[] = {"pad", "attack", "inventory", "craft", "pickup", "drop", "pause", "actions"}; // Like `Button`
	TouchArrangement::Side side;
	side.isGiven = true;
	auto* reader = new JsonReader(object);
	bool found[TouchLayout::BUTTON_COUNT + 1] = {};
	auto put = [&](int button, const Placement& place) {
		if (found[button]) throw new IOException(u"The button \""_s + String::fromUtf8(NAMES[button]) + u"\" is there twice"_s);
		found[button] = true;
		(button == TouchLayout::BUTTON_COUNT ? side.places.actions : side.places.buttons[static_cast<size_t>(button)]) = place;
	};
	if (reader->has(u"stick"_s)) {
		auto* stick = new JsonReader(reader->getObject(u"stick"_s));
		put(TouchLayout::Pad, readPlace(stick));
		stick->finish();
		side.places.isStick = true;
	}
	JSONArray* buttons = reader->getArray(u"buttons"_s, MAX_BUTTONS);
	auto* extras = new ArrayList<TouchArrangement::Extra*>();
	for (int i = 0; i < buttons->length(); i++) {
		auto* entry = new JsonReader(buttons->getJSONObject(i));
		Placement place = readPlace(entry);
		place.isRound = entry->getBoolean(u"round"_s, false);
		if (entry->has(u"key"_s)) {
			auto* extra = new TouchArrangement::Extra();
			String key = entry->getText(u"key"_s, 20);
			if (!key.matches(u"^[a-z0-9-]+$"_s)) throw new IOException(u"\"key\" has to be the name of a key of this mod"_s);
			extra->action = (mod + u"/"_s + key).toUpperCase();
			extra->icon = entry->getText(u"icon"_s, 60, u""_s);
			extra->label = entry->getText(u"label"_s, 8, u""_s);
			if (extra->icon.isEmpty() && extra->label.isEmpty()) throw new IOException(u"A button with a \"key\" needs an \"icon\" or a \"label\""_s);
			extras->add(extra);
			side.places.extras.push_back(place);
		} else {
			String name = entry->getText(u"button"_s, 20);
			const int button = indexOf(NAMES, TouchLayout::BUTTON_COUNT + 1, name);
			if (button < 0) throw new IOException(u"There is no button \""_s + name + u"\""_s);
			put(button, place);
		}
		entry->finish();
	}
	reader->finish();
	for (int i = 0; i <= TouchLayout::BUTTON_COUNT; i++) { // Without one of them, a player could be stuck.
		if (!found[i]) throw new IOException(u"The button \""_s + String::fromUtf8(NAMES[i]) + u"\" is missing"_s);
	}
	if (extras->size() > TouchLayout::MAX_EXTRAS) throw new IOException(u"A mod can only add "_s + TouchLayout::MAX_EXTRAS + u" buttons"_s);
	if (mode == TouchLayout::SidePanels) {
		auto fits = [](const Placement& place) { return place.x + place.width <= TouchLayout::PANEL; };
		bool all = fits(side.places.actions);
		for (const Placement& place : side.places.buttons) all &= fits(place);
		for (const Placement& place : side.places.extras) all &= fits(place);
		if (!all) throw new IOException(u"The buttons next to the game have to be in the outer "_s + TouchLayout::PANEL + u" pixels"_s);
	}
	side.extras = extras->toArray();
	check(side.places, mode);
	return side;
}

TouchArrangement* TouchArrangement::read(JSONObject* object, String mod) {
	auto* reader = new JsonReader(object);
	auto* arrangement = new TouchArrangement();
	if (reader->has(u"fullScreen"_s)) arrangement->fullScreen = readSide(reader->getObject(u"fullScreen"_s), mod, TouchLayout::FullScreen);
	if (reader->has(u"sidePanels"_s)) arrangement->sidePanels = readSide(reader->getObject(u"sidePanels"_s), mod, TouchLayout::SidePanels);
	reader->finish();
	return arrangement;
}

} // namespace minicraft

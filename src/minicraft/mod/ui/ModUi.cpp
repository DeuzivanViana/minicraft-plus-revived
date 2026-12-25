#include "minicraft/mod/ui/ModUi.h"

#include "minicraft/core/Renderer.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"

#include <algorithm>
#include <numeric>

namespace minicraft {

static constexpr int LETTER = 8, BOX = 8, GAP = 2;
static constexpr int MAX_TOUCH_ACTIONS = 4, MAX_KEPT = 100;

static HashMap<String, SpriteLinker::LinkedSprite*>* icons = nullptr;

void ModUi::forgetIcons() { icons = nullptr; }

static SpriteLinker::LinkedSprite* findIcon(String item) {
	if (icons == nullptr) icons = new HashMap<String, SpriteLinker::LinkedSprite*>();
	if (!icons->containsKey(item)) {
		Item* found = Items::get(item, true);
		if (icons->size() > 5000) icons->clear(); // A script could make up names forever.
		icons->put(item, found == nullptr ? nullptr : found->sprite);
	}
	return icons->get(item);
}

int UiMemory::getNumber(String id, int fallback) {
	return numbers->containsKey(id) ? static_cast<int>(numbers->get(id)) : fallback;
}

UiMemory::Place* UiMemory::findPlace(int x, int y) {
	for (int i = places->size() - 1; i >= 0; i--) {
		if (places->get(i)->contains(x, y)) return places->get(i);
	}
	return nullptr;
}

void UiMemory::focusAt(int x, int y) {
	Place* found = findPlace(x, y);
	if (found == nullptr) return;
	for (Place* whole : *places) { // The first of a part says what it is.
		if (!whole->id.equals(found->id)) continue;
		if (whole->focusable) focus = found->id;
		return;
	}
}

/** Something that is drawn. */
class ModUi::Element : public Object {
public:
	enum Kind { Fill, Text, Icon, Frame };
	Kind kind = Fill;
	int x = 0, y = 0, width = 0, height = 0, color = 0;
	double opacity = 1;
	String text = nullptr;
	SpriteLinker::LinkedSprite* sprite = nullptr;

	void render(Screen* screen) {
		switch (kind) {
			case Fill:
				if (opacity >= 1) screen->fillRect(x, y, width, height, color & 0xFFFFFF);
				else screen->blendRect(x, y, width, height, color & 0xFFFFFF, static_cast<float>(opacity));
				break;
			case Text: Font::draw(text, screen, x, y, color); break;
			case Icon: screen->render(x, y, sprite); break;
			case Frame: renderFrame(screen); break;
		}
	}

private:
	/** The same pieces as those of `Menu`. */
	void renderFrame(Screen* screen) {
		static auto* hud = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Gui, u"hud"_s);
		const int right = x + width - BOX, bottom = y + height - BOX;
		for (int py = y;; py = Math::min(py + BOX, bottom)) {
			for (int px = x;; px = Math::min(px + BOX, right)) {
				const bool isSide = px == x || px == right, isEnd = py == y || py == bottom;
				screen->render(px, py, isSide && isEnd ? 0 : isEnd ? 1 : isSide ? 2 : 3, 6, (px == right ? 1 : 0) + (py == bottom ? 2 : 0), hud->getSheet());
				if (px >= right) break;
			}
			if (py >= bottom) break;
		}
	}
};

ModUi::ModUi(UiMemory* memory, const UiInput& input, int width, int height)
	: memory(memory), input(input), startFocus(memory->focus), region {0, 0, width, height}, elements(new ArrayList<Element*>()), width(width), height(height) {
	if (input.hovers && !memory->isTyping && input.dragPart == nullptr) {
		UiMemory::Place* place = memory->findPlace(input.pointerX, input.pointerY);
		if (place != nullptr && place->hovers) {
			memory->focusAt(input.pointerX, input.pointerY);
			if (place->index >= 0) memory->numbers->put(place->id, Integer(place->index));
		}
	}
	if (!input.tapped) return;
	UiMemory::Place* place = memory->findPlace(input.tapX, input.tapY);
	if (place == nullptr) return;
	tappedId = place->id;
	tappedIndex = place->index;
	tappedAgain = memory->has(place->id);
	secondTap = input.isSecondTap;
	if (place->index < 0) memory->focusAt(input.tapX, input.tapY);
	else memory->focus = place->id;
}

void ModUi::add(Element* element) {
	if (elements->size() >= MAX_ELEMENTS) throw new IllegalStateException(u"a screen can only have "_s + MAX_ELEMENTS + u" parts"_s);
	elements->add(element);
}

void ModUi::addFill(int x, int y, int width, int height, int color, double opacity) {
	if (width <= 0 || height <= 0) return;
	auto* element = new Element();
	element->x = x;
	element->y = y;
	element->width = width;
	element->height = height;
	element->color = color;
	element->opacity = opacity;
	add(element);
}

void ModUi::addText(String text, int x, int y, int color) {
	if (text.isEmpty() || y >= height || y <= -LETTER) return;
	auto* element = new Element();
	element->kind = Element::Text;
	element->text = text;
	element->x = x;
	element->y = y;
	element->color = color < 0 ? Color::WHITE : color;
	add(element);
}

void ModUi::addIcon(String item, int x, int y) {
	SpriteLinker::LinkedSprite* sprite = item == nullptr ? nullptr : findIcon(item);
	if (sprite == nullptr) return;
	auto* element = new Element();
	element->kind = Element::Icon;
	element->sprite = sprite;
	element->x = x;
	element->y = y;
	add(element);
}

void ModUi::addFrame(int x, int y, int width, int height) {
	auto* element = new Element();
	element->kind = Element::Frame;
	element->x = x;
	element->y = y;
	element->width = Math::max(width, 2 * BOX);
	element->height = Math::max(height, 2 * BOX);
	add(element);
}

void ModUi::addPlace(String id, int index, int x, int y, int width, int height, bool focusable) {
	if (index < 0) {
		for (UiMemory::Place* other : *places) {
			if (other->index < 0 && other->id.equals(id)) throw new IllegalArgumentException(u"two parts have the name \""_s + id + u"\""_s);
		}
	}
	auto* place = new UiMemory::Place();
	place->id = id;
	place->index = index;
	place->x = x;
	place->y = y;
	place->width = width;
	place->height = height;
	place->focusable = focusable;
	places->add(place);
}

String ModUi::fit(String text, int width) {
	const int letters = Math::max(0, width / LETTER);
	return text.length() <= letters ? text : text.substring(0, letters);
}

// Places

void ModUi::window(String title, int x, int y, int width, int height) {
	addFrame(x, y, width, height);
	newWindow = new UiMemory::Window(x, y, width, height);
	columns.clear();
	region = {x + BOX, y + BOX, width - 2 * BOX, y + height - BOX - ROW};
	hintX = region.x;
	hintY = region.bottom;
	if (!title.isEmpty()) {
		addText(fit(title, region.width), region.x, region.y, Color::YELLOW);
		region.y += ROW + GAP;
	}
}

void ModUi::panel(int x, int y, int width, int height, int color, double opacity) {
	addFill(x, y, width, height, color, opacity);
	at(x + GAP, y + GAP, width - 2 * GAP, height - 2 * GAP);
}

void ModUi::at(int x, int y, int width, int height) {
	columns.clear();
	region = {x, y, Math::max(width, 0), y + Math::max(height, 0)};
}

void ModUi::startColumns(const std::vector<double>& weights) {
	if (columns.size() >= 4) throw new IllegalStateException(u"there are too many columns inside of columns"_s);
	const double total = std::accumulate(weights.begin(), weights.end(), 0.0);
	const int space = region.width - LETTER * static_cast<int>(weights.size() - 1);
	Columns added {region, {}, 0, region.y, region.y};
	for (double weight : weights) added.widths.push_back(Math::max(0, static_cast<int>(space * weight / total)));
	region.width = added.widths[0];
	columns.push_back(added);
}

void ModUi::nextColumn() {
	if (columns.empty() || columns.back().current + 1 >= columns.back().widths.size()) throw new IllegalStateException(u"there is no next column"_s);
	Columns& now = columns.back();
	now.lowest = Math::max(now.lowest, region.y);
	region.x += now.widths[now.current++] + LETTER;
	region.y = now.top;
	region.width = now.widths[now.current];
}

void ModUi::endColumns() {
	if (columns.empty()) throw new IllegalStateException(u"no columns were started"_s);
	const int lowest = Math::max(columns.back().lowest, region.y);
	region = columns.back().outer;
	region.y = lowest;
	columns.pop_back();
}

void ModUi::space(int pixels) { region.y += pixels; }

void ModUi::separator() {
	if (region.y + 5 > region.bottom) return;
	addFill(region.x, region.y + 2, region.width, 1, LINE);
	region.y += 6;
}

// What only shows something

void ModUi::text(String text, const TextOptions& options) {
	int left = region.x, space = region.width;
	if (options.icon != nullptr) {
		if (region.y + LETTER <= region.bottom) addIcon(options.icon, left, region.y);
		left += LETTER + GAP;
		space -= LETTER + GAP;
	}
	String value = fit(options.value, space);
	if (!value.isEmpty()) {
		if (region.y + LETTER <= region.bottom) {
			addText(value, region.x + region.width - value.length() * LETTER, region.y, options.valueColor < 0 ? options.color : options.valueColor);
		}
		space -= (value.length() + 1) * LETTER;
	}
	Array<String> lines = Array<String> {fit(text, space)};
	if (options.wrap && text.length() * LETTER > space) {
		if (space < LETTER) return;
		lines = Font::getLines(text, space, INT16_MAX, 0);
	}
	int start = options.start;
	for (int i = 0; i < Math::min(lines.length, options.maxLines) && region.y + LETTER <= region.bottom; i++) {
		String line = fit(lines[i], space);
		const int x = options.center ? left + (space - line.length() * LETTER) / 2 : left;
		if (options.shadow) addText(line, x + 1, region.y + 1, Color::BLACK);
		const int split = Math::min(start, line.length());
		if (split > 0) addText(line.substring(0, split), x, region.y, options.startColor);
		addText(line.substring(split), x + split * LETTER, region.y, options.color);
		start -= split;
		region.y += ROW;
	}
	if (lines.length == 0) region.y += ROW;
}

void ModUi::bar(double part, int color) {
	if (region.y + 5 > region.bottom) return;
	addFill(region.x, region.y, region.width, 4, FILL);
	addFill(region.x, region.y, static_cast<int>(region.width * std::clamp(part, 0.0, 1.0)), 4, color < 0 ? Color::GREEN : color);
	region.y += 6;
}

void ModUi::icon(String item) {
	if (region.y + CELL > region.bottom) return;
	auto* cell = new UiCell();
	cell->icon = item;
	addCell(cell, region.x, region.y, false);
	region.y += CELL;
}

// What the player uses

void ModUi::addCell(UiCell* cell, int x, int y, bool selected) {
	if (selected) addFill(x - 1, y - 1, CELL, CELL, 0xFFFFFF);
	const int fill = selected ? FILL_SELECTED : FILL;
	addFill(x, y, 16, 16, fill);
	if (cell->mark) addFill(x, y, 16, 1, LINE);
	const bool counted = cell->count > 1;
	addIcon(cell->icon, counted ? x + 1 : x + 4, counted ? y + 1 : y + 4);
	if (cell->dim) addFill(x, y, 16, 16, fill, 0.65);
	if (counted) {
		String count = str(Math::min(cell->count, 999));
		addText(count, x + 17 - count.length() * LETTER, y + 8, cell->dim ? Color::GRAY : Color::WHITE);
	}
	if (cell->bar >= 0 && cell->bar < 1) {
		const int length = Math::max(1, static_cast<int>(cell->bar * 14));
		addFill(x + 1, y + 14, 14, 1, 0x000000);
		addFill(x + 1, y + 14, length, 1, cell->bar > 0.5 ? 0x50DC50 : cell->bar > 0.2 ? 0xFFFF00 : 0xE64646);
	}
}

int ModUi::tabs(String id, Array<UiCell*> names, int first) {
	if (names.length == 0) return -1;
	const int before = std::clamp(memory->getNumber(id, first), 0, names.length - 1);
	int selected = before;
	if (tappedId != nullptr && tappedId.equals(id) && tappedIndex >= 0) selected = Math::min(tappedIndex, names.length - 1);
	int turn = input.turn;
	if (memory->has(id)) {
		turn += input.moveX;
		input.moveX = 0;
	}
	selected = modulo(selected + turn, names.length);
	if (selected != before) {
		Sound::play(u"select"_s);
		if (!memory->has(id) || tappedId != nullptr) memory->focus = nullptr; // The first part of the new tab gets it.
		input.moveY = 0;
		input.confirm = false;
	}
	memory->numbers->put(id, Integer(selected));

	addPlace(id, -1, region.x, region.y, region.width, 14, true);
	places->get(places->size() - 1)->isTabs = true;
	int x = region.x;
	for (int i = 0; i < names.length; i++) {
		UiCell* tab = names[i];
		const bool hasIcon = tab->icon != nullptr, showsText = i == selected || !hasIcon;
		const int needed = (hasIcon ? 16 : 6) + (showsText ? tab->text.length() * LETTER + (hasIcon ? GAP : 0) : 0);
		const int tabWidth = Math::min(needed, region.x + region.width - x);
		if (tabWidth < 16) break;
		if (i == selected && memory->has(id)) addFill(x - 1, region.y - 1, tabWidth + 2, 16, 0xFFFFFF);
		addFill(x, region.y, tabWidth, 14, i == selected ? FILL_SELECTED : FILL);
		if (hasIcon) addIcon(tab->icon, x + 4, region.y + 3);
		if (showsText) {
			const int left = hasIcon ? 16 : 3;
			addText(fit(tab->text, tabWidth - left), x + left, region.y + 3, i == selected ? Color::YELLOW : Color::GRAY);
		}
		addPlace(id, i, x, region.y, tabWidth, 14, false);
		x += tabWidth + 4;
	}
	region.y += 20;
	return selected;
}

/** Applies the input to the selection of a grid or, with one column, of a list. Returns it, and the first row that is visible. */
int ModUi::select(String id, int count, int perRow, int visibleRows, int& top) {
	if (count == 0) {
		top = 0;
		return -1;
	}
	const int before = std::clamp(memory->getNumber(id, 0), 0, count - 1);
	int selected = before;
	bool confirmed = false;
	if (memory->focus == nullptr) memory->focus = id;
	if (memory->has(id)) {
		if (input.moveX != 0 && perRow > 1) {
			const int column = selected % perRow + input.moveX;
			if (column >= 0 && column < perRow && selected + input.moveX < count) {
				selected += input.moveX;
				input.moveX = 0;
			}
		}
		if (input.moveY != 0) {
			const int next = selected + input.moveY * perRow;
			if (next >= 0 && next < count) {
				selected = next;
				input.moveY = 0;
			} else if (input.moveY > 0 && selected / perRow < (count - 1) / perRow) { // The last row is shorter.
				selected = count - 1;
				input.moveY = 0;
			}
		}
		if (input.scroll != 0) {
			selected = std::clamp(selected + input.scroll * perRow, 0, count - 1);
			input.scroll = 0;
		}
		confirmed = input.confirm;
	}
	if (tappedId != nullptr && tappedId.equals(id) && tappedIndex >= 0 && tappedIndex < count) {
		confirmed = tappedAgain && tappedIndex == before && !secondTap;
		selected = tappedIndex;
	}
	if (selected != before) Sound::play(u"select"_s);
	if (confirmed) activated = id;
	memory->numbers->put(id, Integer(selected));

	String topId = id + u"\ttop"_s;
	const int rows = (count + perRow - 1) / perRow, row = selected / perRow;
	top = std::clamp(memory->getNumber(topId, 0), Math::max(0, row - visibleRows + 1), row);
	top = std::clamp(top, 0, Math::max(0, rows - visibleRows));
	memory->numbers->put(topId, Integer(top));
	return selected;
}

void ModUi::addDrag(UiCell* cell, int x, int y) {
	UiMemory::Place* place = places->get(places->size() - 1);
	place->canDrag = cell->icon != nullptr;
	place->canDrop = true;
	if (input.dragPart == nullptr) return;
	if (input.dragPart.equals(place->id) && input.dragIndex == place->index && cell->icon != nullptr) {
		if (memory->draggedIcon == nullptr) memory->draggedIcon = cell->icon;
		if (memory->draggedIcon.equals(cell->icon)) dragged = cell;
		addFill(x, y, 16, 16, FILL, 0.65);
	} else if (place->contains(input.pointerX, input.pointerY)) { // Where it would go
		addFill(x, y, 16, 1, Color::YELLOW);
		addFill(x, y + 15, 16, 1, Color::YELLOW);
		addFill(x, y + 1, 1, 14, Color::YELLOW);
		addFill(x + 15, y + 1, 1, 14, Color::YELLOW);
	}
}

int ModUi::grid(String id, Array<UiCell*> cells, int perRow, int rows, bool canDrag) {
	perRow = std::clamp(perRow, 1, Math::max(1, (region.width + GAP) / CELL));
	const int fitting = Math::max(1, (region.bottom - region.y + GAP) / CELL);
	const int visibleRows = rows <= 0 ? fitting : Math::min(rows, fitting);
	int top = 0;
	const int selected = select(id, cells.length, perRow, visibleRows, top);
	const int allRows = (cells.length + perRow - 1) / perRow;
	addPlace(id, -1, region.x, region.y, perRow * CELL, visibleRows * CELL, cells.length > 0);
	if (canDrag) {
		places->get(places->size() - 1)->canDrop = true;
		if (input.dragPart != nullptr && input.dragPart.equals(id) && input.dragIndex >= 0 && input.dragIndex < cells.length) { // It can be scrolled out of sight.
			UiCell* cell = cells[input.dragIndex];
			if (cell->icon != nullptr && cell->icon.equals(memory->draggedIcon)) dragged = cell;
		}
	}
	for (int i = top * perRow; i < Math::min(cells.length, (top + visibleRows) * perRow); i++) {
		const int x = region.x + i % perRow * CELL, y = region.y + (i / perRow - top) * CELL;
		addCell(cells[i], x, y, i == selected && memory->has(id) && !input.isHud);
		addPlace(id, i, x, y, CELL, CELL, false);
		places->get(places->size() - 1)->hovers = true;
		places->get(places->size() - 1)->scrolls = allRows > visibleRows;
		if (canDrag) addDrag(cells[i], x, y);
	}
	if (allRows > visibleRows) { // Which part of all rows is visible
		const int length = visibleRows * CELL - GAP, x = region.x + perRow * CELL;
		addFill(x, region.y, 2, length, FILL);
		addFill(x, region.y + length * top / allRows, 2, Math::max(2, length * visibleRows / allRows), LINE);
	}
	region.y += Math::min(rows <= 0 ? allRows : rows, visibleRows) * CELL + GAP;
	return selected;
}

void ModUi::slot(String id, UiCell* cell, String label) {
	if (region.y + CELL > region.bottom + GAP) return;
	if (memory->focus == nullptr) memory->focus = id;
	const bool hasFocus = memory->has(id);
	const bool tapped = tappedId != nullptr && tappedId.equals(id) && tappedAgain && !secondTap;
	if ((hasFocus && input.confirm) || tapped) activated = id;
	addCell(cell, region.x, region.y, hasFocus && !input.isHud);
	addText(fit(label, region.width - CELL - GAP), region.x + CELL + GAP, region.y + 4, cell->icon == nullptr ? Color::GRAY : cell->color);
	addPlace(id, -1, region.x, region.y, CELL, CELL, true);
	places->get(places->size() - 1)->hovers = true;
	addDrag(cell, region.x, region.y);
	region.y += CELL + GAP;
}

int ModUi::list(String id, Array<UiCell*> cells, int rows) {
	const int fitting = Math::max(1, (region.bottom - region.y) / ROW);
	const int visibleRows = rows <= 0 ? fitting : Math::min(rows, fitting);
	int top = 0;
	const int selected = select(id, cells.length, 1, visibleRows, top);
	addPlace(id, -1, region.x, region.y, region.width, visibleRows * ROW, cells.length > 0);
	const bool scrolls = cells.length > visibleRows;
	for (int i = top; i < Math::min(cells.length, top + visibleRows); i++) {
		UiCell* cell = cells[i];
		const int y = region.y + (i - top) * ROW;
		if (i == selected) addFill(region.x, y - 1, region.width - (scrolls ? 4 : 0), ROW, memory->has(id) ? FILL_SELECTED : FILL);
		int left = region.x + 1, space = region.width - (scrolls ? 6 : 2);
		if (cell->icon != nullptr) {
			addIcon(cell->icon, left, y);
			left += LETTER + GAP;
			space -= LETTER + GAP;
		}
		String value = fit(cell->value, space);
		if (!value.isEmpty()) {
			addText(value, left + space - value.length() * LETTER, y, cell->valueColor < 0 ? Color::GRAY : cell->valueColor);
			space -= (value.length() + 1) * LETTER;
		}
		addText(fit(cell->text, space), left, y, cell->dim ? Color::GRAY : cell->color);
		addPlace(id, i, region.x, y - 1, region.width, ROW, false);
		places->get(places->size() - 1)->hovers = true;
	}
	if (scrolls) {
		const int length = visibleRows * ROW - GAP, x = region.x + region.width - 2;
		addFill(x, region.y, 2, length, FILL);
		addFill(x, region.y + length * top / cells.length, 2, Math::max(2, length * visibleRows / cells.length), LINE);
	}
	region.y += Math::min(rows <= 0 ? cells.length : rows, visibleRows) * ROW + GAP;
	return selected;
}

bool ModUi::button(String id, String label, String icon) {
	if (region.y + 15 > region.bottom) return false;
	if (memory->focus == nullptr) memory->focus = id;
	const bool hasFocus = memory->has(id), tapped = tappedId != nullptr && tappedId.equals(id);
	if ((hasFocus && input.confirm) || tapped) activated = id;
	if (hasFocus) addFill(region.x - 1, region.y - 1, region.width + 2, 15, 0xFFFFFF);
	addFill(region.x, region.y, region.width, 13, hasFocus ? FILL_SELECTED : FILL);
	int left = region.x + 3, space = region.width - 4;
	if (icon != nullptr) {
		addIcon(icon, left, region.y + 3);
		left += LETTER + GAP;
		space -= LETTER + GAP;
	}
	addText(fit(label, space), left, region.y + 3, hasFocus ? Color::YELLOW : Color::WHITE);
	addPlace(id, -1, region.x, region.y, region.width, 13, true);
	places->get(places->size() - 1)->hovers = true;
	region.y += 16;
	return isActivated(id);
}

bool ModUi::toggle(String id, String label, bool first) {
	bool on = memory->getNumber(id, first ? 1 : 0) != 0;
	const int before = elements->size();
	if (button(id, label, nullptr)) on = !on;
	memory->numbers->put(id, Integer(on ? 1 : 0));
	if (elements->size() > before) { // A small box at the right side
		const int x = region.x + region.width - 10, y = region.y - 14;
		addFill(x, y, 8, 8, 0xFFFFFF);
		addFill(x + 1, y + 1, 6, 6, on ? 0x50DC50 : 0x000000);
	}
	return on;
}

String ModUi::field(String id, String hint, int maxLength) {
	String text = memory->texts->getOrDefault(id, u""_s);
	if (memory->focus == nullptr) memory->focus = id;
	const bool hasFocus = memory->has(id);
	if (hasFocus && startFocus != nullptr && startFocus.equals(id)) {
		if (!input.typed.isEmpty()) {
			StringBuilder* typed = new StringBuilder();
			for (char16_t c : input.typed.toCharArray()) {
				if (c == u'\b' || (c >= u' ' && c != u'\x7F' && c != Color::COLOR_CHAR)) typed->append(c);
			}
			text = InputHandler::handleBackspaceChars(text + typed->toString());
		}
		input.moveX = 0;
		if (input.confirm) activated = id;
	}
	if (text.length() > maxLength) text = text.substring(0, maxLength);
	memory->texts->put(id, text);

	if (region.y + 13 > region.bottom + ROW) return text; // It may use the row of the hints.
	addFill(region.x, region.y, region.width, 13, hasFocus ? FILL_SELECTED : FILL);
	const int letters = Math::max(1, (region.width - 8) / LETTER);
	if (text.isEmpty() && !hasFocus) {
		addText(fit(hint, region.width - 8), region.x + 4, region.y + 3, Color::GRAY);
	} else {
		String shown = hasFocus ? text + u"_"_s : text;
		addText(shown.length() > letters ? shown.substring(shown.length() - letters) : shown, region.x + 4, region.y + 3, Color::WHITE);
	}
	addPlace(id, -1, region.x, region.y, region.width, 13, true);
	places->get(places->size() - 1)->isField = true;
	region.y += 15;
	return text;
}

bool ModUi::hint(String action, String key, String label, String heldAction) {
	String id = u"\tkey "_s + action;
	const bool tapped = tappedId != nullptr && tappedId.equals(id);
	if (!action.equalsIgnoreCase(u"SELECT"_s) && touchActions->size() < MAX_TOUCH_ACTIONS) {
		touchActions->add(new TouchAction(label, action, heldAction));
	}
	if (hintY < 0) return tapped;
	String shown = input.isTouch ? label : key + u" "_s + label;
	const int right = region.x + region.width;
	const int hintWidth = shown.length() * LETTER;
	if (hintX + hintWidth <= width - BOX && hintX <= right) {
		if (!input.isTouch) addText(key, hintX, hintY, Color::WHITE);
		addText(label, hintX + hintWidth - label.length() * LETTER, hintY, Color::GRAY);
		addPlace(id, -1, hintX, hintY - 2, hintWidth, LETTER + 4, false);
		hintX += hintWidth + 2 * LETTER;
	}
	return tapped;
}

int ModUi::getTapped(String id, bool withSecondButton) {
	return tappedId != nullptr && tappedId.equals(id) && secondTap == withSecondButton ? Math::max(tappedIndex, 0) : -1;
}

bool ModUi::getDrop(Drop& drop) {
	if (!input.dropped || dragged == nullptr) return false;
	drop.from = input.dragPart;
	drop.index = Math::max(input.dragIndex, 0);
	drop.one = input.dragsOne;
	UiMemory::Place* place = memory->findPlace(input.pointerX, input.pointerY); // What the player saw
	if (place != nullptr && place->canDrop) {
		drop.to = place->id;
		drop.toIndex = place->index;
		return !(place->id.equals(input.dragPart) && place->index == input.dragIndex);
	}
	UiMemory::Window* window = memory->window;
	return window != nullptr && (input.pointerX < window->x || input.pointerY < window->y || input.pointerX >= window->x + window->width
		|| input.pointerY >= window->y + window->height);
}

void ModUi::remember(String name, Object* value) {
	if (value != nullptr && !memory->kept->containsKey(name) && memory->kept->size() >= MAX_KEPT) {
		throw new IllegalStateException(u"a screen can only remember "_s + MAX_KEPT + u" things"_s);
	}
	memory->kept->put(name, value);
}

Object* ModUi::recall(String name) { return memory->kept->get(name); }

// The HUD

void ModUi::hidePart(String part) {
	if (hiddenParts == nullptr) hiddenParts = new HashSet<String>();
	hiddenParts->add(part);
}

void ModUi::movePart(String part, int x, int y) {
	if (movedParts == nullptr) movedParts = new HashMap<String, Array<int>>();
	movedParts->put(part, Array<int> {x, y});
}

/** How far away a part is in a direction, or -1 if it is not there. */
static int distance(UiMemory::Place* from, UiMemory::Place* to, int moveX, int moveY) {
	auto gap = [](int start, int size, int otherStart, int otherSize) { return Math::max(0, Math::max(otherStart - start - size, start - otherStart - otherSize)); };
	const int ahead = moveX != 0 ? (moveX > 0 ? to->x - from->x : from->x - to->x) : (moveY > 0 ? to->y - from->y : from->y - to->y);
	if (ahead <= 0) return -1;
	const int across = moveX != 0 ? gap(from->y, from->height, to->y, to->height) : gap(from->x, from->width, to->x, to->width);
	if (moveX != 0 && across > 0) return -1; // Left and right stay in the same rows.
	return ahead + 2 * across;
}

void ModUi::finish() {
	UiMemory::Place *focused = nullptr, *first = nullptr;
	for (UiMemory::Place* place : *places) {
		if (!place->focusable) continue;
		if (memory->has(place->id)) focused = place;
		if (first == nullptr || (first->isTabs && !place->isTabs)) first = place;
	}
	if (focused == nullptr) {
		focused = first;
	} else if (input.moveX != 0 || input.moveY != 0) {
		UiMemory::Place* next = nullptr;
		int best = INT32_MAX;
		for (UiMemory::Place* place : *places) {
			if (!place->focusable || place == focused) continue;
			const int found = distance(focused, place, input.moveX, input.moveX != 0 ? 0 : input.moveY);
			if (found >= 0 && found < best) {
				best = found;
				next = place;
			}
		}
		if (next != nullptr) {
			focused = next;
			Sound::play(u"select"_s);
		}
	}
	memory->focus = focused == nullptr ? String(nullptr) : focused->id;
	memory->isTyping = focused != nullptr && focused->isField;
	memory->typingBottom = memory->isTyping ? focused->y + focused->height : 0;
	if (dragged != nullptr && !input.dropped) { // Above a finger, so that it is visible
		const int x = std::clamp(input.pointerX - 8, 0, Math::max(0, width - 17)), y = std::clamp(input.pointerY - (input.isFinger ? 26 : 8), 0, Math::max(0, height - 17));
		auto* cell = new UiCell();
		cell->icon = dragged->icon;
		cell->count = input.dragsOne ? 1 : dragged->count;
		addCell(cell, x, y, false);
	}
	if (input.dragPart == nullptr || input.dropped) memory->draggedIcon = nullptr;
	memory->window = newWindow;
	memory->places = places;
	memory->ticks++;
	memory->touchActions = touchActions->toArray();
}

void ModUi::render(Screen* screen) {
	for (Element* element : *elements) element->render(screen);
}

} // namespace minicraft

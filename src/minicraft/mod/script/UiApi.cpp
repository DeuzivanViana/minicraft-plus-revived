// The object `ui` that functions of an interface get. See docs/modding.md.

#include "minicraft/core/Game.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/furniture/Chest.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/Recipe.h"
#include "minicraft/item/StackableItem.h"
#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/script/ApiValues.h"
#include "minicraft/mod/script/ModScripts.h"
#include "minicraft/mod/ui/ModInterface.h"
#include "minicraft/mod/ui/ModScreen.h"
#include "minicraft/multiplayer/Host.h"
#include "minicraft/screen/AchievementsDisplay.h"
#include "minicraft/screen/ContainerDisplay.h"
#include "minicraft/screen/CraftingDisplay.h"
#include "minicraft/screen/QuestsDisplay.h"
#include "minicraft/util/Achievement.h"

#include <algorithm>

namespace minicraft {

using script::Arguments;
using script::Error;
using script::Value;

static constexpr int MAX_TEXT = 2000, MAX_PLACE = 10'000, MAX_COLOR = 0xFFFFFF;

String api::readAction(const Arguments& arguments, size_t index) {
	const std::string name = arguments.text(index, 40);
	const bool valid = std::all_of(name.begin(), name.end(), [](char c) {
		return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '/';
	});
	if (name.empty() || !valid) throw Error("\"" + name + "\" is not the name of an action or a key");
	return String::fromUtf8(name);
}

/** The id of a part. */
static String readId(const Arguments& arguments) {
	const std::string id = arguments.text(1, api::MAX_NAME);
	if (id.empty() || id.find('\t') != std::string::npos) throw Error("the id of a part needs at least one letter");
	return String::fromUtf8(id);
}

static String toText(const std::string& text) {
	if (text.size() > MAX_TEXT) throw Error("a text can only have " + std::to_string(MAX_TEXT) + " bytes");
	String result = String::fromUtf8(text);
	return result.replace(u'\t', u' ').replace(u'\r', u' ');
}

static String readLine(const Value& value, const char* what) {
	if (value.isNil()) return u""_s;
	if (value.kind == Value::Kind::Number) {
		const double number = value.number;
		return std::floor(number) == number && std::fabs(number) < 1e15 ? String::valueOf(static_cast<int64_t>(number)) : u""_s + number;
	}
	if (value.kind != Value::Kind::Text) throw Error(std::string("\"") + what + "\" has to be a text or a number");
	return toText(value.text).replace(u'\n', u' ');
}

static double numberOr(const Value* value, double fallback, double min, double max, const char* what) {
	if (value == nullptr || value->isNil()) return fallback;
	if (value->kind != Value::Kind::Number || !(value->number >= min && value->number <= max)) {
		throw Error(std::string("\"") + what + "\" has to be a number from " + std::to_string(static_cast<int64_t>(min)) + " to " + std::to_string(static_cast<int64_t>(max)));
	}
	return value->number;
}

static double field(const Value& table, const char* name, double fallback, double min, double max) { return numberOr(table.find(name), fallback, min, max, name); }
static int color(const Value& table, const char* name) { return static_cast<int>(field(table, name, -1, 0, MAX_COLOR)); }
static bool flag(const Value& table, const char* name) {
	const Value* value = table.find(name);
	return value != nullptr && value->isTrue();
}
static String line(const Value& table, const char* name) {
	const Value* value = table.find(name);
	return value == nullptr ? u""_s : readLine(*value, name);
}
static String iconOf(const Value& table) {
	String icon = line(table, "icon");
	return icon.isEmpty() ? String(nullptr) : icon;
}

/** An argument with named options, which can be missing. */
static const Value& options(const Arguments& arguments, size_t index) {
	static const Value NONE;
	const Value& value = arguments.get(index);
	if (value.isNil() || (value.kind == Value::Kind::List && value.list.empty())) return NONE;
	if (value.kind != Value::Kind::Table) throw Error("argument " + std::to_string(index) + " has to be a table with named options");
	return value;
}

static UiCell* readCell(const Value& value, bool textIsIcon) {
	auto* cell = new UiCell();
	if (value.kind == Value::Kind::Table) {
		cell->icon = iconOf(value);
		cell->text = line(value, "text");
		cell->value = line(value, "value");
		cell->count = static_cast<int>(field(value, "count", 1, 0, 1e6));
		cell->color = color(value, "color");
		cell->valueColor = color(value, "valueColor");
		cell->bar = field(value, "bar", -1, 0, 1);
		cell->dim = flag(value, "dim");
		cell->mark = flag(value, "mark");
	} else if (value.isNil() || (value.kind == Value::Kind::List && value.list.empty())) {
		return cell; // An empty place
	} else if (textIsIcon) {
		cell->icon = readLine(value, "icon");
	} else {
		cell->text = readLine(value, "text");
	}
	return cell;
}

/** Reads what a list, a grid or tabs show. A text alone is a text there, but an item in a grid. */
static Array<UiCell*> readCells(const Arguments& arguments, size_t index, bool textIsIcon) {
	const Value& list = arguments.get(index);
	if (list.kind != Value::Kind::List) throw Error("argument " + std::to_string(index) + " has to be a list, 1 to n, which is not too large");
	Array<UiCell*> cells(static_cast<int>(list.list.size()));
	for (int i = 0; i < cells.length; i++) cells[i] = readCell(list.list[static_cast<size_t>(i)], textIsIcon);
	return cells;
}

static std::string localize(String key) { return Localization::getLocalized(key, Array<Object*>()).toUtf8(); }

/** Indexes start at 1 in scripts. */
static Value toIndex(int index) { return index < 0 ? Value() : Value(index + 1); }

Value ModScripts::runUi(String name, String function, ModUi* ui, ModScreen* screen, String text) {
	ModUi* outerUi = this->ui;
	ModScreen* outerScreen = this->screen;
	const int outerNumber = uiNumber;
	static int lastNumber = 0;
	this->ui = ui;
	this->screen = screen;
	uiNumber = ++lastNumber;
	Value result = call(name, function.toUtf8().c_str(), {Value::object(uiType, uiNumber), toValue(Game::player), text.toUtf8()});
	this->ui = outerUi;
	this->screen = outerScreen;
	uiNumber = outerNumber;
	return result;
}

ModUi* ModScripts::requireUi(const Arguments& arguments) {
	if (arguments.object(0, uiType) != uiNumber || ui == nullptr) throw Error("\"ui\" can only be used in the function that got it");
	return ui;
}

ModScreen* ModScripts::requireScreen(const Arguments& arguments) {
	requireUi(arguments);
	if (screen == nullptr) throw Error("this only works in the function of a screen");
	return screen;
}

script::Function ModScripts::onUi(std::function<Value(ModUi*, const Arguments&)> function) {
	return guarded([this, function = std::move(function)](const Arguments& arguments) { return function(requireUi(arguments), arguments); });
}

/** The achievements or quests in a fixed order. */
template<class T> static ArrayList<T*>* sortedBy(Collection<T*>* values, String (*nameOf)(T*)) {
	auto* sorted = new TreeMap<String, T*>(lambda<Comparator<String>>([](String a, String b) -> int { return a.compareTo(b); }));
	for (T* value : *values) sorted->put(nameOf(value), value);
	auto* list = new ArrayList<T*>();
	for (T* value : *sorted->values()) list->add(value);
	return list;
}

static Value questOf(AdvancementElement* element) {
	return Value::tableOf({{"title", localize(element->key)}, {"description", localize(element->description)}, {"completed", element->isCompleted()},
		{"unlocked", element->isUnlocked()}, {"done", element->getNumCriteriaCompleted()}, {"total", element->getTotalNumCriteria()}});
}

void ModScripts::addUiType() {
	script::ObjectType type;
	type.name = "ui";
	type.get = [this](int64_t id, const std::string& field) -> Value {
		if (id != uiNumber || ui == nullptr) throw Error("\"ui\" can only be used in the function that got it");
		if (field == "width") return ui->width;
		if (field == "height") return ui->height;
		if (field == "typing") return ui->isTyping();
		if (field == "touch") return Game::input->getLastInputType() == 2;
		if (field == "ticks") return ui->getTicks();
		if (field == "covered") return Game::getDisplay() != nullptr;
		if (field == "station") {
			auto* crafting = screen == nullptr ? nullptr : dynamic_cast<CraftingDisplay*>(screen->getOriginal());
			return crafting == nullptr || crafting->isPersonal() ? Value() : Value(localize(crafting->getTitle()));
		}
		throw Error("\"ui\" has no field \"" + field + "\"");
	};
	auto add = [&](const char* name, std::function<Value(ModUi*, const Arguments&)> function) { type.methods.emplace_back(name, onUi(std::move(function))); };
	auto place = [](const Arguments& arguments, size_t index) { return arguments.integer(index, -MAX_PLACE, MAX_PLACE); };

	// Places
	add("window", [=](ModUi* ui, const Arguments& arguments) -> Value {
		ui->window(readLine(arguments.get(1), "title"), place(arguments, 2), place(arguments, 3), place(arguments, 4), place(arguments, 5));
		return {};
	});
	add("panel", [=](ModUi* ui, const Arguments& arguments) -> Value {
		const int fill = arguments.integer(5, 0, MAX_COLOR, ModUi::FILL);
		const double opacity = arguments.get(6).isNil() ? 1 : arguments.number(6, 0, 1);
		ui->panel(place(arguments, 1), place(arguments, 2), place(arguments, 3), place(arguments, 4), fill, opacity);
		return {};
	});
	add("at", [=](ModUi* ui, const Arguments& arguments) -> Value {
		ui->at(place(arguments, 1), place(arguments, 2), place(arguments, 3), place(arguments, 4));
		return {};
	});
	add("columns", [](ModUi* ui, const Arguments& arguments) -> Value {
		std::vector<double> weights;
		if (arguments.size() < 2 || arguments.size() > ModUi::MAX_COLUMNS + 1) throw Error("columns need 1 to 8 numbers for their widths");
		for (size_t i = 1; i < arguments.size(); i++) weights.push_back(arguments.number(i, 0.01, 1000));
		ui->startColumns(weights);
		return {};
	});
	add("nextColumn", [](ModUi* ui, const Arguments&) -> Value { return ui->nextColumn(), Value(); });
	add("endColumns", [](ModUi* ui, const Arguments&) -> Value { return ui->endColumns(), Value(); });
	add("space", [](ModUi* ui, const Arguments& arguments) -> Value { return ui->space(arguments.integer(1, -MAX_PLACE, MAX_PLACE, ModUi::ROW)), Value(); });
	add("separator", [](ModUi* ui, const Arguments&) -> Value { return ui->separator(), Value(); });

	// What only shows something
	add("text", [](ModUi* ui, const Arguments& arguments) -> Value {
		const Value& given = options(arguments, 2);
		ModUi::TextOptions read;
		read.color = color(given, "color");
		read.value = line(given, "value");
		read.valueColor = color(given, "valueColor");
		read.icon = iconOf(given);
		read.wrap = flag(given, "wrap");
		read.center = flag(given, "center");
		read.shadow = flag(given, "shadow");
		read.start = static_cast<int>(field(given, "start", 0, 0, MAX_TEXT));
		read.startColor = color(given, "startColor");
		read.maxLines = static_cast<int>(field(given, "lines", 20, 1, 20));
		const Value& text = arguments.get(1);
		ui->text(text.kind == Value::Kind::Text && read.wrap ? toText(text.text) : readLine(text, "text"), read);
		return {};
	});
	add("bar", [](ModUi* ui, const Arguments& arguments) -> Value { return ui->bar(arguments.number(1, -1e9, 1e9), arguments.integer(2, 0, MAX_COLOR, 0x50DC50)), Value(); });
	add("icon", [](ModUi* ui, const Arguments& arguments) -> Value { return ui->icon(readLine(arguments.get(1), "icon")), Value(); });

	// What the player uses
	add("tabs", [](ModUi* ui, const Arguments& arguments) -> Value {
		return toIndex(ui->tabs(readId(arguments), readCells(arguments, 2, false), arguments.integer(3, 1, ModUi::MAX_CELLS, 1) - 1));
	});
	add("grid", [](ModUi* ui, const Arguments& arguments) -> Value {
		return toIndex(ui->grid(readId(arguments), readCells(arguments, 2, true), arguments.integer(3, 1, 100, 9), arguments.integer(4, 0, 100, 0), flag(options(arguments, 5), "drag")));
	});
	add("slot", [](ModUi* ui, const Arguments& arguments) -> Value {
		return ui->slot(readId(arguments), readCell(arguments.get(2), true), readLine(arguments.get(3), "label")), Value();
	});
	add("dropped", [](ModUi* ui, const Arguments&) -> Value {
		ModUi::Drop drop;
		if (!ui->getDrop(drop)) return {};
		std::vector<std::pair<std::string, Value>> fields {{"from", drop.from.toUtf8()}, {"index", drop.index + 1}, {"one", drop.one}};
		if (drop.to != nullptr) fields.emplace_back("to", drop.to.toUtf8());
		if (drop.toIndex >= 0) fields.emplace_back("toIndex", drop.toIndex + 1);
		return Value::tableOf(std::move(fields));
	});
	add("tapped", [](ModUi* ui, const Arguments& arguments) -> Value {
		const Value& button = arguments.get(2);
		return toIndex(ui->getTapped(readId(arguments), button.kind == Value::Kind::Text && button.text == "right"));
	});
	add("list", [](ModUi* ui, const Arguments& arguments) -> Value {
		return toIndex(ui->list(readId(arguments), readCells(arguments, 2, false), arguments.integer(3, 0, 100, 0)));
	});
	add("button", [](ModUi* ui, const Arguments& arguments) -> Value {
		return ui->button(readId(arguments), readLine(arguments.get(2), "label"), iconOf(options(arguments, 3)));
	});
	add("toggle", [](ModUi* ui, const Arguments& arguments) -> Value { return ui->toggle(readId(arguments), readLine(arguments.get(2), "label"), arguments.get(3).isTrue()); });
	add("field", [](ModUi* ui, const Arguments& arguments) -> Value {
		const Value& given = options(arguments, 2);
		return ui->field(readId(arguments), line(given, "hint"), static_cast<int>(field(given, "max", 100, 1, 500))).toUtf8();
	});
	add("activated", [](ModUi* ui, const Arguments& arguments) -> Value { return ui->isActivated(readId(arguments)); });
	add("focused", [](ModUi* ui, const Arguments& arguments) -> Value { return ui->isFocused(readId(arguments)); });
	add("focus", [](ModUi* ui, const Arguments& arguments) -> Value { return ui->setFocus(readId(arguments)), Value(); });
	add("setText", [](ModUi* ui, const Arguments& arguments) -> Value { return ui->setText(readId(arguments), readLine(arguments.get(2), "text")), Value(); });
	add("select", [](ModUi* ui, const Arguments& arguments) -> Value { return ui->setSelected(readId(arguments), arguments.integer(2, 1, ModUi::MAX_CELLS) - 1), Value(); });

	add("remember", [](ModUi* ui, const Arguments& arguments) -> Value {
		const Value& value = arguments.get(2);
		if (value.kind == Value::Kind::Number) ui->remember(readId(arguments), box(value.number));
		else if (value.kind == Value::Kind::Text) ui->remember(readId(arguments), box(toText(value.text)));
		else if (value.isNil()) ui->remember(readId(arguments), nullptr);
		else throw Error("a screen can only remember numbers and texts");
		return {};
	});
	add("recall", [](ModUi* ui, const Arguments& arguments) -> Value {
		Object* value = ui->recall(readId(arguments));
		if (value == nullptr) return {};
		return isBoxed<double>(value) ? Value(unbox<double>(value)) : Value(unbox<String>(value).toUtf8());
	});

	// Keys and screens
	add("key", [this](ModUi* ui, const Arguments& arguments) -> Value {
		String action = api::readAction(arguments, 1);
		String key = Game::input->getMapping(action);
		if (key.equals(u"NO_KEY"_s)) {
			key = action;
			for (ContentMod::Key* modKey : *ModInterface::getKeys()) { // A guest only knows those of its own mods.
				if (modKey->action.equalsIgnoreCase(action)) key = modKey->key;
			}
		}
		if (key.indexOf(u'/') > 0) key = key.substring(0, key.indexOf(u'/')); // One of its keys is enough.
		const bool tapped = ui->hint(action, key, readLine(arguments.get(2), "label"), arguments.get(3).isNil() ? String(nullptr) : api::readAction(arguments, 3));
		return tapped || (screen != nullptr && screen->isPressed(action));
	});
	add("hints", [=](ModUi* ui, const Arguments& arguments) -> Value { return ui->placeHints(place(arguments, 1), place(arguments, 2)), Value(); });
	add("pressed", [this](ModUi*, const Arguments& arguments) -> Value { return requireScreen(arguments)->isPressed(api::readAction(arguments, 1)); });
	add("down", [this](ModUi*, const Arguments& arguments) -> Value { return requireScreen(arguments)->isDown(api::readAction(arguments, 1)); });
	add("open", [this](ModUi*, const Arguments& arguments) -> Value {
		String function = String::fromUtf8(arguments.text(1, api::MAX_NAME));
		if (mod->interfaceScript == nullptr || !has(mod->interfaceScript, function.toUtf8().c_str())) throw Error("the interface has no function \"" + function.toUtf8() + "\"");
		String text = arguments.get(2).isNil() ? u""_s : readLine(arguments.get(2), "text");
		if (screen != nullptr && Game::getDisplay() != screen) return false; // It opens something already.
		Game::setDisplay(new ModScreen(this, mod->interfaceScript, function, nullptr, text));
		return true;
	});
	add("close", [this](ModUi*, const Arguments& arguments) -> Value { return requireScreen(arguments)->close(), Value(); });
	add("sound", [this](ModUi*, const Arguments& arguments) -> Value {
		String sound = String::fromUtf8(arguments.text(1, api::MAX_NAME));
		if (mayAct()) Sound::play(mod->getSoundKey(sound));
		return {};
	});

	// The HUD
	add("hide", [](ModUi* ui, const Arguments& arguments) -> Value { return ui->hidePart(String::fromUtf8(arguments.text(1, api::MAX_NAME))), Value(); });
	add("move", [=](ModUi* ui, const Arguments& arguments) -> Value {
		ui->movePart(String::fromUtf8(arguments.text(1, api::MAX_NAME)), place(arguments, 2), place(arguments, 3));
		return {};
	});

	// What the screens of the game show
	add("recipes", [this](ModUi*, const Arguments& arguments) -> Value {
		std::vector<Value> recipes;
		for (Recipe* recipe : *requireScreen(arguments)->getRecipes()) {
			Item* product = recipe->getProduct();
			recipes.push_back(Value::tableOf({{"name", product->getName().toUtf8()}, {"title", api::titleOf(product)}, {"amount", recipe->getAmount()},
				{"canCraft", recipe->checkCanCraft(Game::player)}}));
		}
		return Value::listOf(std::move(recipes));
	});
	auto recipeAt = [this](const Arguments& arguments) -> Recipe* {
		ArrayList<Recipe*>* recipes = requireScreen(arguments)->getRecipes();
		const int index = arguments.integer(1, 1, 1'000'000);
		return index <= recipes->size() ? recipes->get(index - 1) : nullptr;
	};
	add("costs", [=](ModUi*, const Arguments& arguments) -> Value {
		Recipe* recipe = recipeAt(arguments);
		std::vector<Value> costs;
		if (recipe != nullptr) {
			for (auto* cost : *recipe->getCosts()->entrySet()) {
				Item* item = Items::get(cost->getKey());
				costs.push_back(Value::tableOf({{"name", item->getName().toUtf8()}, {"title", api::titleOf(item)}, {"have", Game::player->getInventory()->count(item)},
					{"need", static_cast<int>(cost->getValue())}}));
			}
		}
		return Value::listOf(std::move(costs));
	});
	add("craft", [=](ModUi*, const Arguments& arguments) -> Value {
		Recipe* recipe = recipeAt(arguments);
		if (recipe == nullptr || !CraftingDisplay::craft(recipe, Game::player)) return false;
		Sound::play(u"craft"_s);
		return true;
	});
	add("chestTitle", [this](ModUi*, const Arguments& arguments) -> Value {
		Chest* chest = requireScreen(arguments)->getChest();
		return chest == nullptr ? Value() : Value(localize(chest->name));
	});
	add("chestItems", [this](ModUi*, const Arguments& arguments) -> Value {
		Chest* chest = requireScreen(arguments)->getChest();
		if (chest == nullptr) return {};
		std::vector<Value> items;
		for (int i = 0; i < chest->getInventory()->invSize(); i++) items.push_back(api::itemOf(chest->getInventory()->get(i), i + 1));
		return Value::listOf(std::move(items));
	});
	auto transfer = [this](const Arguments& arguments, bool toChest) -> bool {
		Chest* chest = requireScreen(arguments)->getChest();
		const int index = arguments.integer(1, 1, 1'000'000);
		if (chest == nullptr || chest->isRemoved()) return false;
		Inventory *from = Game::player->getInventory(), *to = chest->getInventory();
		if (!toChest) std::swap(from, to);
		return index <= from->invSize() && ContainerDisplay::transfer(from, index - 1, to, arguments.get(2).isTrue());
	};
	add("store", [=](ModUi*, const Arguments& arguments) -> Value { return transfer(arguments, true); });
	add("takeOut", [=](ModUi*, const Arguments& arguments) -> Value { return transfer(arguments, false); });
	add("storeSame", [this](ModUi*, const Arguments& arguments) -> Value {
		Chest* chest = requireScreen(arguments)->getChest();
		if (chest == nullptr || chest->isRemoved()) return 0;
		Inventory *from = Game::player->getInventory(), *to = chest->getInventory();
		int stored = 0;
		for (int i = from->invSize() - 1; i >= 0; i--) {
			Item* item = from->get(i);
			if (!instanceOf<StackableItem>(item) || to->count(item) == 0) continue;
			const int before = from->count(item);
			ContainerDisplay::transfer(from, i, to, true);
			stored += before - from->count(item);
		}
		return stored;
	});
	add("quests", [](ModUi*, const Arguments&) -> Value {
		std::vector<Value> all;
		if (!unbox<bool>(Settings::get(u"quests"_s))) return {};
		for (Quest::QuestSeries* series : *sortedBy<Quest::QuestSeries>(QuestsDisplay::getSeries(), [](Quest::QuestSeries* series) { return series->key; })) {
			std::vector<Value> quests;
			for (Quest* quest : *sortedBy<Quest>(series->getSeriesQuests()->values(), [](Quest* quest) { return quest->key; })) quests.push_back(questOf(quest));
			Value value = questOf(series);
			value.fields.emplace_back("quests", Value::listOf(std::move(quests)));
			all.push_back(std::move(value));
		}
		return Value::listOf(std::move(all));
	});
	add("achievements", [](ModUi*, const Arguments&) -> Value {
		if (Host::getCurrent() != nullptr) return {}; // Those of the host are not theirs.
		std::vector<Value> all;
		for (Achievement* achievement : *sortedBy<Achievement>(AchievementsDisplay::getAll()->values(), [](Achievement* achievement) { return achievement->name; })) {
			all.push_back(Value::tableOf({{"title", localize(achievement->name)}, {"description", localize(achievement->description)},
				{"score", achievement->score}, {"unlocked", achievement->getUnlocked()}}));
		}
		return Value::listOf(std::move(all));
	});
	add("allItems", [](ModUi*, const Arguments& arguments) -> Value {
		String search = arguments.get(1).isNil() ? u""_s : String::fromUtf8(arguments.text(1, api::MAX_NAME)).toLowerCase();
		std::vector<Value> names;
		for (Item* item : *Items::getCreativeModeInventory()->getItems()) {
			if (names.size() < ModUi::MAX_CELLS && String::fromUtf8(api::titleOf(item)).toLowerCase().contains(search)) names.push_back(item->getName().toUtf8());
		}
		return Value::listOf(std::move(names));
	});
	add("describe", [this](ModUi*, const Arguments& arguments) -> Value {
		Item* item = mod->findItemOfAnyMod(String::fromUtf8(arguments.text(1, api::MAX_NAME)));
		if (item == nullptr) return {};
		Value value = api::itemOf(item, 0);
		value.fields.emplace_back("description", item->getDescription().toUtf8());
		return value;
	});
	uiType = environment->addType(std::move(type));
}

} // namespace minicraft

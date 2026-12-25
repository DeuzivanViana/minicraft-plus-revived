// What scripts can know about players and do with their items. See docs/modding.md.

#include "minicraft/core/Game.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/item/ArmorItem.h"
#include "minicraft/item/FoodItem.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/PotionType.h"
#include "minicraft/item/PowerGloveItem.h"
#include "minicraft/item/StackableItem.h"
#include "minicraft/item/TileItem.h"
#include "minicraft/item/ToolItem.h"
#include "minicraft/level/Level.h"
#include "minicraft/mod/ContentMod.h"
#include "minicraft/mod/script/ApiValues.h"
#include "minicraft/mod/script/ModScripts.h"
#include "minicraft/multiplayer/Host.h"

namespace minicraft {

using script::Arguments;
using script::Error;
using script::Value;

std::string api::titleOf(Item* item) {
	String title = instanceOf<StackableItem>(item) ? Localization::getLocalized(item->getName(), Array<Object*>()) : item->getDisplayName();
	return title.trim().toUtf8();
}

Value api::itemOf(Item* item, int index) {
	if (item == nullptr) return {};
	const char* kind = instanceOf<ToolItem>(item) ? "tool" : instanceOf<ArmorItem>(item) ? "armor" : instanceOf<FoodItem>(item) ? "food" : instanceOf<TileItem>(item) ? "tile" : "item";
	std::vector<std::pair<std::string, Value>> fields {{"name", item->getName().toUtf8()}, {"title", titleOf(item)}, {"kind", kind},
		{"count", instanceOf<StackableItem>(item) ? cast<StackableItem>(item)->count : 1}};
	if (index > 0) fields.emplace_back("index", index);
	if (instanceOf<ToolItem>(item) && cast<ToolItem>(item)->maxDur > 0) {
		auto* tool = cast<ToolItem>(item);
		fields.emplace_back("durability", static_cast<double>(tool->dur) / tool->maxDur);
	}
	if (instanceOf<ArmorItem>(item) && cast<ArmorItem>(item)->isWorn()) fields.emplace_back("durability", cast<ArmorItem>(item)->getLeft());
	if (instanceOf<ToolItem>(item) && cast<ToolItem>(item)->getDamage() > 0) fields.emplace_back("damage", cast<ToolItem>(item)->getDamage());
	return Value::tableOf(std::move(fields));
}

static Player* player(Mob* mob) {
	if (!instanceOf<Player>(mob)) throw Error("this only works with players");
	return cast<Player>(mob);
}

static bool isCreative() { return Game::isMode(u"minicraft.settings.mode.creative"_s); }

/** The item at an index that starts at 1, or null. */
static Item* itemAt(Player* player, int index) { return index <= player->getInventory()->invSize() ? player->getInventory()->get(index - 1) : nullptr; }

/** Puts an item into the inventory, at the place that another one left if it does not go on a stack. */
static void putBack(Player* player, Item* item, int index) {
	if (item == nullptr) return;
	Inventory* inventory = player->getInventory();
	const int before = inventory->invSize();
	player->tryAddToInvOrDrop(item);
	if (inventory->invSize() == before + 1) inventory->move(before, Math::min(index, before));
}

/** The order of the kinds when a player sorts the inventory. */
static int rankOf(Item* item) {
	return instanceOf<ToolItem>(item) ? 0 : instanceOf<ArmorItem>(item) ? 1 : instanceOf<FoodItem>(item) ? 2 : instanceOf<TileItem>(item) ? 4 : instanceOf<StackableItem>(item) ? 3 : 5;
}

bool ModScripts::getPlayerField(Mob* mob, const std::string& field, Value& value) {
	if (!instanceOf<Player>(mob)) return false;
	auto* self = cast<Player>(mob);
	if (field == "stamina") value = self->stamina;
	else if (field == "maxStamina") value = Player::maxStamina;
	else if (field == "hunger") value = self->hunger;
	else if (field == "maxHunger") value = Player::maxHunger;
	else if (field == "armor") value = self->armor;
	else if (field == "maxArmor") value = Player::maxArmor;
	else if (field == "armorItem") value = api::itemOf(self->curArmor, 0);
	else if (field == "held") value = api::itemOf(self->activeItem, 0);
	else if (field == "slots") value = self->getInventory()->getMaxSlots();
	else if (field == "score") value = self->getScore();
	else if (field == "isHost") value = Host::getName(self) == nullptr;
	else if (field == "homeX") value = self->spawnx * 16 + 8;
	else if (field == "homeY") value = self->spawny * 16 + 8;
	else if (field == "effects") {
		std::vector<Value> effects;
		for (auto* effect : *self->potioneffects->entrySet()) {
			effects.push_back(Value::tableOf({{"title", effect->getKey()->toString().toUtf8()},
				{"seconds", static_cast<int>(effect->getValue()) / Updater::normSpeed}, {"color", effect->getKey()->dispColor & 0xFFFFFF}}));
		}
		value = Value::listOf(std::move(effects));
	} else return false;
	return true;
}

void ModScripts::addPlayerMethods(script::ObjectType& type) {
	auto add = [&](const char* name, std::function<Value(Player*, const Arguments&)> function) {
		type.methods.emplace_back(name, guarded([this, function = std::move(function)](const Arguments& arguments) {
			return function(player(mob(arguments, 0)), arguments);
		}));
	};
	auto readIndex = [](const Arguments& arguments) { return arguments.integer(1, 1, 1'000'000); };

	add("items", [](Player* self, const Arguments&) -> Value {
		std::vector<Value> items;
		for (int i = 0; i < self->getInventory()->invSize(); i++) items.push_back(api::itemOf(self->getInventory()->get(i), i + 1));
		return Value::listOf(std::move(items));
	});
	add("count", [this](Player* self, const Arguments& arguments) -> Value {
		Item* item = mod->findItemOfAnyMod(String::fromUtf8(arguments.text(1, api::MAX_NAME)));
		return item == nullptr ? 0 : self->getInventory()->count(item);
	});
	// Each of these returns whether it did something. An index can be outdated, because the inventory changes while a screen is open.
	add("hold", [readIndex](Player* self, const Arguments& arguments) -> Value {
		Item* item = itemAt(self, readIndex(arguments));
		if (item == nullptr) return false;
		const int index = readIndex(arguments) - 1;
		Item* before = self->activeItem;
		self->activeItem = self->getInventory()->remove(index);
		putBack(self, before, index);
		return true;
	});
	add("swap", [readIndex](Player* self, const Arguments& arguments) -> Value {
		const int first = readIndex(arguments), second = arguments.integer(2, 1, 1'000'000);
		if (itemAt(self, first) == nullptr || itemAt(self, second) == nullptr) return false;
		self->getInventory()->swap(first - 1, second - 1);
		return true;
	});
	add("sort", [](Player* self, const Arguments& arguments) -> Value {
		const std::string by = arguments.get(1).isNil() ? "kind" : arguments.text(1, api::MAX_NAME);
		if (by != "kind" && by != "name") throw Error("items can only be sorted by \"kind\" or \"name\"");
		auto rank = [&](Item* item) { return by == "name" ? 0 : rankOf(item); };
		self->getInventory()->sort(lambda<Comparator<Item*>>([=](Item* a, Item* b) -> int {
			return rank(a) != rank(b) ? rank(a) - rank(b) : String::fromUtf8(api::titleOf(a)).compareTo(String::fromUtf8(api::titleOf(b)));
		}));
		return {};
	});
	add("wear", [readIndex](Player* self, const Arguments& arguments) -> Value {
		const int index = readIndex(arguments) - 1;
		Item* item = itemAt(self, index + 1);
		if (!instanceOf<ArmorItem>(item)) return false;
		auto* armor = cast<ArmorItem>(item->copy());
		armor->count = 1;
		ArmorItem* before = ArmorItem::takeOff(self);
		if (!armor->putOn(self)) {
			if (before != nullptr) before->putOn(self, true);
			return false;
		}
		auto* stack = cast<ArmorItem>(item);
		if (--stack->count <= 0) self->getInventory()->remove(index);
		putBack(self, before, index);
		return true;
	});
	add("takeOff", [](Player* self, const Arguments&) -> Value {
		ArmorItem* before = ArmorItem::takeOff(self);
		if (before == nullptr) return false;
		self->tryAddToInvOrDrop(before);
		return true;
	});
	add("putAway", [](Player* self, const Arguments&) -> Value {
		if (self->activeItem == nullptr) return false;
		Item* before = self->activeItem;
		self->activeItem = nullptr;
		self->tryAddToInvOrDrop(before);
		return true;
	});
	add("drop", [this, readIndex](Player* self, const Arguments& arguments) -> Value {
		if (arguments.get(1).kind == Value::Kind::Text) {
			if (arguments.text(1, 10) != "held") throw Error("only an index or \"held\" can be dropped");
			if (self->activeItem == nullptr || self->getLevel() == nullptr || !mayAct()) return false;
			Item* held = self->activeItem;
			self->activeItem = nullptr;
			if (!instanceOf<PowerGloveItem>(held)) self->getLevel()->dropItem(self->x, self->y, held);
			return true;
		}
		const int index = readIndex(arguments);
		Item* item = itemAt(self, index);
		if (item == nullptr || self->getLevel() == nullptr || !mayAct()) return false;
		Item* dropped = item->copy();
		if (!arguments.get(2).isTrue() && instanceOf<StackableItem>(item) && cast<StackableItem>(item)->count > 1) {
			cast<StackableItem>(dropped)->count = 1;
			cast<StackableItem>(item)->count--;
		} else {
			self->getInventory()->remove(index - 1);
		}
		self->getLevel()->dropItem(self->x, self->y, dropped);
		return true;
	});
	// Only in the creative mode, like in the inventory of the game
	add("delete", [readIndex](Player* self, const Arguments& arguments) -> Value {
		const int index = readIndex(arguments);
		Item* item = itemAt(self, index);
		if (item == nullptr || !isCreative()) return false;
		if (!arguments.get(2).isTrue() && instanceOf<StackableItem>(item) && cast<StackableItem>(item)->count > 1) cast<StackableItem>(item)->count--;
		else self->getInventory()->remove(index - 1);
		return true;
	});
	add("take", [this](Player* self, const Arguments& arguments) -> Value {
		if (!isCreative()) return false;
		Item* item = mod->findItemOfAnyMod(String::fromUtf8(arguments.text(1, api::MAX_NAME)));
		if (item == nullptr) return false;
		item = item->copy();
		if (instanceOf<StackableItem>(item)) {
			auto* stack = cast<StackableItem>(item);
			stack->count = arguments.get(2).isTrue() ? stack->maxCount : 1;
		}
		return self->getInventory()->add(item) == nullptr;
	});
}

} // namespace minicraft

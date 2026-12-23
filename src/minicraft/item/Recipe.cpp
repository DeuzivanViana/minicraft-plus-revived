#include "minicraft/item/Recipe.h"

#include "minicraft/core/Game.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/level/Level.h"

namespace minicraft {

Recipe::Recipe(String createdItem, Array<String> reqItems) {
	costs = new TreeMap<String, Integer>(String::CASE_INSENSITIVE_ORDER);
	canCraft = false;
	Array<String> sep = createdItem.split(u"_"_s);
	product = sep[0].toUpperCase(); // Assigns the result item
	amount = Integer::parseInt(sep[1]);

	for (String reqItem : reqItems) {
		Array<String> curSep = reqItem.split(u"_"_s);
		String curItem = curSep[0].toUpperCase(); // The current cost that's being added to costs.
		int amt = Integer::parseInt(curSep[1]);
		bool added = false;

		for (String cost : costs->keySet()->toArray(newArray<String>(0))) { // Loop through the costs that have already been added
			if (cost.equals(curItem)) {
				costs->put(cost, Integer(costs->get(cost) + amt));
				added = true;
				break;
			}
		}

		if (added) {
			continue;
		}
		costs->put(curItem, Integer(amt));
	}
}

Item* Recipe::getProduct() {
	return Items::get(product);
}

Map<String, Integer>* Recipe::getCosts() {
	return new HashMap<String, Integer>(costs);
}

int Recipe::getAmount() {
	return amount;
}

bool Recipe::getCanCraft() {
	return canCraft;
}

bool Recipe::checkCanCraft(Player* player) {
	canCraft = getCanCraft(player);
	return canCraft;
}

bool Recipe::getCanCraft(Player* player) {
	if (Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		return true;
	}

	for (String cost : costs->keySet()->toArray(newArray<String>(0))) { // Cycles through the costs list
		/// This method ONLY WORKS if costs does not contain two elements such that inventory.count will count an item it contains as matching more than once.
		if (player->getInventory()->count(Items::get(cost)) < costs->get(cost)) {
			return false;
		}
	}

	return true;
}

bool Recipe::craft(Player* player) {
	if (!getCanCraft(player)) {
		return false;
	}

	if (!Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		// Remove the cost items from the inventory.
		for (String cost : costs->keySet()->toArray(newArray<String>(0))) {
			player->getInventory()->removeItems(Items::get(cost), costs->get(cost));
		}
	}

	// Rdd the crafted items.
	for (int i = 0; i < amount; i++) {
		Item* product = getProduct();
		if (player->getInventory()->add(product) != nullptr) {
			player->getLevel()->dropItem(player->x, player->y, product);
		}
	}

	return true;
}

bool Recipe::equals(Object* obj) {
	if (instanceOf<Recipe>(obj)) {
		Recipe* r = cast<Recipe>(obj);
		return this->amount == r->amount && this->product.equalsIgnoreCase(r->product) && this->costs->equals(r->costs);
	} else {
		return false;
	}
}

int Recipe::hashCode() {
	int result = costs->hashCode();
	result = 31 * result + product.hashCode();
	result = 31 * result + amount;
	return result;
}

String Recipe::toString() {
	return product + u":"_s + amount + u"["_s + String::join(u";"_s, lambda<Iterable<String>>([=, this]() -> Iterator<String>* {
		return genericCast<Iterator<String>>(costs->entrySet()
				->stream()
				->map<String>(lambda<Function<MapEntry<String, Integer>*, String>>(
					[=, this](MapEntry<String, Integer>* e) -> String { return e->getKey() + u":"_s + e->getValue(); }))
				->iterator());
	})) + u"]"_s;
}

} // namespace minicraft

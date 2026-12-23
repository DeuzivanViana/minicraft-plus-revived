#include "minicraft/item/PotionItem.h"

#include "minicraft/core/Game.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/PotionType.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/screen/AchievementsDisplay.h"

namespace minicraft {

ArrayList<Item*>* PotionItem::getAllInstances() {
	ArrayList<Item*>* items = new ArrayList<Item*>();

	for (PotionType* type : PotionType::values()) {
		items->add(new PotionItem(type));
	}

	return items;
}

PotionItem::PotionItem(PotionType* type) : PotionItem(type, 1) {}

PotionItem::PotionItem(PotionType* type, int count)
	: StackableItem(
		  type->name_, (new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"potion"_s))->setColor(type->dispColor), count) {
	this->type = type;
}

bool PotionItem::interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) {
	if (type->equals(PotionType::Lava)) {
		AchievementsDisplay::setAchievement(u"minicraft.achievement.lava"_s, true);
	}
	return interactOn(applyPotion(player, type, true), player);
}

bool PotionItem::interactOn(bool subClassSuccess, Player* player) {
	if (subClassSuccess && !Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		player->tryAddToInvOrDrop(Items::get(u"glass bottle"_s));
	}
	return StackableItem::interactOn(subClassSuccess);
}

bool PotionItem::applyPotion(Player* player, PotionType* type, int time) {
	bool result = applyPotion(player, type, time > 0);
	if (result && time > 0) {
		player->addPotionEffect(type, time);
	} // Overrides time
	return result;
}

bool PotionItem::applyPotion(Player* player, PotionType* type, bool addEffect) {
	if (player->getPotionEffects()->containsKey(type)
		!= addEffect) { // If hasEffect, and is disabling, or doesn't have effect, and is enabling...
		if (!type->toggleEffect(player, addEffect)) {
			return false;
		} // Usage failed
	}

	if (addEffect && type->duration > 0) {
		player->potioneffects->put(type, Integer(type->duration));
	} else {
		// Add it
		player->potioneffects->remove(type);
	}

	return true;
}

bool PotionItem::equals(Item* other) {
	return StackableItem::equals(other) && cast<PotionItem>(other)->type == type;
}

int PotionItem::hashCode() {
	return StackableItem::hashCode() + type->name_.hashCode();
}

bool PotionItem::interactsWithWorld() {
	return false;
}

PotionItem* PotionItem::copy() {
	return new PotionItem(type, count);
}

} // namespace minicraft

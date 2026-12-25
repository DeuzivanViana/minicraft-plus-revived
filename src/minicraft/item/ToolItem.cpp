#include "minicraft/item/ToolItem.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/ToolType.h"

namespace minicraft {

Array<String> ToolItem::LEVEL_NAMES;

void ToolItem::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	LEVEL_NAMES = Array<String> {u"Wood"_s, u"Rock"_s, u"Iron"_s, u"Gold"_s, u"Gem"_s};
}

ArrayList<Item*>* ToolItem::getAllInstances() {
	ArrayList<Item*>* items = new ArrayList<Item*>();

	for (ToolType* tool : ToolType::values()) {
		if (!tool->noLevel) {
			for (int lvl = 0; lvl <= 4; lvl++) {
				items->add(new ToolItem(tool, lvl));
			}
		} else {
			items->add(new ToolItem(tool));
		}
	}

	return items;
}

String ToolItem::getSpriteName(String typeName, String level) {
	level = level.toLowerCase().replace(u"wood"_s, u"wooden"_s).replace(u"rock"_s, u"stone"_s);
	return level + typeName.toLowerCase();
}

ToolItem::ToolItem(ToolType* type, int level)
	: Item(LEVEL_NAMES[level] + u" "_s + type->name(),
		  new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, getSpriteName(type->toString(), LEVEL_NAMES[level] + u"_"_s))) {
	random = new Random();

	this->type = type;
	this->level = level;
	this->damage = level * 5 + 10;

	dur = maxDur = type->durability * (level + 1); // Initial durability fetched from the ToolType
}

ToolItem::ToolItem(String name, SpriteLinker::LinkedSprite* sprite, ToolType* type, int level, int durability, int extraAttack)
	: Item(name, sprite) {
	random = new Random();

	this->type = type;
	this->level = level;
	this->damage = level * 5 + 10;
	this->extraAttack = extraAttack;
	named = true;
	dur = maxDur = durability;
}

ToolItem::ToolItem(ToolType* type)
	: Item(type->name(), new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, getSpriteName(type->toString(), u""_s))) {
	random = new Random();

	this->type = type;
	dur = maxDur = type->durability;
}

String ToolItem::getDisplayName() {
	if (named) {
		return Item::getDisplayName();
	}
	if (!type->noLevel) {
		String both = LEVEL_NAMES[level] + u" "_s + type->toString();
		if (Localization::has(both)) { // Not every language puts the material first.
			return u" "_s + Localization::getLocalized(both, Array<Object*>());
		}
		return u" "_s + Localization::getLocalized(LEVEL_NAMES[level], Array<Object*>()) + u" "_s
			   + Localization::getLocalized(type->toString(), Array<Object*>());
	} else {
		return u" "_s + Localization::getLocalized(type->toString(), Array<Object*>());
	}
}

bool ToolItem::isDepleted() {
	return dur <= 0 && type->durability > 0;
}

bool ToolItem::canAttack() {
	return type != ToolType::Shears;
}

bool ToolItem::payDurability() {
	if (dur <= 0) {
		return false;
	}
	if (!Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		dur--;
	}
	return true;
}

int ToolItem::getDamage() {
	return random->nextInt(5) + damage;
}

int ToolItem::getAttackDamageBonus(Entity* e) {
	if (!payDurability()) {
		return 0;
	}

	if (instanceOf<Mob>(e)) {
		int bonus = extraAttack;
		if (type == ToolType::Axe) {
			return bonus + (level + 1) * 2 + random->nextInt(4); // Wood axe damage: 2-5; gem axe damage: 10-13.
		} else if (type == ToolType::Sword) {
			return bonus + (level + 1) * 3 + random->nextInt(2 + level * level); // Wood: 3-5 damage; gem: 15-32 damage.
		} else if (type == ToolType::Claymore) {
			return bonus + (level + 1) * 3 + random->nextInt(4 + level * level * 3); // Wood: 3-6 damage; gem: 15-66 damage.
		} else if (type == ToolType::Pickaxe) {
			return bonus + (level + 1) + random->nextInt(2);
		} // Wood: 3-6 damage; gem: 15-66 damage.
		return bonus + 1;
	}

	return 0;
}

String ToolItem::getData() {
	return Item::getData() + u"_"_s + dur;
}

bool ToolItem::equals(Item* item) {
	if (instanceOf<ToolItem>(item)) {
		ToolItem* other = cast<ToolItem>(item);
		return other->type == type && other->level == level && other->getName().equals(getName());
	}
	return false;
}

int ToolItem::hashCode() {
	return type->name().hashCode() + level;
}

ToolItem* ToolItem::copy() {
	ToolItem* ti = nullptr;
	if (named) {
		ti = new ToolItem(getName(), sprite, type, level, maxDur, extraAttack);
	} else if (type->noLevel) {
		ti = new ToolItem(type);
	} else {
		ti = new ToolItem(type, level);
	}
	ti->dur = dur;
	return ti;
}

} // namespace minicraft

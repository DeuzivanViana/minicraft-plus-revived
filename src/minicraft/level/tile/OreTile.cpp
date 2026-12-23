#include "minicraft/level/tile/OreTile.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/entity/particle/SmashParticle.h"
#include "minicraft/entity/particle/TextParticle.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteAnimation.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/ToolItem.h"
#include "minicraft/item/ToolType.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/screen/AchievementsDisplay.h"
#include "minicraft/util/AdvancementElement.h"
#include "minicraft/util/Logging.h"

namespace minicraft {

OreTile::OreTile(OreTile::OreType* o)
	: Tile(o == OreTile::OreType::Lapis   ? u"Lapis"_s
		   : o == OreTile::OreType::Cloud ? u"Cloud Cactus"_s
										  : o->name() + u" Ore"_s,
		  o->sheet) {
	this->type = o;
}

void OreTile::render(Screen* screen, Level* level, int x, int y) {
	if (type == OreTile::OreType::Cloud) {
		Tiles::get(u"cloud"_s)->render(screen, level, x, y);
	} else {
		Tiles::get(u"dirt"_s)->render(screen, level, x, y);
	}
	sprite->render(screen, level, x, y);
}

bool OreTile::mayPass(Level* level, int x, int y, Entity* e) {
	return false;
}

bool OreTile::hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) {
	hurt(level, x, y, 0);
	return true;
}

bool OreTile::interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) {
	if (Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		return false;
	} // Go directly to hurt method
	if (instanceOf<ToolItem>(item)) {
		ToolItem* tool = cast<ToolItem>(item);
		if (tool->type == ToolType::Pickaxe) {
			if (player->payStamina(6 - tool->level) && tool->payDurability()) {
				int data = level->getData(xt, yt);
				hurt(level, xt, yt, tool->getDamage());
				AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::INSTANCE->trigger(
					new AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
						ItemUsedOnTileTriggerConditions(item, this, data, xt, yt, level->depth));
				return true;
			}
		}
	}
	return false;
}

Item* OreTile::getOre() {
	return type->getOre();
}

void OreTile::hurt(Level* level, int x, int y, int dmg) {
	int damage = level->getData(x, y) + dmg;
	int oreH = random->nextInt(10) * 4 + 20;
	if (Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		dmg = damage = oreH;
	}

	level->add(new SmashParticle(x << 4, y << 4));
	Sound::play(u"monsterhurt"_s);

	level->add(new TextParticle(u""_s + dmg, (x << 4) + 8, (y << 4) + 8, Color::RED));
	if (dmg > 0) {
		int count = random->nextInt(2);
		if (damage >= oreH) {
			if (type == OreTile::OreType::Cloud) {
				level->setTile(x, y, Tiles::get(u"Cloud"_s));
			} else {
				level->setTile(x, y, Tiles::get(u"Dirt"_s));
			}
			count += 2;
		} else {
			level->setData(x, y, damage);
		}
		if (type->drop->equals(Items::get(u"gem"_s))) {
			AchievementsDisplay::setAchievement(u"minicraft.achievement.find_gem"_s, true);
		}
		level->dropItem((x << 4) + 8, (y << 4) + 8, count, Array<Item*> {type->getOre()});
	}
}

void OreTile::bumpedInto(Level* level, int x, int y, Entity* entity) {
	/// this was used at one point to hurt the player if they touched the ore; that's probably why the sprite is so spikey-looking.
}

OreTile::OreType* OreTile::OreType::Iron = nullptr;
OreTile::OreType* OreTile::OreType::Lapis = nullptr;
OreTile::OreType* OreTile::OreType::Gold = nullptr;
OreTile::OreType* OreTile::OreType::Gem = nullptr;
OreTile::OreType* OreTile::OreType::Cloud = nullptr;

Array<OreTile::OreType*> OreTile::OreType::values() {
	return {Iron, Lapis, Gold, Gem, Cloud};
}

OreTile::OreType* OreTile::OreType::valueOf(String name) {
	return enumValueOf(values(), name);
}

void OreTile::OreType::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Items::initClass();
	Logging::initClass();
	SpriteLinker::SpriteType::initClass();
	Renderer::initClass();
	SpriteAnimation::initClass();

	Iron =
		new OreTile::OreType(u"Iron"_s, 0, Items::get(u"Iron Ore"_s), new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"iron_ore"_s));
	Lapis =
		new OreTile::OreType(u"Lapis"_s, 1, Items::get(u"Lapis"_s), new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"lapis_ore"_s));
	Gold =
		new OreTile::OreType(u"Gold"_s, 2, Items::get(u"Gold Ore"_s), new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"gold_ore"_s));
	Gem = new OreTile::OreType(u"Gem"_s, 3, Items::get(u"Gem"_s), new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"gem_ore"_s));
	Cloud = new OreTile::OreType(
		u"Cloud"_s, 4, Items::get(u"Cloud Ore"_s), new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"cloud_ore"_s));
}

OreTile::OreType::OreType(String enumName, int enumOrdinal, Item* drop, SpriteAnimation* sheet) : Enum(enumName, enumOrdinal) {
	this->drop = drop;
	this->sheet = sheet;
}

Item* OreTile::OreType::getOre() {
	return drop->copy();
}

} // namespace minicraft

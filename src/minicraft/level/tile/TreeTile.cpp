#include "minicraft/level/tile/TreeTile.h"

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
#include "minicraft/gfx/Sprite.h"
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

namespace minicraft {

SpriteLinker::LinkedSprite* TreeTile::oakSprite = nullptr;
SpriteLinker::LinkedSprite* TreeTile::oakSpriteFull = nullptr;
SpriteLinker::LinkedSprite* TreeTile::spruceSprite = nullptr;
SpriteLinker::LinkedSprite* TreeTile::spruceSpriteFull = nullptr;
SpriteLinker::LinkedSprite* TreeTile::birchSprite = nullptr;
SpriteLinker::LinkedSprite* TreeTile::birchSpriteFull = nullptr;
SpriteLinker::LinkedSprite* TreeTile::ashSprite = nullptr;
SpriteLinker::LinkedSprite* TreeTile::ashSpriteFull = nullptr;
SpriteLinker::LinkedSprite* TreeTile::aspenSprite = nullptr;
SpriteLinker::LinkedSprite* TreeTile::aspenSpriteFull = nullptr;
SpriteLinker::LinkedSprite* TreeTile::firSprite = nullptr;
SpriteLinker::LinkedSprite* TreeTile::firSpriteFull = nullptr;
SpriteLinker::LinkedSprite* TreeTile::willowSprite = nullptr;
SpriteLinker::LinkedSprite* TreeTile::willowSpriteFull = nullptr;

void TreeTile::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Renderer::initClass();
	SpriteLinker::SpriteType::initClass();

	oakSprite = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"oak"_s);
	oakSpriteFull = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"oak_full"_s);
	spruceSprite = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"spruce"_s);
	spruceSpriteFull = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"spruce_full"_s);
	birchSprite = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"birch"_s);
	birchSpriteFull = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"birch_full"_s);
	ashSprite = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"ash"_s);
	ashSpriteFull = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"ash_full"_s);
	aspenSprite = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"aspen"_s);
	aspenSpriteFull = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"aspen_full"_s);
	firSprite = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"fir"_s);
	firSpriteFull = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"fir_full"_s);
	willowSprite = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"willow"_s);
	willowSpriteFull = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"willow_full"_s);
}

TreeTile::TreeTile(String name) : Tile(name, nullptr) {}

bool TreeTile::connectsToGrass(Level* level, int x, int y) {
	return true;
}

void TreeTile::render(Screen* screen, Level* level, int x, int y) {
	Tiles::get(u"Grass"_s)->render(screen, level, x, y);

	TreeTile::TreeType* thisType = level->getTreeType(x, y);
	// Checking whether the target direction has targeted the same TreeTile
	bool isUpTileSame = level->getTile(x, y - 1) == this && thisType == level->getTreeType(x, y - 1);
	bool isLeftTileSame = level->getTile(x - 1, y) == this && thisType == level->getTreeType(x - 1, y);
	bool isRightTileSame = level->getTile(x + 1, y) == this && thisType == level->getTreeType(x + 1, y);
	bool isDownTileSame = level->getTile(x, y + 1) == this && thisType == level->getTreeType(x, y + 1);
	bool isUpLeftTileSame = level->getTile(x - 1, y - 1) == this && thisType == level->getTreeType(x - 1, y - 1);
	bool isUpRightTileSame = level->getTile(x + 1, y - 1) == this && thisType == level->getTreeType(x + 1, y - 1);
	bool isDownLeftTileSame = level->getTile(x - 1, y + 1) == this && thisType == level->getTreeType(x - 1, y + 1);
	bool isDownRightTileSame = level->getTile(x + 1, y + 1) == this && thisType == level->getTreeType(x + 1, y + 1);

	Sprite* sprite = level->getTreeType(x, y)->treeSprite->getSprite();
	Sprite* spriteFull = level->getTreeType(x, y)->treeSpriteFull->getSprite();

	if (isUpTileSame && isUpLeftTileSame && isLeftTileSame) {
		screen->render((x << 4) + 0, (y << 4) + 0, spriteFull->spritePixels[0][1]);
	} else {
		screen->render((x << 4) + 0, (y << 4) + 0, sprite->spritePixels[0][0]);
	}

	if (isUpTileSame && isUpRightTileSame && isRightTileSame) {
		screen->render((x << 4) + 8, (y << 4) + 0, spriteFull->spritePixels[0][0]);
	} else {
		screen->render((x << 4) + 8, (y << 4) + 0, sprite->spritePixels[0][1]);
	}

	if (isDownTileSame && isDownLeftTileSame && isLeftTileSame) {
		screen->render((x << 4) + 0, (y << 4) + 8, spriteFull->spritePixels[1][1]);
	} else {
		screen->render((x << 4) + 0, (y << 4) + 8, sprite->spritePixels[1][0]);
	}

	if (isDownTileSame && isDownRightTileSame && isRightTileSame) {
		screen->render((x << 4) + 8, (y << 4) + 8, spriteFull->spritePixels[1][0]);
	} else {
		screen->render((x << 4) + 8, (y << 4) + 8, sprite->spritePixels[1][1]);
	}
}

bool TreeTile::tick(Level* level, int xt, int yt) {
	int damage = level->getData(xt, yt);
	if (damage > 0) {
		level->setData(xt, yt, damage - 1);
		return true;
	}
	return false;
}

bool TreeTile::mayPass(Level* level, int x, int y, Entity* e) {
	return false;
}

bool TreeTile::hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) {
	hurt(level, x, y, dmg);
	return true;
}

bool TreeTile::interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) {
	if (Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		return false;
	} // Go directly to hurt method
	if (instanceOf<ToolItem>(item)) {
		ToolItem* tool = cast<ToolItem>(item);
		if (tool->type == ToolType::Axe) {
			if (player->payStamina(4 - tool->level) && tool->payDurability()) {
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

void TreeTile::hurt(Level* level, int x, int y, int dmg) {
	if (random->nextInt(100) == 0) {
		level->dropItem(x * 16 + 8, y * 16 + 8, Items::get(u"Apple"_s));
	}

	int damage = level->getData(x, y) + dmg;
	int treeHealth = 20;
	if (Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		dmg = damage = treeHealth;
	}

	level->add(new SmashParticle(x * 16, y * 16));
	Sound::play(u"monsterhurt"_s);

	level->add(new TextParticle(u""_s + dmg, x * 16 + 8, y * 16 + 8, Color::RED));
	if (damage >= treeHealth) {
		level->dropItem(x * 16 + 8, y * 16 + 8, 1, 3, Array<Item*> {Items::get(u"Wood"_s)});
		level->dropItem(x * 16 + 8, y * 16 + 8, 0, 2, Array<Item*> {Items::get(u"Acorn"_s)});
		level->setTile(x, y, Tiles::get(u"Grass"_s));
		AchievementsDisplay::setAchievement(u"minicraft.achievement.woodcutter"_s, true);
	} else {
		level->setData(x, y, damage);
	}
}

TreeTile::TreeType* TreeTile::TreeType::OAK = nullptr;
TreeTile::TreeType* TreeTile::TreeType::SPRUCE = nullptr;
TreeTile::TreeType* TreeTile::TreeType::BIRCH = nullptr;
TreeTile::TreeType* TreeTile::TreeType::ASH = nullptr;
TreeTile::TreeType* TreeTile::TreeType::ASPEN = nullptr;
TreeTile::TreeType* TreeTile::TreeType::FIR = nullptr;
TreeTile::TreeType* TreeTile::TreeType::WILLOW = nullptr;

Array<TreeTile::TreeType*> TreeTile::TreeType::values() {
	return {OAK, SPRUCE, BIRCH, ASH, ASPEN, FIR, WILLOW};
}

TreeTile::TreeType* TreeTile::TreeType::valueOf(String name) {
	return enumValueOf(values(), name);
}

void TreeTile::TreeType::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	TreeTile::initClass();

	OAK = new TreeTile::TreeType(u"OAK"_s, 0, oakSprite, oakSpriteFull);
	SPRUCE = new TreeTile::TreeType(u"SPRUCE"_s, 1, spruceSprite, spruceSpriteFull);
	BIRCH = new TreeTile::TreeType(u"BIRCH"_s, 2, birchSprite, birchSpriteFull);
	ASH = new TreeTile::TreeType(u"ASH"_s, 3, ashSprite, ashSpriteFull);
	ASPEN = new TreeTile::TreeType(u"ASPEN"_s, 4, aspenSprite, aspenSpriteFull);
	FIR = new TreeTile::TreeType(u"FIR"_s, 5, firSprite, firSpriteFull);
	WILLOW = new TreeTile::TreeType(u"WILLOW"_s, 6, willowSprite, willowSpriteFull);
}

TreeTile::TreeType::TreeType(
	String enumName, int enumOrdinal, SpriteLinker::LinkedSprite* treeSprite, SpriteLinker::LinkedSprite* treeSpriteFull)
	: Enum(enumName, enumOrdinal) {
	this->treeSprite = treeSprite;
	this->treeSpriteFull = treeSpriteFull;
}

} // namespace minicraft

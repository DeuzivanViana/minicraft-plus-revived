#include "minicraft/level/tile/FenceTile.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/entity/particle/SmashParticle.h"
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
#include "minicraft/util/AdvancementElement.h"

namespace minicraft {

SpriteAnimation* FenceTile::wood = nullptr;
SpriteAnimation* FenceTile::stone = nullptr;
SpriteAnimation* FenceTile::obsidian = nullptr;

void FenceTile::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	SpriteAnimation::initClass();
	SpriteLinker::SpriteType::initClass();

	wood = new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"wood_fence"_s);
	stone = new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"stone_fence"_s);
	obsidian = new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"obsidian_fence"_s);
}

FenceTile::FenceTile(Tile::Material* type) : FenceTile(type, (String) nullptr) {}

FenceTile::FenceTile(Tile::Material* type, String name) : Tile(type + u" "_s + (name == nullptr ? u"Fence"_s : name), nullptr) {
	this->type = type;
	switch (type->ordinal()) {
		case Tile::Material::ORD_Wood:
			sprite = wood;
			break;
		case Tile::Material::ORD_Stone:
			sprite = stone;
			break;
		case Tile::Material::ORD_Obsidian:
			sprite = obsidian;
			break;
	}
	top = new SpriteAnimation(SpriteLinker::SpriteType::Tile, type->toString().toLowerCase() + u"_fence_top"_s);
	bottom = new SpriteAnimation(SpriteLinker::SpriteType::Tile, type->toString().toLowerCase() + u"_fence_bottom"_s);
	left = new SpriteAnimation(SpriteLinker::SpriteType::Tile, type->toString().toLowerCase() + u"_fence_left"_s);
	right = new SpriteAnimation(SpriteLinker::SpriteType::Tile, type->toString().toLowerCase() + u"_fence_right"_s);
}

bool FenceTile::connectsToSand(Level* level, int x, int y) {
	return Tiles::get((int16_t)level->getData(x, y))->connectsToSand(level, x, y);
}

bool FenceTile::connectsToFluid(Level* level, int x, int y) {
	return Tiles::get((int16_t)level->getData(x, y))->connectsToFluid(level, x, y);
}

bool FenceTile::connectsToGrass(Level* level, int x, int y) {
	return Tiles::get((int16_t)level->getData(x, y))->connectsToGrass(level, x, y);
}

void FenceTile::updateConnections(Level* level, int x, int y) {
	// TODO Tile#updateNeighbourhood
	connectUp = instanceOf<FenceTile>(level->getTile(x, y - 1));
	connectDown = instanceOf<FenceTile>(level->getTile(x, y + 1));
	connectLeft = instanceOf<FenceTile>(level->getTile(x - 1, y));
	connectRight = instanceOf<FenceTile>(level->getTile(x + 1, y));
}

bool FenceTile::mayPass(Level* level, int x, int y, Entity* e) {
	return false;
}

void FenceTile::render(Screen* screen, Level* level, int x, int y) {
	Tiles::get((int16_t)level->getData(x, y))->render(screen, level, x, y);
	sprite->render(screen, level, x, y);
	updateConnections(level, x, y);

	// up
	if (connectUp) {
		top->render(screen, level, x, y);
	}
	// bottom
	if (connectDown) {
		bottom->render(screen, level, x, y);
	}
	// left
	if (connectLeft) {
		left->render(screen, level, x, y);
	}
	// right
	if (connectRight) {
		right->render(screen, level, x, y);
	}
}

bool FenceTile::hurt(Level* level, int x, int y, Mob* source, int dmg, Direction* attackDir) {
	hurt(level, x, y, dmg);
	return true;
}

bool FenceTile::interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) {
	if (Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		return false;
	} // Go directly to hurt method
	if (instanceOf<ToolItem>(item)) {
		ToolItem* tool = cast<ToolItem>(item);
		if (tool->type == type->getRequiredTool()) {
			if (player->payStamina(4 - tool->level) && tool->payDurability()) {
				int data = level->getData(xt, yt);
				Sound::play(u"monsterhurt"_s);
				level->dropItem(xt * 16 + 8, yt * 16 + 8, Items::get(name));
				level->setTile(xt, yt, Tiles::get((int16_t)level->getData(xt, yt)));
				AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::INSTANCE->trigger(
					new AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
						ItemUsedOnTileTriggerConditions(item, this, data, xt, yt, level->depth));
				return true;
			}
		}
	}
	return false;
}

void FenceTile::hurt(Level* level, int x, int y, int dmg) {
	if (Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		level->add(new SmashParticle(x * 16, y * 16));
		Sound::play(u"monsterhurt"_s);
		level->dropItem(x * 16 + 8, y * 16 + 8, Items::get(name));
		level->setTile(x, y, Tiles::get((int16_t)level->getData(x, y)));
	}
}

} // namespace minicraft

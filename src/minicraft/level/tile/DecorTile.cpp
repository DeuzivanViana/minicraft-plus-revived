#include "minicraft/level/tile/DecorTile.h"

#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/Sprite.h"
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

SpriteAnimation* DecorTile::stoneSprite = nullptr;
SpriteAnimation* DecorTile::obsidianSprite = nullptr;
SpriteAnimation* DecorTile::woodSprite = nullptr;
SpriteAnimation* DecorTile::sandStoneSprite = nullptr;
SpriteAnimation* DecorTile::rawEtherealSprite = nullptr;
SpriteAnimation* DecorTile::lavaStoneSprite = nullptr;

void DecorTile::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	SpriteAnimation::initClass();
	SpriteLinker::SpriteType::initClass();

	stoneSprite = new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"ornate_stone"_s);
	obsidianSprite = new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"ornate_obsidian"_s);
	woodSprite = new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"ornate_wood"_s);
	sandStoneSprite = new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"sandstone"_s);
	rawEtherealSprite = new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"cloud"_s);
	lavaStoneSprite = new SpriteAnimation(SpriteLinker::SpriteType::Tile, u"lava_stone"_s);
}

DecorTile::DecorTile(DecorTile::decorType* type) : Tile(type->name_, nullptr) {
	maySpawn_ = true;
	thisType = type;
	sprite = thisType->decorSprite;
	mType = thisType->mType;
}

void DecorTile::render(Screen* screen, Level* level, int x, int y) {
	Tile::render(screen, level, x, y);
	screen->render(x * 16 + 0, y * 16, sprite->getCurrentFrame()->getSprite()->spritePixels[0][0]);
}

bool DecorTile::interact(Level* level, int xt, int yt, Player* player, Item* item, Direction* attackDir) {
	if (instanceOf<ToolItem>(item)) {
		ToolItem* tool = cast<ToolItem>(item);
		if (tool->type == mType->getRequiredTool()) {
			if (player->payStamina(4 - tool->level) && tool->payDurability()) {
				int data = level->getData(xt, yt);
				if (level->depth == 1) {
					level->setTile(xt, yt, Tiles::get(u"Cloud"_s));
				} else {
					level->setTile(xt, yt, Tiles::get(u"Hole"_s));
				}
				Item* drop = nullptr;
				switch (thisType->ordinal()) {
					case DecorTile::decorType::ORD_ORNATE_STONE:
						drop = Items::get(u"Ornate Stone"_s);
						break;
					case DecorTile::decorType::ORD_ORNATE_OBSIDIAN:
						drop = Items::get(u"Ornate Obsidian"_s);
						break;
					case DecorTile::decorType::ORD_ORNATE_WOOD:
						drop = Items::get(u"Ornate Wood"_s);
						break;
					case DecorTile::decorType::ORD_LAVA_STONE:
						drop = Items::get(u"Lava Stone"_s);
						break;
					default:
						throw new IllegalStateException(u"Unexpected value: "_s + thisType);
				}
				Sound::play(u"monsterhurt"_s);
				level->dropItem((xt << 4) + 8, (yt << 4) + 8, drop);
				AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::INSTANCE->trigger(
					new AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
						ItemUsedOnTileTriggerConditions(item, this, data, xt, yt, level->depth));
				return true;
			}
		}
	}
	return false;
}

bool DecorTile::mayPass(Level* level, int x, int y, Entity* e) {
	return true;
}

DecorTile::decorType* DecorTile::decorType::ORNATE_OBSIDIAN = nullptr;
DecorTile::decorType* DecorTile::decorType::ORNATE_STONE = nullptr;
DecorTile::decorType* DecorTile::decorType::ORNATE_WOOD = nullptr;
DecorTile::decorType* DecorTile::decorType::SANDSTONE = nullptr;
DecorTile::decorType* DecorTile::decorType::RAW_ETHEREAL = nullptr;
DecorTile::decorType* DecorTile::decorType::LAVA_STONE = nullptr;

Array<DecorTile::decorType*> DecorTile::decorType::values() {
	return {ORNATE_OBSIDIAN, ORNATE_STONE, ORNATE_WOOD, SANDSTONE, RAW_ETHEREAL, LAVA_STONE};
}

DecorTile::decorType* DecorTile::decorType::valueOf(String name) {
	return enumValueOf(values(), name);
}

void DecorTile::decorType::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	DecorTile::initClass();
	Tile::Material::initClass();

	ORNATE_OBSIDIAN = new DecorTile::decorType(u"ORNATE_OBSIDIAN"_s, 0, obsidianSprite, u"Ornate Obsidian"_s, Tile::Material::Obsidian);
	ORNATE_STONE = new DecorTile::decorType(u"ORNATE_STONE"_s, 1, stoneSprite, u"Ornate Stone"_s, Tile::Material::Stone);
	ORNATE_WOOD = new DecorTile::decorType(u"ORNATE_WOOD"_s, 2, woodSprite, u"Ornate Wood"_s, Tile::Material::Wood);
	SANDSTONE = new DecorTile::decorType(u"SANDSTONE"_s, 3, sandStoneSprite, u"Sandstone"_s, Tile::Material::Stone);
	RAW_ETHEREAL = new DecorTile::decorType(u"RAW_ETHEREAL"_s, 4, rawEtherealSprite, u"Raw Ethereal"_s, Tile::Material::Obsidian);
	LAVA_STONE = new DecorTile::decorType(u"LAVA_STONE"_s, 5, lavaStoneSprite, u"Lava Stone"_s, Tile::Material::Stone);
}

DecorTile::decorType::decorType(String enumName, int enumOrdinal, SpriteAnimation* sprite, String name, Tile::Material* mType)
	: Enum(enumName, enumOrdinal) {
	this->decorSprite = sprite;
	this->name_ = name;
	this->mType = mType;
}

} // namespace minicraft

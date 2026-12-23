#include "minicraft/item/TileItem.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/FlowerTile.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/screen/AchievementsDisplay.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/SignDisplay.h"
#include "minicraft/util/AdvancementElement.h"

namespace minicraft {

ArrayList<Item*>* TileItem::getAllInstances() {
	ArrayList<Item*>* items = new ArrayList<Item*>();

	/// TileItem sprites all have 1x1 sprites.
	items->add(new TileItem(u"Acorn"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"acorn"_s),
		new TileItem::TileModel(u"tree Sapling"_s), Array<String> {u"grass"_s}));
	items->add(new TileItem(u"Dirt"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"dirt"_s),
		new TileItem::TileModel(u"dirt"_s), Array<String> {u"hole"_s, u"water"_s, u"lava"_s}));
	items->add(new TileItem(u"Natural Rock"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"stone"_s),
		new TileItem::TileModel(u"rock"_s), Array<String> {u"hole"_s, u"dirt"_s, u"sand"_s, u"grass"_s, u"path"_s, u"water"_s, u"lava"_s}));

	Array<String> solidTiles = Array<String> {u"dirt"_s, u"Wood Planks"_s, u"Stone Bricks"_s, u"Obsidian"_s, u"Wool"_s, u"Red Wool"_s,
		u"Blue Wool"_s, u"Green Wool"_s, u"Yellow Wool"_s, u"Black Wool"_s, u"grass"_s, u"sand"_s, u"path"_s, u"ornate stone"_s,
		u"ornate obsidian"_s, u"Raw Obsidian"_s, u"Stone"_s};
	TileItem::TileModel::TileDataGetter* placeOverWithID = lambda<TileItem::TileModel::TileDataGetter>(
		[=](Tile* model1, Tile* target, Level* level, int xt, int yt, Player* player, Direction* attackDir) -> int { return target->id; });

	items->add(new TileItem(u"Plank"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"plank"_s),
		new TileItem::TileModel(u"Wood Planks"_s), Array<String> {u"hole"_s, u"water"_s, u"cloud"_s}));
	items->add(new TileItem(u"Ornate Wood"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"plank"_s),
		new TileItem::TileModel(u"Ornate Wood"_s), Array<String> {u"hole"_s, u"water"_s, u"cloud"_s}));
	items->add(new TileItem(u"Plank Wall"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"plank_wall"_s),
		new TileItem::TileModel(u"Wood Wall"_s), Array<String> {u"Wood Planks"_s}));
	items->add(new TileItem(u"Wood Door"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"wood_door"_s),
		new TileItem::TileModel(u"Wood Door"_s), Array<String> {u"Wood Planks"_s}));
	items->add(new TileItem(u"Wood Fence"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"wood_fence"_s),
		new TileItem::TileModel(u"Wood Fence"_s, placeOverWithID), solidTiles));
	items->add(new TileItem(u"Stone"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"stone"_s),
		new TileItem::TileModel(u"Stone"_s), Array<String> {u"hole"_s, u"water"_s, u"cloud"_s, u"lava"_s}));
	items->add(new TileItem(u"Stone Brick"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"stone_brick"_s),
		new TileItem::TileModel(u"Stone Bricks"_s), Array<String> {u"hole"_s, u"water"_s, u"cloud"_s, u"lava"_s}));
	items->add(new TileItem(u"Ornate Stone"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"stone_brick"_s),
		new TileItem::TileModel(u"Ornate Stone"_s), Array<String> {u"hole"_s, u"water"_s, u"cloud"_s, u"lava"_s}));
	items->add(new TileItem(u"Stone Wall"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"stone_wall"_s),
		new TileItem::TileModel(u"Stone Wall"_s), Array<String> {u"Stone Bricks"_s}));
	items->add(new TileItem(u"Stone Door"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"stone_door"_s),
		new TileItem::TileModel(u"Stone Door"_s), Array<String> {u"Stone Bricks"_s}));
	items->add(new TileItem(u"Stone Fence"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"stone_fence"_s),
		new TileItem::TileModel(u"Stone Fence"_s, placeOverWithID), solidTiles));
	items->add(new TileItem(u"Raw Obsidian"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"obsidian"_s),
		new TileItem::TileModel(u"Raw Obsidian"_s), Array<String> {u"hole"_s, u"water"_s, u"cloud"_s, u"lava"_s}));
	items->add(new TileItem(u"Obsidian Brick"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"obsidian_brick"_s),
		new TileItem::TileModel(u"Obsidian"_s), Array<String> {u"hole"_s, u"water"_s, u"cloud"_s, u"lava"_s}));
	items->add(new TileItem(u"Ornate Obsidian"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"obsidian_brick"_s),
		new TileItem::TileModel(u"Ornate Obsidian"_s), Array<String> {u"hole"_s, u"water"_s, u"cloud"_s, u"lava"_s}));
	items->add(new TileItem(u"Obsidian Wall"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"obsidian_wall"_s),
		new TileItem::TileModel(u"Obsidian Wall"_s), Array<String> {u"Obsidian"_s}));
	items->add(new TileItem(u"Obsidian Door"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"obsidian_door"_s),
		new TileItem::TileModel(u"Obsidian Door"_s), Array<String> {u"Obsidian"_s}));
	items->add(new TileItem(u"Obsidian Fence"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"obsidian_fence"_s),
		new TileItem::TileModel(u"Obsidian Fence"_s, placeOverWithID), solidTiles));

	items->add(new TileItem(u"Ashed Dirt"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"dirt"_s),
		new TileItem::TileModel(u"Ashed Dirt"_s), Array<String> {u"hole"_s, u"water"_s, u"lava"_s}));
	items->add(new TileItem(u"Lava Stone"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"lava_stone"_s),
		new TileItem::TileModel(u"Lava Stone"_s), Array<String> {u"hole"_s, u"lava"_s}));
	items->add(new TileItem(u"Lava Stone Wall"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"lava_stone"_s),
		new TileItem::TileModel(u"Lava Stone Wall"_s), Array<String> {u"Lava Stone"_s}));
	items->add(new TileItem(u"Lava Stone Brick"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"obsidian_brick"_s),
		new TileItem::TileModel(u"Lava Stone Bricks"_s), Array<String> {u"hole"_s, u"lava"_s}));

	items->add(new TileItem(u"Sand"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"sand"_s),
		new TileItem::TileModel(u"sand"_s), Array<String> {u"hole"_s, u"water"_s, u"lava"_s}));
	items->add(new TileItem(u"Cactus"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"cactus"_s),
		new TileItem::TileModel(u"cactus Sapling"_s), Array<String> {u"sand"_s}));
	items->add(new TileItem(u"Cloud"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"cloud"_s),
		new TileItem::TileModel(u"cloud"_s), Array<String> {u"Infinite Fall"_s}));

	TileItem::TileModel::TileDataGetter* seedPlanting = lambda<TileItem::TileModel::TileDataGetter>(
		[=](Tile* model1, Tile* target, Level* level, int xt, int yt, Player* player, Direction* attackDir) -> int {
			AchievementsDisplay::setAchievement(u"minicraft.achievement.plant_seed"_s, true);
			return TileItem::TileModel::KEEP_DATA->getTileData(model1, target, level, xt, yt, player, attackDir);
		});
	items->add(new TileItem(u"Wheat Seeds"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"seed"_s),
		new TileItem::TileModel(u"wheat"_s, seedPlanting), Array<String> {u"farmland"_s}));
	items->add(new TileItem(u"Potato"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"potato"_s),
		new TileItem::TileModel(u"potato"_s, TileItem::TileModel::KEEP_DATA), Array<String> {u"farmland"_s}));
	items->add(new TileItem(u"Carrot"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"carrot"_s),
		new TileItem::TileModel(u"carrot"_s, TileItem::TileModel::KEEP_DATA), Array<String> {u"farmland"_s}));
	items->add(new TileItem(u"Tomato Seeds"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"seed"_s),
		new TileItem::TileModel(u"tomato"_s, seedPlanting), Array<String> {u"farmland"_s}));
	items->add(new TileItem(u"Heavenly Berries"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"heavenly_berries"_s),
		new TileItem::TileModel(u"heavenly berries"_s, TileItem::TileModel::KEEP_DATA), Array<String> {u"farmland"_s}));
	items->add(new TileItem(u"Hellish Berries"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"hellish_berries"_s),
		new TileItem::TileModel(u"hellish berries"_s, TileItem::TileModel::KEEP_DATA), Array<String> {u"farmland"_s}));
	items->add(new TileItem(u"Grass Seeds"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"seed"_s),
		new TileItem::TileModel(u"grass"_s), Array<String> {u"dirt"_s}));

	items->add(new TileItem(u"Torch"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"torch"_s),
		new TileItem::TileModel(u"Torch"_s, placeOverWithID), solidTiles));
	items->add(new TileItem(u"Sign"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"sign"_s),
		new TileItem::TileModel(
			u"Sign"_s, lambda<TileItem::TileModel::TileDataGetter>(
						   [=](Tile* model1, Tile* target, Level* level, int xt, int yt, Player* player, Direction* attackDir) -> int {
							   Game::setDisplay(new SignDisplay(level, xt, yt));
							   return placeOverWithID->getTileData(model1, target, level, xt, yt, player, attackDir);
						   })),
		solidTiles));

	Function<FlowerTile::FlowerVariant*, TileItem::TileModel::TileDataGetter*>* flowerModelGenerator =
		lambda<Function<FlowerTile::FlowerVariant*, TileItem::TileModel::TileDataGetter*>>(
			[=](FlowerTile::FlowerVariant* variant) -> TileItem::TileModel::TileDataGetter* {
				return lambda<TileItem::TileModel::TileDataGetter>(
					[=](Tile* model1, Tile* target, Level* level, int xt, int yt, Player* player, Direction* attackDir) -> int {
						return variant->ordinal();
					});
			});
	items->add(new TileItem(u"Rose"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"rose"_s),
		new TileItem::TileModel(u"flower"_s, flowerModelGenerator->apply(FlowerTile::FlowerVariant::ROSE)), Array<String> {u"grass"_s}));
	items->add(new TileItem(u"Oxeye Daisy"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"oxeye_daisy"_s),
		new TileItem::TileModel(u"flower"_s, flowerModelGenerator->apply(FlowerTile::FlowerVariant::OXEYE_DAISY)),
		Array<String> {u"grass"_s}));
	items->add(new TileItem(u"Sunflower"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"sunflower"_s),
		new TileItem::TileModel(u"flower"_s, flowerModelGenerator->apply(FlowerTile::FlowerVariant::SUNFLOWER)),
		Array<String> {u"grass"_s}));
	items->add(new TileItem(u"Allium"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"allium"_s),
		new TileItem::TileModel(u"flower"_s, flowerModelGenerator->apply(FlowerTile::FlowerVariant::ALLIUM)), Array<String> {u"grass"_s}));
	items->add(new TileItem(u"Blue Orchid"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"blue_orchid"_s),
		new TileItem::TileModel(u"flower"_s, flowerModelGenerator->apply(FlowerTile::FlowerVariant::BLUE_ORCHID)),
		Array<String> {u"grass"_s}));
	items->add(new TileItem(u"Cornflower"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"cornflower"_s),
		new TileItem::TileModel(u"flower"_s, flowerModelGenerator->apply(FlowerTile::FlowerVariant::CORNFLOWER)),
		Array<String> {u"grass"_s}));
	items->add(new TileItem(u"Dandelion"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"dandelion"_s),
		new TileItem::TileModel(u"flower"_s, flowerModelGenerator->apply(FlowerTile::FlowerVariant::DANDELION)),
		Array<String> {u"grass"_s}));
	items->add(new TileItem(u"Hydrangea"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"hydrangea"_s),
		new TileItem::TileModel(u"flower"_s, flowerModelGenerator->apply(FlowerTile::FlowerVariant::HYDRANGEA)),
		Array<String> {u"grass"_s}));
	items->add(new TileItem(u"Iris"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"iris"_s),
		new TileItem::TileModel(u"flower"_s, flowerModelGenerator->apply(FlowerTile::FlowerVariant::IRIS)), Array<String> {u"grass"_s}));
	items->add(new TileItem(u"Orange Tulip"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"orange_tulip"_s),
		new TileItem::TileModel(u"flower"_s, flowerModelGenerator->apply(FlowerTile::FlowerVariant::ORANGE_TULIP)),
		Array<String> {u"grass"_s}));
	items->add(new TileItem(u"Pink Tulip"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"pink_tulip"_s),
		new TileItem::TileModel(u"flower"_s, flowerModelGenerator->apply(FlowerTile::FlowerVariant::PINK_TULIP)),
		Array<String> {u"grass"_s}));
	items->add(new TileItem(u"Red Tulip"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"red_tulip"_s),
		new TileItem::TileModel(u"flower"_s, flowerModelGenerator->apply(FlowerTile::FlowerVariant::RED_TULIP)),
		Array<String> {u"grass"_s}));
	items->add(new TileItem(u"White Tulip"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"white_tulip"_s),
		new TileItem::TileModel(u"flower"_s, flowerModelGenerator->apply(FlowerTile::FlowerVariant::WHITE_TULIP)),
		Array<String> {u"grass"_s}));
	items->add(new TileItem(u"Peony"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"peony"_s),
		new TileItem::TileModel(u"flower"_s, flowerModelGenerator->apply(FlowerTile::FlowerVariant::PEONY)), Array<String> {u"grass"_s}));
	items->add(new TileItem(u"Periwinkle"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"periwinkle"_s),
		new TileItem::TileModel(u"flower"_s, flowerModelGenerator->apply(FlowerTile::FlowerVariant::PERIWINKLE)),
		Array<String> {u"grass"_s}));
	items->add(new TileItem(u"Pink Lily"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"pink_lily"_s),
		new TileItem::TileModel(u"flower"_s, flowerModelGenerator->apply(FlowerTile::FlowerVariant::PINK_LILY)),
		Array<String> {u"grass"_s}));
	items->add(new TileItem(u"White Lily"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"white_lily"_s),
		new TileItem::TileModel(u"flower"_s, flowerModelGenerator->apply(FlowerTile::FlowerVariant::WHITE_LILY)),
		Array<String> {u"grass"_s}));
	items->add(new TileItem(u"Poppy"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"poppy"_s),
		new TileItem::TileModel(u"flower"_s, flowerModelGenerator->apply(FlowerTile::FlowerVariant::POPPY)), Array<String> {u"grass"_s}));
	items->add(new TileItem(u"Violet"_s, new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"violet"_s),
		new TileItem::TileModel(u"flower"_s, flowerModelGenerator->apply(FlowerTile::FlowerVariant::VIOLET)), Array<String> {u"grass"_s}));

	// Creative mode available tiles:
	items->add(new TileItem(u"Farmland"_s, SpriteLinker::missingTexture(SpriteLinker::SpriteType::Item),
		new TileItem::TileModel(u"farmland"_s), Array<String> {u"dirt"_s, u"grass"_s, u"hole"_s}));
	items->add(new TileItem(u"Hole"_s, SpriteLinker::missingTexture(SpriteLinker::SpriteType::Item), new TileItem::TileModel(u"hole"_s),
		Array<String> {u"dirt"_s, u"grass"_s}));
	items->add(new TileItem(u"Lava"_s, SpriteLinker::missingTexture(SpriteLinker::SpriteType::Item), new TileItem::TileModel(u"lava"_s),
		Array<String> {u"dirt"_s, u"grass"_s, u"hole"_s}));
	items->add(new TileItem(u"Path"_s, SpriteLinker::missingTexture(SpriteLinker::SpriteType::Item), new TileItem::TileModel(u"path"_s),
		Array<String> {u"dirt"_s, u"grass"_s, u"hole"_s}));
	items->add(new TileItem(u"Water"_s, SpriteLinker::missingTexture(SpriteLinker::SpriteType::Item), new TileItem::TileModel(u"water"_s),
		Array<String> {u"dirt"_s, u"grass"_s, u"hole"_s}));

	return items;
}

TileItem::TileItem(String name, SpriteLinker::LinkedSprite* sprite, TileItem::TileModel* model, Array<String> validTiles)
	: TileItem(name, sprite, 1, model, Arrays::asList<String>(validTiles)) {}

TileItem::TileItem(String name, SpriteLinker::LinkedSprite* sprite, int count, TileItem::TileModel* model, Array<String> validTiles)
	: TileItem(name, sprite, count, model, Arrays::asList<String>(validTiles)) {}

TileItem::TileItem(String name, SpriteLinker::LinkedSprite* sprite, int count, TileItem::TileModel* model, List<String>* validTiles)
	: StackableItem(name, sprite, count) {
	this->model = model;
	this->validTiles = new ArrayList<String>();
	for (String tile : *validTiles) {
		this->validTiles->add(tile.toUpperCase());
	}
}

bool TileItem::interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) {
	for (String tilename : *validTiles) {
		if (tile->matches(level->getData(xt, yt), tilename)) {
			Tile* t = TileItem::TileModel::getTile(model);
			level->setTile(xt, yt, t, TileItem::TileModel::getTileData(model, t, tile, level, xt, yt, player, attackDir));
			AdvancementElement::AdvancementTrigger::PlacedTileTrigger::INSTANCE->trigger(
				new AdvancementElement::AdvancementTrigger::PlacedTileTrigger::PlacedTileTriggerConditionHandler::
					PlacedTileTriggerConditions(this, level->getTile(xt, yt), level->getData(xt, yt), xt, yt, level->depth));

			Sound::play(u"craft"_s);
			return StackableItem::interactOn(true);
		}
	}

	Logger::tag(u"TileItem"_s)->debug(u"{} cannot be placed on {}."_s, Array<Object*> {model, box(tile->name)});

	if (model != nullptr) {
		String note = u""_s;
		if (model->tile.contains(u"WALL"_s)) {
			note = Localization::getLocalized(
				u"minicraft.notification.invalid_placement"_s, Array<Object*> {box(Tiles::getName(validTiles->get(0)))});
		} else if (model->tile.contains(u"DOOR"_s)) {
			note = Localization::getLocalized(
				u"minicraft.notification.invalid_placement"_s, Array<Object*> {box(Tiles::getName(validTiles->get(0)))});
		} else if (model->tile.contains(u"BRICK"_s) || model->tile.contains(u"PLANK"_s) || model->tile.equals(u"STONE"_s)
				   || model->tile.contains(u"ORNATE"_s)) {
			note = Localization::getLocalized(u"minicraft.notification.dig_hole"_s, Array<Object*>());
		}

		if (note.length() > 0) {
			Game::notifications->add(note);
		}
	}

	return StackableItem::interactOn(false);
}

bool TileItem::equals(Item* other) {
	return StackableItem::equals(other) && (model == nullptr || model->equals(cast<TileItem>(other)->model));
}

int TileItem::hashCode() {
	return StackableItem::hashCode() + (model == nullptr ? 0xFF123 : model->hashCode());
}

TileItem* TileItem::copy() {
	return new TileItem(getName(), sprite, count, model, validTiles);
}

TileItem::TileModel::TileDataGetter* TileItem::TileModel::DEFAULT_DATA = nullptr;
TileItem::TileModel::TileDataGetter* TileItem::TileModel::KEEP_DATA = nullptr;

void TileItem::TileModel::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	DEFAULT_DATA = (lambda<TileItem::TileModel::TileDataGetter>([=](Tile* model, Tile* target, Level* level, int xt, int yt, Player* player,
																	Direction* attackDir) -> int { return model->getDefaultData(); }));
	KEEP_DATA = (lambda<TileItem::TileModel::TileDataGetter>([=](Tile* model, Tile* target, Level* level, int xt, int yt, Player* player,
																 Direction* attackDir) -> int { return level->getData(xt, yt); }));
}

TileItem::TileModel::TileModel(String tile) : TileModel(tile, DEFAULT_DATA) {}

TileItem::TileModel::TileModel(String tile, TileItem::TileModel::TileDataGetter* data) {
	this->tile = tile.toUpperCase();
	this->data = data;
}

Tile* TileItem::TileModel::getTile(TileItem::TileModel* model) {
	return model == nullptr ? Tiles::get((int16_t)0) : Tiles::get(model->tile);
}

int TileItem::TileModel::getTileData(
	TileItem::TileModel* model, Tile* tile, Tile* target, Level* level, int xt, int yt, Player* player, Direction* attackDir) {
	if (model == nullptr) {
		return DEFAULT_DATA->getTileData(tile, target, level, xt, yt, player, attackDir);
	}
	return model->data->getTileData(tile, target, level, xt, yt, player, attackDir);
}

} // namespace minicraft

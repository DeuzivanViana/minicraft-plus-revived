#include "minicraft/core/ClassRegistry.h"

#include "minicraft/core/CrashHandler.h"
#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/World.h"
#include "minicraft/core/io/ControllerButton.h"
#include "minicraft/core/io/FileHandler.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/EntityRegistry.h"
#include "minicraft/entity/FireSpark.h"
#include "minicraft/entity/furniture/Bed.h"
#include "minicraft/entity/furniture/Composter.h"
#include "minicraft/entity/furniture/Crafter.h"
#include "minicraft/entity/furniture/DeathChest.h"
#include "minicraft/entity/furniture/DungeonChest.h"
#include "minicraft/entity/furniture/Lantern.h"
#include "minicraft/entity/mob/AirWizard.h"
#include "minicraft/entity/mob/Cow.h"
#include "minicraft/entity/mob/Creeper.h"
#include "minicraft/entity/mob/Knight.h"
#include "minicraft/entity/mob/ObsidianKnight.h"
#include "minicraft/entity/mob/Pig.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/entity/mob/Sheep.h"
#include "minicraft/entity/mob/Skeleton.h"
#include "minicraft/entity/mob/Slime.h"
#include "minicraft/entity/mob/Snake.h"
#include "minicraft/entity/mob/Zombie.h"
#include "minicraft/entity/particle/BurnParticle.h"
#include "minicraft/entity/particle/SandParticle.h"
#include "minicraft/entity/vehicle/Boat.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/FontStyle.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteAnimation.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/BucketItem.h"
#include "minicraft/item/DyeItem.h"
#include "minicraft/item/FishingData.h"
#include "minicraft/item/FishingRodItem.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/PotionType.h"
#include "minicraft/item/Recipes.h"
#include "minicraft/item/TileItem.h"
#include "minicraft/item/ToolItem.h"
#include "minicraft/item/ToolType.h"
#include "minicraft/item/WateringCanItem.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/LevelGen.h"
#include "minicraft/level/Structure.h"
#include "minicraft/level/biome/Biomes.h"
#include "minicraft/level/tile/BossWallTile.h"
#include "minicraft/level/tile/CactusTile.h"
#include "minicraft/level/tile/CloudTile.h"
#include "minicraft/level/tile/DecorTile.h"
#include "minicraft/level/tile/DirtTile.h"
#include "minicraft/level/tile/ExplodedTile.h"
#include "minicraft/level/tile/FenceTile.h"
#include "minicraft/level/tile/FlowerTile.h"
#include "minicraft/level/tile/GrassTile.h"
#include "minicraft/level/tile/HardRockTile.h"
#include "minicraft/level/tile/HoleTile.h"
#include "minicraft/level/tile/LavaStoneWallTile.h"
#include "minicraft/level/tile/LavaTile.h"
#include "minicraft/level/tile/OreTile.h"
#include "minicraft/level/tile/PathTile.h"
#include "minicraft/level/tile/RockTile.h"
#include "minicraft/level/tile/SandTile.h"
#include "minicraft/level/tile/SaplingTile.h"
#include "minicraft/level/tile/StairsTile.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/level/tile/TreeTile.h"
#include "minicraft/level/tile/WallTile.h"
#include "minicraft/level/tile/WaterTile.h"
#include "minicraft/level/tile/WoolTile.h"
#include "minicraft/level/tile/farming/CropTile.h"
#include "minicraft/level/tile/farming/FarmTile.h"
#include "minicraft/network/MinicraftProtocol.h"
#include "minicraft/network/Network.h"
#include "minicraft/saveload/LegacyLoad.h"
#include "minicraft/saveload/Load.h"
#include "minicraft/screen/AchievementsDisplay.h"
#include "minicraft/screen/CraftingDisplay.h"
#include "minicraft/screen/EndGameDisplay.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/MultiplayerDisplay.h"
#include "minicraft/screen/OnScreenKeyboardMenu.h"
#include "minicraft/screen/QuestsDisplay.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/ResourcePackDisplay.h"
#include "minicraft/screen/SignDisplay.h"
#include "minicraft/screen/SkinDisplay.h"
#include "minicraft/screen/TitleDisplay.h"
#include "minicraft/screen/TutorialDisplayHandler.h"
#include "minicraft/screen/WorldGenDisplay.h"
#include "minicraft/screen/WorldSelectDisplay.h"
#include "minicraft/screen/entry/ListEntry.h"
#include "minicraft/screen/entry/StringEntry.h"
#include "minicraft/util/AdvancementElement.h"
#include "minicraft/util/Logging.h"

namespace minicraft {

void initializeCoreClasses() {
	Logging::initClass();
	Game::initClass();
	Localization::initClass();
	FileHandler::initClass();
}

void initializeClasses() {
	AdvancementElement::AdvancementTrigger::initClass();
	AdvancementElement::AdvancementTrigger::ImpossibleTrigger::initClass();
	AdvancementElement::AdvancementTrigger::InventoryChangedTrigger::initClass();
	AdvancementElement::AdvancementTrigger::PlacedTileTrigger::initClass();
	AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::initClass();
	CrashHandler::ErrorInfo::ErrorType::initClass();
	Updater::Time::initClass();
	Color::initClass();
	FontStyle::initClass();
	RelPos::initClass();
	Renderer::initClass();
	SpriteLinker::SpriteType::initClass();
	SpriteAnimation::initClass();
	Screen::initClass();
	Settings::initClass();
	InputHandler::initClass();
	Direction::initClass();
	ToolType::initClass();
	Tile::Material::initClass();
	AchievementsDisplay::initClass();
	Load::initClass();
	EntityRegistry::initClass();
	Cow::initClass();
	Pig::initClass();
	DyeItem::DyeColor::initClass();
	Slime::initClass();
	Zombie::initClass();
	Creeper::initClass();
	Skeleton::initClass();
	Snake::initClass();
	Knight::initClass();
	Crafter::initClass();
	Recipes::initClass();
	Crafter::Type::initClass();
	Lantern::Type::initClass();
	Bed::initClass();
	Composter::initClass();
	Tiles::initClass();
	TileItem::TileModel::initClass();
	FlowerTile::FlowerVariant::initClass();
	ToolItem::initClass();
	PotionType::initClass();
	FishingRodItem::initClass();
	WateringCanItem::initClass();
	AirWizard::initClass();
	Biomes::initClass();
	Boat::initClass();
	WallTile::initClass();
	BossWallTile::initClass();
	BurnParticle::initClass();
	CactusTile::initClass();
	CloudTile::initClass();
	ControllerButton::initClass();
	CraftingDisplay::initClass();
	FarmTile::initClass();
	CropTile::initClass();
	DeathChest::initClass();
	DecorTile::initClass();
	DecorTile::decorType::initClass();
	DirtTile::initClass();
	DungeonChest::initClass();
	EndGameDisplay::initClass();
	ExplodedTile::initClass();
	FenceTile::initClass();
	FireSpark::initClass();
	FishingData::initClass();
	GrassTile::initClass();
	HardRockTile::initClass();
	HoleTile::initClass();
	LavaStoneWallTile::initClass();
	LavaTile::initClass();
	LegacyLoad::initClass();
	Level::initClass();
	LevelGen::initClass();
	ListEntry::initClass();
	Menu::Builder::initClass();
	MinicraftProtocol::InputType::initClass();
	MultiplayerDisplay::State::initClass();
	Network::initClass();
	ObsidianKnight::AttackPhase::initClass();
	ObsidianKnight::initClass();
	OnScreenKeyboardMenu::initClass();
	PathTile::initClass();
	Player::initClass();
	ResourcePackDisplay::initClass();
	RockTile::initClass();
	SandParticle::initClass();
	SandTile::initClass();
	SaplingTile::initClass();
	Screen::LightOverlay::initClass();
	Sheep::initClass();
	SignDisplay::initClass();
	SkinDisplay::initClass();
	Sound::initClass();
	StairsTile::initClass();
	StringEntry::initClass();
	TitleDisplay::initClass();
	TreeTile::initClass();
	TreeTile::TreeType::initClass();
	WaterTile::initClass();
	WoolTile::initClass();
	World::initClass();
	WorldGenDisplay::initClass();
}

void initializeContentClasses() {
	BucketItem::Fill::initClass();
	Items::initClass();
	AdvancementElement::initClass();
	OreTile::OreType::initClass();
	QuestsDisplay::initClass();
	Structure::initClass();
	TutorialDisplayHandler::initClass();
	WorldSelectDisplay::initClass();
}

} // namespace minicraft

#include "minicraft/core/ClassRegistry.h"

#include "minicraft/core/CrashHandler.h"
#include "minicraft/core/Game.h"
#include "minicraft/core/Initializer.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/VersionInfo.h"
#include "minicraft/core/World.h"
#include "minicraft/core/io/ClipboardHandler.h"
#include "minicraft/core/io/ControllerButton.h"
#include "minicraft/core/io/FileHandler.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Arrow.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/ExplosionTileTicker.h"
#include "minicraft/entity/FireSpark.h"
#include "minicraft/entity/ItemEntity.h"
#include "minicraft/entity/Spark.h"
#include "minicraft/entity/furniture/Bed.h"
#include "minicraft/entity/furniture/Chest.h"
#include "minicraft/entity/furniture/Composter.h"
#include "minicraft/entity/furniture/Crafter.h"
#include "minicraft/entity/furniture/DeathChest.h"
#include "minicraft/entity/furniture/DungeonChest.h"
#include "minicraft/entity/furniture/Furniture.h"
#include "minicraft/entity/furniture/KnightStatue.h"
#include "minicraft/entity/furniture/Lantern.h"
#include "minicraft/entity/furniture/Spawner.h"
#include "minicraft/entity/furniture/Tnt.h"
#include "minicraft/entity/mob/AirWizard.h"
#include "minicraft/entity/mob/Cow.h"
#include "minicraft/entity/mob/Creeper.h"
#include "minicraft/entity/mob/EnemyMob.h"
#include "minicraft/entity/mob/Knight.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/mob/MobAi.h"
#include "minicraft/entity/mob/ObsidianKnight.h"
#include "minicraft/entity/mob/PassiveMob.h"
#include "minicraft/entity/mob/Pig.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/entity/mob/Sheep.h"
#include "minicraft/entity/mob/Skeleton.h"
#include "minicraft/entity/mob/Slime.h"
#include "minicraft/entity/mob/Snake.h"
#include "minicraft/entity/mob/Zombie.h"
#include "minicraft/entity/particle/BurnParticle.h"
#include "minicraft/entity/particle/FireParticle.h"
#include "minicraft/entity/particle/Particle.h"
#include "minicraft/entity/particle/SandParticle.h"
#include "minicraft/entity/particle/SmashParticle.h"
#include "minicraft/entity/particle/TextParticle.h"
#include "minicraft/entity/particle/WaterParticle.h"
#include "minicraft/entity/vehicle/Boat.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Dimension.h"
#include "minicraft/gfx/Ellipsis.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/FontStyle.h"
#include "minicraft/gfx/Insets.h"
#include "minicraft/gfx/MinicraftImage.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/Rectangle.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/Sprite.h"
#include "minicraft/gfx/SpriteAnimation.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/ArmorItem.h"
#include "minicraft/item/BookItem.h"
#include "minicraft/item/BucketItem.h"
#include "minicraft/item/ClothingItem.h"
#include "minicraft/item/DevItem.h"
#include "minicraft/item/DyeItem.h"
#include "minicraft/item/EntitySummonItem.h"
#include "minicraft/item/FishingData.h"
#include "minicraft/item/FishingRodItem.h"
#include "minicraft/item/FoodItem.h"
#include "minicraft/item/FurnitureItem.h"
#include "minicraft/item/HeartItem.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/MissingItem.h"
#include "minicraft/item/PotionItem.h"
#include "minicraft/item/PotionType.h"
#include "minicraft/item/PowerGloveItem.h"
#include "minicraft/item/Recipe.h"
#include "minicraft/item/Recipes.h"
#include "minicraft/item/StackableItem.h"
#include "minicraft/item/SummonItem.h"
#include "minicraft/item/TileItem.h"
#include "minicraft/item/ToolItem.h"
#include "minicraft/item/ToolType.h"
#include "minicraft/item/UnknownItem.h"
#include "minicraft/item/WateringCanItem.h"
#include "minicraft/item/WoolItem.h"
#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/LevelGen.h"
#include "minicraft/level/Structure.h"
#include "minicraft/level/biome/Biome.h"
#include "minicraft/level/biome/Biomes.h"
#include "minicraft/level/biome/DesertBiome.h"
#include "minicraft/level/biome/DungeonBiome.h"
#include "minicraft/level/biome/ForestBiome.h"
#include "minicraft/level/biome/GemCaveBiome.h"
#include "minicraft/level/biome/GoldCaveBiome.h"
#include "minicraft/level/biome/IronCaveBiome.h"
#include "minicraft/level/biome/LavaStoneCaveBiome.h"
#include "minicraft/level/biome/OceanBiome.h"
#include "minicraft/level/biome/RiverBankBiome.h"
#include "minicraft/level/biome/RiverBiome.h"
#include "minicraft/level/biome/RockBiome.h"
#include "minicraft/level/biome/SkyBiome.h"
#include "minicraft/level/biome/SurfaceBiome.h"
#include "minicraft/level/noise/LevelNoise.h"
#include "minicraft/level/tile/AshedDirtTile.h"
#include "minicraft/level/tile/BossDoorTile.h"
#include "minicraft/level/tile/BossFloorTile.h"
#include "minicraft/level/tile/BossWallTile.h"
#include "minicraft/level/tile/CactusTile.h"
#include "minicraft/level/tile/CloudTile.h"
#include "minicraft/level/tile/ConnectTile.h"
#include "minicraft/level/tile/DecorTile.h"
#include "minicraft/level/tile/DirtTile.h"
#include "minicraft/level/tile/DoorTile.h"
#include "minicraft/level/tile/ExplodedTile.h"
#include "minicraft/level/tile/FenceTile.h"
#include "minicraft/level/tile/FloorTile.h"
#include "minicraft/level/tile/FlowerTile.h"
#include "minicraft/level/tile/GrassTile.h"
#include "minicraft/level/tile/HardRockTile.h"
#include "minicraft/level/tile/HoleTile.h"
#include "minicraft/level/tile/InfiniteFallTile.h"
#include "minicraft/level/tile/LavaBrickTile.h"
#include "minicraft/level/tile/LavaStoneWallTile.h"
#include "minicraft/level/tile/LavaTile.h"
#include "minicraft/level/tile/MaterialTile.h"
#include "minicraft/level/tile/MissingTile.h"
#include "minicraft/level/tile/OreTile.h"
#include "minicraft/level/tile/PathTile.h"
#include "minicraft/level/tile/RockTile.h"
#include "minicraft/level/tile/SandTile.h"
#include "minicraft/level/tile/SaplingTile.h"
#include "minicraft/level/tile/SignTile.h"
#include "minicraft/level/tile/StairsTile.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/level/tile/TorchTile.h"
#include "minicraft/level/tile/TreeTile.h"
#include "minicraft/level/tile/WallTile.h"
#include "minicraft/level/tile/WaterTile.h"
#include "minicraft/level/tile/WoolTile.h"
#include "minicraft/level/tile/entity/SignTileEntity.h"
#include "minicraft/level/tile/farming/CarrotTile.h"
#include "minicraft/level/tile/farming/CropTile.h"
#include "minicraft/level/tile/farming/FarmTile.h"
#include "minicraft/level/tile/farming/HeavenlyBerriesTile.h"
#include "minicraft/level/tile/farming/HellishBerriesTile.h"
#include "minicraft/level/tile/farming/PotatoTile.h"
#include "minicraft/level/tile/farming/TomatoTile.h"
#include "minicraft/level/tile/farming/WheatTile.h"
#include "minicraft/mod/ModCreature.h"
#include "minicraft/mod/ModProjectile.h"
#include "minicraft/network/MinicraftProtocol.h"
#include "minicraft/network/Network.h"
#include "minicraft/saveload/LegacyLoad.h"
#include "minicraft/saveload/Load.h"
#include "minicraft/saveload/Perseverance.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/saveload/Version.h"
#include "minicraft/screen/AchievementsDisplay.h"
#include "minicraft/screen/BookDisplay.h"
#include "minicraft/screen/ContainerDisplay.h"
#include "minicraft/screen/ControlsDisplay.h"
#include "minicraft/screen/CraftingDisplay.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/EndGameDisplay.h"
#include "minicraft/screen/HostDisplay.h"
#include "minicraft/screen/InfoDisplay.h"
#include "minicraft/screen/InventoryMenu.h"
#include "minicraft/screen/ItemListMenu.h"
#include "minicraft/screen/KeyInputDisplay.h"
#include "minicraft/screen/LanguageSettingsDisplay.h"
#include "minicraft/screen/ChunkWaitDisplay.h"
#include "minicraft/screen/LevelTransitionDisplay.h"
#include "minicraft/screen/LoadingDisplay.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/MultiplayerDisplay.h"
#include "minicraft/screen/OnScreenKeyboardMenu.h"
#include "minicraft/screen/OptionsMainMenuDisplay.h"
#include "minicraft/screen/OptionsWorldDisplay.h"
#include "minicraft/screen/PauseDisplay.h"
#include "minicraft/screen/PlayDisplay.h"
#include "minicraft/screen/PlayerDeathDisplay.h"
#include "minicraft/screen/PlayerInvDisplay.h"
#include "minicraft/screen/PopupDisplay.h"
#include "minicraft/screen/QuestsDisplay.h"
#include "minicraft/screen/RecipeMenu.h"
#include "minicraft/screen/RelPos.h"
#include "minicraft/screen/RemoteGameDisplay.h"
#include "minicraft/screen/ResourcePackDisplay.h"
#include "minicraft/screen/SignDisplay.h"
#include "minicraft/screen/SignDisplayMenu.h"
#include "minicraft/screen/SkinDisplay.h"
#include "minicraft/screen/TempDisplay.h"
#include "minicraft/screen/TitleDisplay.h"
#include "minicraft/screen/TutorialDisplayHandler.h"
#include "minicraft/screen/WorldGenDisplay.h"
#include "minicraft/screen/WorldSelectDisplay.h"
#include "minicraft/screen/entry/ArrayEntry.h"
#include "minicraft/screen/entry/BlankEntry.h"
#include "minicraft/screen/entry/BooleanEntry.h"
#include "minicraft/screen/entry/InputEntry.h"
#include "minicraft/screen/entry/ItemEntry.h"
#include "minicraft/screen/entry/ItemListing.h"
#include "minicraft/screen/entry/KeyInputEntry.h"
#include "minicraft/screen/entry/LinkEntry.h"
#include "minicraft/screen/entry/ListEntry.h"
#include "minicraft/screen/entry/RangeEntry.h"
#include "minicraft/screen/entry/RecipeEntry.h"
#include "minicraft/screen/entry/SelectEntry.h"
#include "minicraft/screen/entry/StringEntry.h"
#include "minicraft/util/Achievement.h"
#include "minicraft/util/AdvancementElement.h"
#include "minicraft/util/BookData.h"
#include "minicraft/util/Logging.h"
#include "minicraft/util/MyUtils.h"
#include "minicraft/util/Quest.h"
#include "minicraft/util/Simplex.h"
#include "minicraft/util/TutorialElement.h"
#include "minicraft/util/Vector2.h"

namespace minicraft {

void registerClasses() {
	Class::add<CrashHandler, void>(u"minicraft.core.CrashHandler"_s, nullptr, nullptr);
	Class::add<CrashHandler::ErrorInfo, void>(u"minicraft.core.CrashHandler$ErrorInfo"_s, nullptr, nullptr);
	Class::add<CrashHandler::ErrorInfo::ErrorType, void>(u"minicraft.core.CrashHandler$ErrorInfo$ErrorType"_s, nullptr, nullptr);
	Class::add<Game, void>(u"minicraft.core.Game"_s, nullptr, nullptr);
	Class::add<Initializer, Game>(u"minicraft.core.Initializer"_s, nullptr, nullptr);
	Class::add<Initializer::WindowHandler, void>(u"minicraft.core.Initializer$WindowHandler"_s, nullptr, nullptr);
	Class::add<Renderer, Game>(u"minicraft.core.Renderer"_s, nullptr, nullptr);
	Class::add<Updater, Game>(u"minicraft.core.Updater"_s, nullptr, nullptr);
	Class::add<Updater::Time, void>(u"minicraft.core.Updater$Time"_s, nullptr, nullptr);
	Class::add<VersionInfo, void>(u"minicraft.core.VersionInfo"_s, nullptr, nullptr);
	Class::add<World, Game>(u"minicraft.core.World"_s, nullptr, nullptr);
	Class::add<ClipboardHandler, void>(u"minicraft.core.io.ClipboardHandler"_s, nullptr, nullptr);
	Class::add<ControllerButton, void>(u"minicraft.core.io.ControllerButton"_s, nullptr, nullptr);
	Class::add<FileHandler, Game>(u"minicraft.core.io.FileHandler"_s, nullptr, nullptr);
	Class::add<InputHandler, void>(u"minicraft.core.io.InputHandler"_s, nullptr, nullptr);
	Class::add<InputHandler::Key, void>(u"minicraft.core.io.InputHandler$Key"_s, nullptr, nullptr);
	Class::add<InputHandler::PhysicalKey, InputHandler::Key>(u"minicraft.core.io.InputHandler$PhysicalKey"_s, nullptr, nullptr);
	Class::add<InputHandler::CompoundedKey, InputHandler::Key>(u"minicraft.core.io.InputHandler$CompoundedKey"_s, nullptr, nullptr);
	Class::add<InputHandler::ORKey, InputHandler::Key>(u"minicraft.core.io.InputHandler$ORKey"_s, nullptr, nullptr);
	Class::add<InputHandler::LastInputActivityListener, void>(
		u"minicraft.core.io.InputHandler$LastInputActivityListener"_s, nullptr, nullptr);
	Class::add<Localization, void>(u"minicraft.core.io.Localization"_s, nullptr, nullptr);
	Class::add<Localization::LocaleInformation, void>(u"minicraft.core.io.Localization$LocaleInformation"_s, nullptr, nullptr);
	Class::add<Settings, void>(u"minicraft.core.io.Settings"_s, nullptr, nullptr);
	Class::add<Sound, void>(u"minicraft.core.io.Sound"_s, nullptr, nullptr);
	Class::add<Sound::AudioPointer, void>(u"minicraft.core.io.Sound$AudioPointer"_s, nullptr, nullptr);
	Class::add<Arrow, Entity>(u"minicraft.entity.Arrow"_s, nullptr, nullptr);
	Class::add<Direction, void>(u"minicraft.entity.Direction"_s, nullptr, nullptr);
	Class::add<Entity, void>(u"minicraft.entity.Entity"_s, nullptr, nullptr);
	Class::add<ExplosionTileTicker, Entity>(u"minicraft.entity.ExplosionTileTicker"_s, nullptr, nullptr);
	Class::add<FireSpark, Entity>(u"minicraft.entity.FireSpark"_s, nullptr, nullptr);
	Class::add<ItemEntity, Entity>(u"minicraft.entity.ItemEntity"_s, nullptr, nullptr);
	Class::add<Spark, Entity>(u"minicraft.entity.Spark"_s, nullptr, nullptr);
	Class::add<Bed, Furniture>(u"minicraft.entity.furniture.Bed"_s, []() -> Object* { return new Bed(); }, nullptr);
	Class::add<Chest, Furniture>(u"minicraft.entity.furniture.Chest"_s, []() -> Object* { return new Chest(); }, nullptr);
	Class::add<Composter, Furniture>(u"minicraft.entity.furniture.Composter"_s, []() -> Object* { return new Composter(); }, nullptr);
	Class::add<Crafter, Furniture>(u"minicraft.entity.furniture.Crafter"_s, nullptr, nullptr);
	Class::add<Crafter::Type, void>(u"minicraft.entity.furniture.Crafter$Type"_s, nullptr, nullptr);
	Class::add<DeathChest, Chest>(u"minicraft.entity.furniture.DeathChest"_s, []() -> Object* { return new DeathChest(); }, nullptr);
	Class::add<DungeonChest, Chest>(u"minicraft.entity.furniture.DungeonChest"_s, nullptr, nullptr);
	Class::add<Furniture, Entity>(u"minicraft.entity.furniture.Furniture"_s, nullptr, nullptr);
	Class::add<KnightStatue, Furniture>(
		u"minicraft.entity.furniture.KnightStatue"_s, nullptr, [](int argument) -> Object* { return new KnightStatue(argument); });
	Class::add<Lantern, Furniture>(u"minicraft.entity.furniture.Lantern"_s, nullptr, nullptr);
	Class::add<Lantern::Type, void>(u"minicraft.entity.furniture.Lantern$Type"_s, nullptr, nullptr);
	Class::add<Spawner, Furniture>(u"minicraft.entity.furniture.Spawner"_s, nullptr, nullptr);
	Class::add<Tnt, Furniture>(u"minicraft.entity.furniture.Tnt"_s, []() -> Object* { return new Tnt(); }, nullptr);
	Class::add<AirWizard, EnemyMob>(
		u"minicraft.entity.mob.AirWizard"_s, []() -> Object* { return new AirWizard(); },
		[](int argument) -> Object* { return new AirWizard(argument); });
	Class::add<Cow, PassiveMob>(u"minicraft.entity.mob.Cow"_s, []() -> Object* { return new Cow(); }, nullptr);
	Class::add<Creeper, EnemyMob>(
		u"minicraft.entity.mob.Creeper"_s, nullptr, [](int argument) -> Object* { return new Creeper(argument); });
	Class::add<EnemyMob, MobAi>(u"minicraft.entity.mob.EnemyMob"_s, nullptr, nullptr);
	Class::add<Knight, EnemyMob>(u"minicraft.entity.mob.Knight"_s, nullptr, [](int argument) -> Object* { return new Knight(argument); });
	Class::add<Mob, Entity>(u"minicraft.entity.mob.Mob"_s, nullptr, nullptr);
	Class::add<MobAi, Mob>(u"minicraft.entity.mob.MobAi"_s, nullptr, nullptr);
	Class::add<ModCreature, MobAi>(u"minicraft.mod.ModCreature"_s, nullptr, nullptr);
	Class::add<ModProjectile, Entity>(u"minicraft.mod.ModProjectile"_s, nullptr, nullptr);
	Class::add<ObsidianKnight, EnemyMob>(
		u"minicraft.entity.mob.ObsidianKnight"_s, nullptr, [](int argument) -> Object* { return new ObsidianKnight(argument); });
	Class::add<ObsidianKnight::AttackPhase, void>(u"minicraft.entity.mob.ObsidianKnight$AttackPhase"_s, nullptr, nullptr);
	Class::add<PassiveMob, MobAi>(u"minicraft.entity.mob.PassiveMob"_s, nullptr, nullptr);
	Class::add<Pig, PassiveMob>(u"minicraft.entity.mob.Pig"_s, []() -> Object* { return new Pig(); }, nullptr);
	Class::add<Player, Mob>(u"minicraft.entity.mob.Player"_s, nullptr, nullptr);
	Class::add<Sheep, PassiveMob>(u"minicraft.entity.mob.Sheep"_s, []() -> Object* { return new Sheep(); }, nullptr);
	Class::add<Skeleton, EnemyMob>(
		u"minicraft.entity.mob.Skeleton"_s, nullptr, [](int argument) -> Object* { return new Skeleton(argument); });
	Class::add<Slime, EnemyMob>(u"minicraft.entity.mob.Slime"_s, nullptr, [](int argument) -> Object* { return new Slime(argument); });
	Class::add<Snake, EnemyMob>(u"minicraft.entity.mob.Snake"_s, nullptr, [](int argument) -> Object* { return new Snake(argument); });
	Class::add<Zombie, EnemyMob>(u"minicraft.entity.mob.Zombie"_s, nullptr, [](int argument) -> Object* { return new Zombie(argument); });
	Class::add<BurnParticle, Particle>(u"minicraft.entity.particle.BurnParticle"_s, nullptr, nullptr);
	Class::add<FireParticle, Particle>(u"minicraft.entity.particle.FireParticle"_s, nullptr, nullptr);
	Class::add<Particle, Entity>(u"minicraft.entity.particle.Particle"_s, nullptr, nullptr);
	Class::add<SandParticle, Particle>(u"minicraft.entity.particle.SandParticle"_s, nullptr, nullptr);
	Class::add<SmashParticle, Particle>(u"minicraft.entity.particle.SmashParticle"_s, nullptr, nullptr);
	Class::add<TextParticle, Particle>(u"minicraft.entity.particle.TextParticle"_s, nullptr, nullptr);
	Class::add<WaterParticle, Particle>(u"minicraft.entity.particle.WaterParticle"_s, nullptr, nullptr);
	Class::add<Boat, Entity>(u"minicraft.entity.vehicle.Boat"_s, nullptr, nullptr);
	Class::add<Color, void>(u"minicraft.gfx.Color"_s, nullptr, nullptr);
	Class::add<Dimension, void>(u"minicraft.gfx.Dimension"_s, nullptr, nullptr);
	Class::add<Ellipsis, void>(u"minicraft.gfx.Ellipsis"_s, nullptr, nullptr);
	Class::add<Ellipsis::SequentialEllipsis, Ellipsis>(u"minicraft.gfx.Ellipsis$SequentialEllipsis"_s, nullptr, nullptr);
	Class::add<Ellipsis::SmoothEllipsis, Ellipsis>(u"minicraft.gfx.Ellipsis$SmoothEllipsis"_s, nullptr, nullptr);
	Class::add<Ellipsis::DotUpdater, void>(u"minicraft.gfx.Ellipsis$DotUpdater"_s, nullptr, nullptr);
	Class::add<Ellipsis::DotUpdater::TickUpdater, Ellipsis::DotUpdater>(
		u"minicraft.gfx.Ellipsis$DotUpdater$TickUpdater"_s, nullptr, nullptr);
	Class::add<Ellipsis::DotUpdater::TimeUpdater, Ellipsis::DotUpdater>(
		u"minicraft.gfx.Ellipsis$DotUpdater$TimeUpdater"_s, nullptr, nullptr);
	Class::add<Ellipsis::DotUpdater::CallUpdater, Ellipsis::DotUpdater>(
		u"minicraft.gfx.Ellipsis$DotUpdater$CallUpdater"_s, nullptr, nullptr);
	Class::add<Font, void>(u"minicraft.gfx.Font"_s, nullptr, nullptr);
	Class::add<FontStyle, void>(u"minicraft.gfx.FontStyle"_s, nullptr, nullptr);
	Class::add<Insets, void>(u"minicraft.gfx.Insets"_s, nullptr, nullptr);
	Class::add<MinicraftImage, void>(u"minicraft.gfx.MinicraftImage"_s, nullptr, nullptr);
	Class::add<MinicraftImage::MinicraftImageDimensionIncompatibleException, void>(
		u"minicraft.gfx.MinicraftImage$MinicraftImageDimensionIncompatibleException"_s, nullptr, nullptr);
	Class::add<MinicraftImage::MinicraftImageRequestOutOfBoundsException, void>(
		u"minicraft.gfx.MinicraftImage$MinicraftImageRequestOutOfBoundsException"_s, nullptr, nullptr);
	Class::add<Point, void>(u"minicraft.gfx.Point"_s, nullptr, nullptr);
	Class::add<Rectangle, void>(u"minicraft.gfx.Rectangle"_s, nullptr, nullptr);
	Class::add<Screen, void>(u"minicraft.gfx.Screen"_s, nullptr, nullptr);
	Class::add<Screen::ClearRendering, void>(u"minicraft.gfx.Screen$ClearRendering"_s, nullptr, nullptr);
	Class::add<Screen::SolidClearRendering, Screen::ClearRendering>(u"minicraft.gfx.Screen$SolidClearRendering"_s, nullptr, nullptr);
	Class::add<Screen::PlainClearRendering, Screen::ClearRendering>(u"minicraft.gfx.Screen$PlainClearRendering"_s, nullptr, nullptr);
	Class::add<Screen::SpriteRendering, void>(u"minicraft.gfx.Screen$SpriteRendering"_s, nullptr, nullptr);
	Class::add<Screen::FillRectRendering, void>(u"minicraft.gfx.Screen$FillRectRendering"_s, nullptr, nullptr);
	Class::add<Screen::DrawRectRendering, void>(u"minicraft.gfx.Screen$DrawRectRendering"_s, nullptr, nullptr);
	Class::add<Screen::DrawLineRendering, void>(u"minicraft.gfx.Screen$DrawLineRendering"_s, nullptr, nullptr);
	Class::add<Screen::DrawLineSpecialRendering, void>(u"minicraft.gfx.Screen$DrawLineSpecialRendering"_s, nullptr, nullptr);
	Class::add<Screen::OverlayRendering, void>(u"minicraft.gfx.Screen$OverlayRendering"_s, nullptr, nullptr);
	Class::add<Screen::LightOverlay, void>(u"minicraft.gfx.Screen$LightOverlay"_s, nullptr, nullptr);
	Class::add<Sprite, void>(u"minicraft.gfx.Sprite"_s, nullptr, nullptr);
	Class::add<Sprite::Px, void>(u"minicraft.gfx.Sprite$Px"_s, nullptr, nullptr);
	Class::add<SpriteAnimation, void>(u"minicraft.gfx.SpriteAnimation"_s, nullptr, nullptr);
	Class::add<SpriteLinker, void>(u"minicraft.gfx.SpriteLinker"_s, nullptr, nullptr);
	Class::add<SpriteLinker::SpriteMeta, void>(u"minicraft.gfx.SpriteLinker$SpriteMeta"_s, nullptr, nullptr);
	Class::add<SpriteLinker::SpriteType, void>(u"minicraft.gfx.SpriteLinker$SpriteType"_s, nullptr, nullptr);
	Class::add<SpriteLinker::LinkedSprite, void>(u"minicraft.gfx.SpriteLinker$LinkedSprite"_s, nullptr, nullptr);
	Class::add<ArmorItem, StackableItem>(u"minicraft.item.ArmorItem"_s, nullptr, nullptr);
	Class::add<BookItem, Item>(u"minicraft.item.BookItem"_s, nullptr, nullptr);
	Class::add<BucketItem, StackableItem>(u"minicraft.item.BucketItem"_s, nullptr, nullptr);
	Class::add<BucketItem::Fill, void>(u"minicraft.item.BucketItem$Fill"_s, nullptr, nullptr);
	Class::add<ClothingItem, StackableItem>(u"minicraft.item.ClothingItem"_s, nullptr, nullptr);
	Class::add<DevItem, StackableItem>(u"minicraft.item.DevItem"_s, nullptr, nullptr);
	Class::add<DyeItem, StackableItem>(u"minicraft.item.DyeItem"_s, nullptr, nullptr);
	Class::add<DyeItem::DyeColor, void>(u"minicraft.item.DyeItem$DyeColor"_s, nullptr, nullptr);
	Class::add<EntitySummonItem, StackableItem>(u"minicraft.item.EntitySummonItem"_s, nullptr, nullptr);
	Class::add<FishingData, void>(u"minicraft.item.FishingData"_s, nullptr, nullptr);
	Class::add<FishingRodItem, Item>(u"minicraft.item.FishingRodItem"_s, nullptr, nullptr);
	Class::add<FoodItem, StackableItem>(u"minicraft.item.FoodItem"_s, nullptr, nullptr);
	Class::add<FurnitureItem, Item>(u"minicraft.item.FurnitureItem"_s, nullptr, nullptr);
	Class::add<HeartItem, StackableItem>(u"minicraft.item.HeartItem"_s, nullptr, nullptr);
	Class::add<Inventory, void>(u"minicraft.item.Inventory"_s, nullptr, nullptr);
	Class::add<Item, void>(u"minicraft.item.Item"_s, nullptr, nullptr);
	Class::add<Items, void>(u"minicraft.item.Items"_s, nullptr, nullptr);
	Class::add<Items::CreativeModeInventory, Inventory>(u"minicraft.item.Items$CreativeModeInventory"_s, nullptr, nullptr);
	Class::add<MissingItem, Item>(u"minicraft.item.MissingItem"_s, nullptr, nullptr);
	Class::add<PotionItem, StackableItem>(u"minicraft.item.PotionItem"_s, nullptr, nullptr);
	Class::add<PotionType, void>(u"minicraft.item.PotionType"_s, nullptr, nullptr);
	Class::add<PowerGloveItem, Item>(u"minicraft.item.PowerGloveItem"_s, nullptr, nullptr);
	Class::add<Recipe, void>(u"minicraft.item.Recipe"_s, nullptr, nullptr);
	Class::add<Recipes, void>(u"minicraft.item.Recipes"_s, nullptr, nullptr);
	Class::add<StackableItem, Item>(u"minicraft.item.StackableItem"_s, nullptr, nullptr);
	Class::add<SummonItem, StackableItem>(u"minicraft.item.SummonItem"_s, nullptr, nullptr);
	Class::add<TileItem, StackableItem>(u"minicraft.item.TileItem"_s, nullptr, nullptr);
	Class::add<TileItem::TileModel, void>(u"minicraft.item.TileItem$TileModel"_s, nullptr, nullptr);
	Class::add<ToolItem, Item>(u"minicraft.item.ToolItem"_s, nullptr, nullptr);
	Class::add<ToolType, void>(u"minicraft.item.ToolType"_s, nullptr, nullptr);
	Class::add<UnknownItem, StackableItem>(u"minicraft.item.UnknownItem"_s, nullptr, nullptr);
	Class::add<WateringCanItem, Item>(u"minicraft.item.WateringCanItem"_s, nullptr, nullptr);
	Class::add<WoolItem, TileItem>(u"minicraft.item.WoolItem"_s, nullptr, nullptr);
	Class::add<ChunkManager, void>(u"minicraft.level.ChunkManager"_s, nullptr, nullptr);
	Class::add<ChunkManager::Chunk, void>(u"minicraft.level.ChunkManager$Chunk"_s, nullptr, nullptr);
	Class::add<Level, void>(u"minicraft.level.Level"_s, nullptr, nullptr);
	Class::add<LevelGen, void>(u"minicraft.level.LevelGen"_s, nullptr, nullptr);
	Class::add<Structure, void>(u"minicraft.level.Structure"_s, nullptr, nullptr);
	Class::add<Structure::TilePoint, void>(u"minicraft.level.Structure$TilePoint"_s, nullptr, nullptr);
	Class::add<Biome, void>(u"minicraft.level.biome.Biome"_s, nullptr, nullptr);
	Class::add<Biomes, void>(u"minicraft.level.biome.Biomes"_s, nullptr, nullptr);
	Class::add<Biomes::BiomeCollection, void>(u"minicraft.level.biome.Biomes$BiomeCollection"_s, nullptr, nullptr);
	Class::add<DesertBiome, Biome>(u"minicraft.level.biome.DesertBiome"_s, nullptr, nullptr);
	Class::add<DungeonBiome, Biome>(u"minicraft.level.biome.DungeonBiome"_s, nullptr, nullptr);
	Class::add<ForestBiome, Biome>(u"minicraft.level.biome.ForestBiome"_s, nullptr, nullptr);
	Class::add<GemCaveBiome, Biome>(u"minicraft.level.biome.GemCaveBiome"_s, nullptr, nullptr);
	Class::add<GoldCaveBiome, Biome>(u"minicraft.level.biome.GoldCaveBiome"_s, nullptr, nullptr);
	Class::add<IronCaveBiome, Biome>(u"minicraft.level.biome.IronCaveBiome"_s, nullptr, nullptr);
	Class::add<LavaStoneCaveBiome, Biome>(u"minicraft.level.biome.LavaStoneCaveBiome"_s, nullptr, nullptr);
	Class::add<OceanBiome, Biome>(u"minicraft.level.biome.OceanBiome"_s, nullptr, nullptr);
	Class::add<RiverBankBiome, Biome>(u"minicraft.level.biome.RiverBankBiome"_s, nullptr, nullptr);
	Class::add<RiverBiome, Biome>(u"minicraft.level.biome.RiverBiome"_s, nullptr, nullptr);
	Class::add<RockBiome, Biome>(u"minicraft.level.biome.RockBiome"_s, nullptr, nullptr);
	Class::add<SkyBiome, Biome>(u"minicraft.level.biome.SkyBiome"_s, nullptr, nullptr);
	Class::add<SurfaceBiome, Biome>(u"minicraft.level.biome.SurfaceBiome"_s, nullptr, nullptr);
	Class::add<LevelNoise, void>(u"minicraft.level.noise.LevelNoise"_s, nullptr, nullptr);
	Class::add<AshedDirtTile, Tile>(u"minicraft.level.tile.AshedDirtTile"_s, nullptr, nullptr);
	Class::add<BossDoorTile, DoorTile>(u"minicraft.level.tile.BossDoorTile"_s, nullptr, nullptr);
	Class::add<BossFloorTile, FloorTile>(u"minicraft.level.tile.BossFloorTile"_s, nullptr, nullptr);
	Class::add<BossWallTile, WallTile>(u"minicraft.level.tile.BossWallTile"_s, nullptr, nullptr);
	Class::add<CactusTile, Tile>(u"minicraft.level.tile.CactusTile"_s, nullptr, nullptr);
	Class::add<CloudTile, Tile>(u"minicraft.level.tile.CloudTile"_s, nullptr, nullptr);
	Class::add<MissingTile, Tile>(u"minicraft.level.tile.MissingTile"_s, nullptr, nullptr);
	Class::add<ConnectTile, Tile>(u"minicraft.level.tile.ConnectTile"_s, nullptr, nullptr);
	Class::add<DecorTile, Tile>(u"minicraft.level.tile.DecorTile"_s, nullptr, nullptr);
	Class::add<DecorTile::decorType, void>(u"minicraft.level.tile.DecorTile$decorType"_s, nullptr, nullptr);
	Class::add<DirtTile, Tile>(u"minicraft.level.tile.DirtTile"_s, nullptr, nullptr);
	Class::add<DoorTile, Tile>(u"minicraft.level.tile.DoorTile"_s, nullptr, nullptr);
	Class::add<ExplodedTile, Tile>(u"minicraft.level.tile.ExplodedTile"_s, nullptr, nullptr);
	Class::add<FenceTile, Tile>(u"minicraft.level.tile.FenceTile"_s, nullptr, nullptr);
	Class::add<FloorTile, Tile>(u"minicraft.level.tile.FloorTile"_s, nullptr, nullptr);
	Class::add<FlowerTile, Tile>(u"minicraft.level.tile.FlowerTile"_s, nullptr, nullptr);
	Class::add<FlowerTile::FlowerVariant, void>(u"minicraft.level.tile.FlowerTile$FlowerVariant"_s, nullptr, nullptr);
	Class::add<GrassTile, Tile>(u"minicraft.level.tile.GrassTile"_s, nullptr, nullptr);
	Class::add<HardRockTile, Tile>(u"minicraft.level.tile.HardRockTile"_s, nullptr, nullptr);
	Class::add<HoleTile, Tile>(u"minicraft.level.tile.HoleTile"_s, nullptr, nullptr);
	Class::add<InfiniteFallTile, Tile>(u"minicraft.level.tile.InfiniteFallTile"_s, nullptr, nullptr);
	Class::add<LavaBrickTile, Tile>(u"minicraft.level.tile.LavaBrickTile"_s, nullptr, nullptr);
	Class::add<LavaStoneWallTile, Tile>(u"minicraft.level.tile.LavaStoneWallTile"_s, nullptr, nullptr);
	Class::add<LavaTile, Tile>(u"minicraft.level.tile.LavaTile"_s, nullptr, nullptr);
	Class::add<MaterialTile, Tile>(u"minicraft.level.tile.MaterialTile"_s, nullptr, nullptr);
	Class::add<OreTile, Tile>(u"minicraft.level.tile.OreTile"_s, nullptr, nullptr);
	Class::add<OreTile::OreType, void>(u"minicraft.level.tile.OreTile$OreType"_s, nullptr, nullptr);
	Class::add<PathTile, Tile>(u"minicraft.level.tile.PathTile"_s, nullptr, nullptr);
	Class::add<RockTile, Tile>(u"minicraft.level.tile.RockTile"_s, nullptr, nullptr);
	Class::add<SandTile, Tile>(u"minicraft.level.tile.SandTile"_s, nullptr, nullptr);
	Class::add<SaplingTile, Tile>(u"minicraft.level.tile.SaplingTile"_s, nullptr, nullptr);
	Class::add<SignTile, Tile>(u"minicraft.level.tile.SignTile"_s, nullptr, nullptr);
	Class::add<StairsTile, Tile>(u"minicraft.level.tile.StairsTile"_s, nullptr, nullptr);
	Class::add<Tile, void>(u"minicraft.level.tile.Tile"_s, nullptr, nullptr);
	Class::add<Tile::Material, void>(u"minicraft.level.tile.Tile$Material"_s, nullptr, nullptr);
	Class::add<Tiles, void>(u"minicraft.level.tile.Tiles"_s, nullptr, nullptr);
	Class::add<TorchTile, Tile>(u"minicraft.level.tile.TorchTile"_s, nullptr, nullptr);
	Class::add<TreeTile, Tile>(u"minicraft.level.tile.TreeTile"_s, nullptr, nullptr);
	Class::add<TreeTile::TreeType, void>(u"minicraft.level.tile.TreeTile$TreeType"_s, nullptr, nullptr);
	Class::add<WallTile, Tile>(u"minicraft.level.tile.WallTile"_s, nullptr, nullptr);
	Class::add<WaterTile, Tile>(u"minicraft.level.tile.WaterTile"_s, nullptr, nullptr);
	Class::add<WoolTile, Tile>(u"minicraft.level.tile.WoolTile"_s, nullptr, nullptr);
	Class::add<SignTileEntity, Entity>(
		u"minicraft.level.tile.entity.SignTileEntity"_s, []() -> Object* { return new SignTileEntity(); }, nullptr);
	Class::add<CarrotTile, CropTile>(u"minicraft.level.tile.farming.CarrotTile"_s, nullptr, nullptr);
	Class::add<CropTile, FarmTile>(u"minicraft.level.tile.farming.CropTile"_s, nullptr, nullptr);
	Class::add<FarmTile, Tile>(u"minicraft.level.tile.farming.FarmTile"_s, nullptr, nullptr);
	Class::add<HeavenlyBerriesTile, CropTile>(u"minicraft.level.tile.farming.HeavenlyBerriesTile"_s, nullptr, nullptr);
	Class::add<HellishBerriesTile, CropTile>(u"minicraft.level.tile.farming.HellishBerriesTile"_s, nullptr, nullptr);
	Class::add<PotatoTile, CropTile>(u"minicraft.level.tile.farming.PotatoTile"_s, nullptr, nullptr);
	Class::add<TomatoTile, CropTile>(u"minicraft.level.tile.farming.TomatoTile"_s, nullptr, nullptr);
	Class::add<WheatTile, CropTile>(u"minicraft.level.tile.farming.WheatTile"_s, nullptr, nullptr);
	Class::add<MinicraftProtocol::InputType, void>(u"minicraft.network.MinicraftProtocol$InputType"_s, nullptr, nullptr);
	Class::add<Network, Game>(u"minicraft.network.Network"_s, nullptr, nullptr);
	Class::add<LegacyLoad, void>(u"minicraft.saveload.LegacyLoad"_s, nullptr, nullptr);
	Class::add<Load, void>(u"minicraft.saveload.Load"_s, nullptr, nullptr);
	Class::add<Perseverance, void>(u"minicraft.saveload.Perseverance"_s, nullptr, nullptr);
	Class::add<Save, void>(u"minicraft.saveload.Save"_s, nullptr, nullptr);
	Class::add<Version, void>(u"minicraft.saveload.Version"_s, nullptr, nullptr);
	Class::add<AchievementsDisplay, Display>(u"minicraft.screen.AchievementsDisplay"_s, nullptr, nullptr);
	Class::add<BookDisplay, Display>(u"minicraft.screen.BookDisplay"_s, nullptr, nullptr);
	Class::add<ContainerDisplay, Display>(u"minicraft.screen.ContainerDisplay"_s, nullptr, nullptr);
	Class::add<ControlsDisplay, Display>(u"minicraft.screen.ControlsDisplay"_s, nullptr, nullptr);
	Class::add<CraftingDisplay, Display>(u"minicraft.screen.CraftingDisplay"_s, nullptr, nullptr);
	Class::add<Display, void>(u"minicraft.screen.Display"_s, nullptr, nullptr);
	Class::add<EndGameDisplay, Display>(u"minicraft.screen.EndGameDisplay"_s, nullptr, nullptr);
	Class::add<InfoDisplay, Display>(u"minicraft.screen.InfoDisplay"_s, nullptr, nullptr);
	Class::add<InventoryMenu, ItemListMenu>(u"minicraft.screen.InventoryMenu"_s, nullptr, nullptr);
	Class::add<ItemListMenu, Menu>(u"minicraft.screen.ItemListMenu"_s, nullptr, nullptr);
	Class::add<KeyInputDisplay, Display>(u"minicraft.screen.KeyInputDisplay"_s, nullptr, nullptr);
	Class::add<LanguageSettingsDisplay, Display>(u"minicraft.screen.LanguageSettingsDisplay"_s, nullptr, nullptr);
	Class::add<ChunkWaitDisplay, Display>(u"minicraft.screen.ChunkWaitDisplay"_s, nullptr, nullptr);
	Class::add<LevelTransitionDisplay, Display>(u"minicraft.screen.LevelTransitionDisplay"_s, nullptr, nullptr);
	Class::add<LoadingDisplay, Display>(u"minicraft.screen.LoadingDisplay"_s, nullptr, nullptr);
	Class::add<Menu, void>(u"minicraft.screen.Menu"_s, nullptr, nullptr);
	Class::add<Menu::Builder, void>(u"minicraft.screen.Menu$Builder"_s, nullptr, nullptr);
	Class::add<MultiplayerDisplay, Display>(u"minicraft.screen.MultiplayerDisplay"_s, nullptr, nullptr);
	Class::add<HostDisplay, Display>(u"minicraft.screen.HostDisplay"_s, nullptr, nullptr);
	Class::add<RemoteGameDisplay, Display>(u"minicraft.screen.RemoteGameDisplay"_s, nullptr, nullptr);
	Class::add<OnScreenKeyboardMenu, Menu>(u"minicraft.screen.OnScreenKeyboardMenu"_s, nullptr, nullptr);
	Class::add<OnScreenKeyboardMenu::VirtualKey, void>(u"minicraft.screen.OnScreenKeyboardMenu$VirtualKey"_s, nullptr, nullptr);
	Class::add<OnScreenKeyboardMenu::StickyVirtualKey, OnScreenKeyboardMenu::VirtualKey>(
		u"minicraft.screen.OnScreenKeyboardMenu$StickyVirtualKey"_s, nullptr, nullptr);
	Class::add<OnScreenKeyboardMenu::OnScreenKeyboardMenuTickActionCompleted, void>(
		u"minicraft.screen.OnScreenKeyboardMenu$OnScreenKeyboardMenuTickActionCompleted"_s, nullptr, nullptr);
	Class::add<OnScreenKeyboardMenu::OnScreenKeyboardMenuBackspaceButtonActed, void>(
		u"minicraft.screen.OnScreenKeyboardMenu$OnScreenKeyboardMenuBackspaceButtonActed"_s, nullptr, nullptr);
	Class::add<OptionsMainMenuDisplay, Display>(u"minicraft.screen.OptionsMainMenuDisplay"_s, nullptr, nullptr);
	Class::add<OptionsWorldDisplay, Display>(u"minicraft.screen.OptionsWorldDisplay"_s, nullptr, nullptr);
	Class::add<PauseDisplay, Display>(u"minicraft.screen.PauseDisplay"_s, nullptr, nullptr);
	Class::add<PlayDisplay, Display>(u"minicraft.screen.PlayDisplay"_s, nullptr, nullptr);
	Class::add<PlayerDeathDisplay, Display>(u"minicraft.screen.PlayerDeathDisplay"_s, nullptr, nullptr);
	Class::add<PlayerInvDisplay, Display>(u"minicraft.screen.PlayerInvDisplay"_s, nullptr, nullptr);
	Class::add<PopupDisplay, Display>(u"minicraft.screen.PopupDisplay"_s, nullptr, nullptr);
	Class::add<PopupDisplay::PopupActionCallback, void>(u"minicraft.screen.PopupDisplay$PopupActionCallback"_s, nullptr, nullptr);
	Class::add<PopupDisplay::PopupConfig, void>(u"minicraft.screen.PopupDisplay$PopupConfig"_s, nullptr, nullptr);
	Class::add<QuestsDisplay, Display>(u"minicraft.screen.QuestsDisplay"_s, nullptr, nullptr);
	Class::add<QuestsDisplay::SeriesInformationDisplay, Display>(
		u"minicraft.screen.QuestsDisplay$SeriesInformationDisplay"_s, nullptr, nullptr);
	Class::add<QuestsDisplay::SeriesInformationDisplay::SeriesQuestViewerDisplay, Display>(
		u"minicraft.screen.QuestsDisplay$SeriesInformationDisplay$SeriesQuestViewerDisplay"_s, nullptr, nullptr);
	Class::add<QuestsDisplay::SeriesInformationDisplay::SeriesQuestViewerDisplay::QuestInformationDisplay, Display>(
		u"minicraft.screen.QuestsDisplay$SeriesInformationDisplay$SeriesQuestViewerDisplay$QuestInformationDisplay"_s, nullptr, nullptr);
	Class::add<RecipeMenu, ItemListMenu>(u"minicraft.screen.RecipeMenu"_s, nullptr, nullptr);
	Class::add<RelPos, void>(u"minicraft.screen.RelPos"_s, nullptr, nullptr);
	Class::add<ResourcePackDisplay, Display>(u"minicraft.screen.ResourcePackDisplay"_s, nullptr, nullptr);
	Class::add<ResourcePackDisplay::WatcherThread, void>(u"minicraft.screen.ResourcePackDisplay$WatcherThread"_s, nullptr, nullptr);
	Class::add<ResourcePackDisplay::ResourcePack, void>(u"minicraft.screen.ResourcePackDisplay$ResourcePack"_s, nullptr, nullptr);
	Class::add<SignDisplay, Display>(u"minicraft.screen.SignDisplay"_s, nullptr, nullptr);
	Class::add<SignDisplay::SignEditor, void>(u"minicraft.screen.SignDisplay$SignEditor"_s, nullptr, nullptr);
	Class::add<SignDisplayMenu, Menu>(u"minicraft.screen.SignDisplayMenu"_s, nullptr, nullptr);
	Class::add<SkinDisplay, Display>(u"minicraft.screen.SkinDisplay"_s, nullptr, nullptr);
	Class::add<SkinDisplay::WatcherThread, void>(u"minicraft.screen.SkinDisplay$WatcherThread"_s, nullptr, nullptr);
	Class::add<TempDisplay, Display>(u"minicraft.screen.TempDisplay"_s, nullptr, nullptr);
	Class::add<TitleDisplay, Display>(u"minicraft.screen.TitleDisplay"_s, nullptr, nullptr);
	Class::add<TutorialDisplayHandler, void>(u"minicraft.screen.TutorialDisplayHandler"_s, nullptr, nullptr);
	Class::add<TutorialDisplayHandler::ControlGuide, void>(u"minicraft.screen.TutorialDisplayHandler$ControlGuide"_s, nullptr, nullptr);
	Class::add<WorldGenDisplay, Display>(u"minicraft.screen.WorldGenDisplay"_s, nullptr, nullptr);
	Class::add<WorldSelectDisplay, Display>(u"minicraft.screen.WorldSelectDisplay"_s, nullptr, nullptr);
	Class::add<ArrayEntry, ListEntry>(u"minicraft.screen.entry.ArrayEntry"_s, nullptr, nullptr);
	Class::add<BlankEntry, ListEntry>(u"minicraft.screen.entry.BlankEntry"_s, nullptr, nullptr);
	Class::add<BooleanEntry, ArrayEntry>(u"minicraft.screen.entry.BooleanEntry"_s, nullptr, nullptr);
	Class::add<InputEntry, ListEntry>(u"minicraft.screen.entry.InputEntry"_s, nullptr, nullptr);
	Class::add<ItemEntry, ListEntry>(u"minicraft.screen.entry.ItemEntry"_s, nullptr, nullptr);
	Class::add<ItemListing, ItemEntry>(u"minicraft.screen.entry.ItemListing"_s, nullptr, nullptr);
	Class::add<KeyInputEntry, SelectEntry>(u"minicraft.screen.entry.KeyInputEntry"_s, nullptr, nullptr);
	Class::add<LinkEntry, SelectEntry>(u"minicraft.screen.entry.LinkEntry"_s, nullptr, nullptr);
	Class::add<ListEntry, void>(u"minicraft.screen.entry.ListEntry"_s, nullptr, nullptr);
	Class::add<RangeEntry, ArrayEntry>(u"minicraft.screen.entry.RangeEntry"_s, nullptr, nullptr);
	Class::add<RecipeEntry, ItemEntry>(u"minicraft.screen.entry.RecipeEntry"_s, nullptr, nullptr);
	Class::add<SelectEntry, ListEntry>(u"minicraft.screen.entry.SelectEntry"_s, nullptr, nullptr);
	Class::add<StringEntry, ListEntry>(u"minicraft.screen.entry.StringEntry"_s, nullptr, nullptr);
	Class::add<Achievement, void>(u"minicraft.util.Achievement"_s, nullptr, nullptr);
	Class::add<AdvancementElement, void>(u"minicraft.util.AdvancementElement"_s, nullptr, nullptr);
	Class::add<AdvancementElement::ElementCriterion, void>(u"minicraft.util.AdvancementElement$ElementCriterion"_s, nullptr, nullptr);
	Class::add<AdvancementElement::ElementRewards, void>(u"minicraft.util.AdvancementElement$ElementRewards"_s, nullptr, nullptr);
	Class::add<AdvancementElement::AdvancementTrigger, void>(u"minicraft.util.AdvancementElement$AdvancementTrigger"_s, nullptr, nullptr);
	Class::add<AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler, void>(
		u"minicraft.util.AdvancementElement$AdvancementTrigger$AdvancementTriggerConditionHandler"_s, nullptr, nullptr);
	Class::add<AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementTriggerConditions, void>(
		u"minicraft.util.AdvancementElement$AdvancementTrigger$AdvancementTriggerConditionHandler$AdvancementTriggerConditions"_s, nullptr,
		nullptr);
	Class::add<AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions, void>(
		u"minicraft.util.AdvancementElement$AdvancementTrigger$AdvancementTriggerConditionHandler$AdvancementCriterionConditions"_s,
		nullptr, nullptr);
	Class::add<AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::Rangeable, void>(
		u"minicraft.util.AdvancementElement$AdvancementTrigger$AdvancementTriggerConditionHandler$AdvancementCriterionConditions$Rangeable"_s,
		nullptr, nullptr);
	Class::add<AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::ItemConditions,
		void>(
		u"minicraft.util.AdvancementElement$AdvancementTrigger$AdvancementTriggerConditionHandler$AdvancementCriterionConditions$ItemConditions"_s,
		nullptr, nullptr);
	Class::add<
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions::LocationConditions,
		void>(
		u"minicraft.util.AdvancementElement$AdvancementTrigger$AdvancementTriggerConditionHandler$AdvancementCriterionConditions$LocationConditions"_s,
		nullptr, nullptr);
	Class::add<AdvancementElement::AdvancementTrigger::ImpossibleTrigger, AdvancementElement::AdvancementTrigger>(
		u"minicraft.util.AdvancementElement$AdvancementTrigger$ImpossibleTrigger"_s, nullptr, nullptr);
	Class::add<AdvancementElement::AdvancementTrigger::ImpossibleTrigger::ImpossibleTriggerConditionHandler,
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler>(
		u"minicraft.util.AdvancementElement$AdvancementTrigger$ImpossibleTrigger$ImpossibleTriggerConditionHandler"_s, nullptr, nullptr);
	Class::add<AdvancementElement::AdvancementTrigger::InventoryChangedTrigger, AdvancementElement::AdvancementTrigger>(
		u"minicraft.util.AdvancementElement$AdvancementTrigger$InventoryChangedTrigger"_s, nullptr, nullptr);
	Class::add<AdvancementElement::AdvancementTrigger::InventoryChangedTrigger::InventoryChangedTriggerConditionHandler,
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler>(
		u"minicraft.util.AdvancementElement$AdvancementTrigger$InventoryChangedTrigger$InventoryChangedTriggerConditionHandler"_s, nullptr,
		nullptr);
	Class::add<AdvancementElement::AdvancementTrigger::InventoryChangedTrigger::InventoryChangedTriggerConditionHandler::
				   InventoryChangedTriggerConditions,
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementTriggerConditions>(
		u"minicraft.util.AdvancementElement$AdvancementTrigger$InventoryChangedTrigger$InventoryChangedTriggerConditionHandler$InventoryChangedTriggerConditions"_s,
		nullptr, nullptr);
	Class::add<AdvancementElement::AdvancementTrigger::InventoryChangedTrigger::InventoryChangedTriggerConditionHandler::
				   InventoryChangedCriterionConditions,
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions>(
		u"minicraft.util.AdvancementElement$AdvancementTrigger$InventoryChangedTrigger$InventoryChangedTriggerConditionHandler$InventoryChangedCriterionConditions"_s,
		nullptr, nullptr);
	Class::add<AdvancementElement::AdvancementTrigger::PlacedTileTrigger, AdvancementElement::AdvancementTrigger>(
		u"minicraft.util.AdvancementElement$AdvancementTrigger$PlacedTileTrigger"_s, nullptr, nullptr);
	Class::add<AdvancementElement::AdvancementTrigger::PlacedTileTrigger::PlacedTileTriggerConditionHandler,
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler>(
		u"minicraft.util.AdvancementElement$AdvancementTrigger$PlacedTileTrigger$PlacedTileTriggerConditionHandler"_s, nullptr, nullptr);
	Class::add<AdvancementElement::AdvancementTrigger::PlacedTileTrigger::PlacedTileTriggerConditionHandler::PlacedTileTriggerConditions,
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementTriggerConditions>(
		u"minicraft.util.AdvancementElement$AdvancementTrigger$PlacedTileTrigger$PlacedTileTriggerConditionHandler$PlacedTileTriggerConditions"_s,
		nullptr, nullptr);
	Class::add<AdvancementElement::AdvancementTrigger::PlacedTileTrigger::PlacedTileTriggerConditionHandler::PlacedTileCriterionConditions,
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions>(
		u"minicraft.util.AdvancementElement$AdvancementTrigger$PlacedTileTrigger$PlacedTileTriggerConditionHandler$PlacedTileCriterionConditions"_s,
		nullptr, nullptr);
	Class::add<AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger, AdvancementElement::AdvancementTrigger>(
		u"minicraft.util.AdvancementElement$AdvancementTrigger$ItemUsedOnTileTrigger"_s, nullptr, nullptr);
	Class::add<AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler,
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler>(
		u"minicraft.util.AdvancementElement$AdvancementTrigger$ItemUsedOnTileTrigger$ItemUsedOnTileTriggerConditionHandler"_s, nullptr,
		nullptr);
	Class::add<AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
				   ItemUsedOnTileTriggerConditions,
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementTriggerConditions>(
		u"minicraft.util.AdvancementElement$AdvancementTrigger$ItemUsedOnTileTrigger$ItemUsedOnTileTriggerConditionHandler$ItemUsedOnTileTriggerConditions"_s,
		nullptr, nullptr);
	Class::add<AdvancementElement::AdvancementTrigger::ItemUsedOnTileTrigger::ItemUsedOnTileTriggerConditionHandler::
				   ItemUsedOnTileCriterionConditions,
		AdvancementElement::AdvancementTrigger::AdvancementTriggerConditionHandler::AdvancementCriterionConditions>(
		u"minicraft.util.AdvancementElement$AdvancementTrigger$ItemUsedOnTileTrigger$ItemUsedOnTileTriggerConditionHandler$ItemUsedOnTileCriterionConditions"_s,
		nullptr, nullptr);
	Class::add<BookData, void>(u"minicraft.util.BookData"_s, nullptr, nullptr);
	Class::add<Logging, void>(u"minicraft.util.Logging"_s, nullptr, nullptr);
	Class::add<MyUtils, void>(u"minicraft.util.MyUtils"_s, nullptr, nullptr);
	Class::add<Quest, AdvancementElement>(u"minicraft.util.Quest"_s, nullptr, nullptr);
	Class::add<Quest::QuestSeries, AdvancementElement>(u"minicraft.util.Quest$QuestSeries"_s, nullptr, nullptr);
	Class::add<Simplex, void>(u"minicraft.util.Simplex"_s, nullptr, nullptr);
	Class::add<TutorialElement, AdvancementElement>(u"minicraft.util.TutorialElement"_s, nullptr, nullptr);
	Class::add<Vector2, void>(u"minicraft.util.Vector2"_s, nullptr, nullptr);
}

} // namespace minicraft

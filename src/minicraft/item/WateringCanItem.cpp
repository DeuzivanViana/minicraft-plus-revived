#include "minicraft/item/WateringCanItem.h"

#include "minicraft/core/Renderer.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/entity/particle/Particle.h"
#include "minicraft/entity/particle/WaterParticle.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/DirtTile.h"
#include "minicraft/level/tile/FlowerTile.h"
#include "minicraft/level/tile/GrassTile.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/level/tile/WaterTile.h"
#include "minicraft/level/tile/farming/CropTile.h"

namespace minicraft {

SpriteLinker::LinkedSprite* WateringCanItem::sprite = nullptr;
SpriteLinker::LinkedSprite* WateringCanItem::spriteFilled = nullptr;
SpriteLinker::LinkedSprite* WateringCanItem::particleSprite = nullptr;
Array<SpriteLinker::LinkedSprite*> WateringCanItem::spriteSplash;

void WateringCanItem::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Renderer::initClass();
	SpriteLinker::SpriteType::initClass();

	sprite = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"watering_can"_s);
	spriteFilled = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"watering_can_filled"_s);
	particleSprite = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"glint"_s);
	spriteSplash = Array<SpriteLinker::LinkedSprite*> {new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"splash_0"_s),
		new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"splash_1"_s),
		new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"splash_2"_s),
		new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"splash_3"_s)};
}

ArrayList<Item*>* WateringCanItem::getAllInstances() {
	ArrayList<Item*>* items = new ArrayList<Item*>();
	items->add(new WateringCanItem(u"Watering Can"_s));
	return items;
}

WateringCanItem::WateringCanItem(String name) : Item(name, sprite) {}

bool WateringCanItem::interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) {
	if (instanceOf<WaterTile>(tile)) {
		content = CAPACITY;
		updateSprite();
		return true;
	} else if (content > 0) {
		content--;
		updateSprite();
		renderingTick++;
		Random* random = new Random();
		if (renderingTick >= 8) {
			for (int i = 0; i < 4; i++) {
				SpriteLinker::LinkedSprite* splash = spriteSplash[random->nextInt(spriteSplash.length)];
				// 2-pixel deviation for centering particle sprites.
				int destX = player->x - 2 + 12 * attackDir->getX() + random->nextInt(9) - 4;
				int destY = player->y - 2 + 12 * attackDir->getY() + random->nextInt(9) - 4;
				int x = player->x - 2 + 4 * attackDir->getX() + random->nextInt(5) - 2;
				int y = player->y - 2 + 4 * attackDir->getY() + random->nextInt(5) - 2;
				level->add(new WaterParticle(x, y, 80 + random->nextInt(61) - 30, splash, destX, destY));
			}
			renderingTick = 0;
		}
		if (instanceOf<CropTile>(tile)) {
			int fertilization = cast<CropTile>(tile)->getFertilization(level->getData(xt, yt));
			if (fertilization < 150) { // Maximum of 5 levels watering can can fertilize.
				cast<CropTile>(tile)->fertilize(level, xt, yt, 1);
			}
			if (random->nextInt(5) == 0) {
				double x = (double)xt * 16 + 8 + (random->nextGaussian() * 0.5) * 8;
				double y = (double)yt * 16 + 8 + (random->nextGaussian() * 0.5) * 8;
				level->add(new Particle(toInt(x), toInt(y), 120 + random->nextInt(21) - 40, particleSprite));
			}
		} else if (instanceOf<DirtTile>(tile) || instanceOf<GrassTile>(tile)) {
			if (instanceOf<GrassTile>(tile)) {
				if (random->nextInt(15) == 0) {
					double x = (double)xt * 16 + 8 + (random->nextGaussian() * 0.5) * 8;
					double y = (double)yt * 16 + 8 + (random->nextGaussian() * 0.5) * 8;
					level->add(new Particle(toInt(x), toInt(y), 120 + random->nextInt(21) - 40, particleSprite));
				}
				if (random->nextInt(60) == 0) { // Small chance for growing flowers
					level->setTile(xt, yt, Tiles::get((int16_t)2), random->nextInt(FlowerTile::FlowerVariant::values().length));
				}
			}

			for (Point* p : level->getAreaTilePositions(xt, yt, 1)) {
				Tile* t = level->getTile(p->x, p->y);
				if (instanceOf<DirtTile>(tile)) {
					if (instanceOf<GrassTile>(t)) { // Grass tile exists.
						if (random->nextInt(5) == 0) {
							double x = (double)xt * 16 + 8 + (random->nextGaussian() * 0.5) * 8;
							double y = (double)yt * 16 + 8 + (random->nextGaussian() * 0.5) * 8;
							level->add(new Particle(toInt(x), toInt(y), 120 + random->nextInt(21) - 40, particleSprite));
						}
						if (random->nextInt(10) == 0) {
							level->setTile(xt, yt, Tiles::get(u"grass"_s));
						} // Grass extends.
						break; // Operation finished.
					}
				} else {                           // tile instanceof GrassTile
					if (instanceOf<DirtTile>(t)) { // Dirt tile exists.
						if (random->nextInt(5) == 0) {
							double x = (double)xt * 16 + 8 + (random->nextGaussian() * 0.5) * 8;
							double y = (double)yt * 16 + 8 + (random->nextGaussian() * 0.5) * 8;
							level->add(new Particle(toInt(x), toInt(y), 120 + random->nextInt(21) - 40, particleSprite));
						}
						if (random->nextInt(15) == 0) {
							level->setTile(p->x, p->y, Tiles::get(u"grass"_s));
						} // Grass extends.
						break; // Operation finished.
					}
				}
			}
		}

		return true;
	}

	return false;
}

void WateringCanItem::updateSprite() {
	Item::sprite = content > 0 ? spriteFilled : sprite;
}

String WateringCanItem::getData() {
	return Item::getData() + u"_"_s + content;
}

Item* WateringCanItem::copy() {
	return new WateringCanItem(getName());
}

} // namespace minicraft

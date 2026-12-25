#include "minicraft/gfx/SpriteLinker.h"

#include "minicraft/core/Renderer.h"
#include "minicraft/gfx/MinicraftImage.h"
#include "minicraft/gfx/Sprite.h"
#include "minicraft/util/Logging.h"

namespace minicraft {

SpriteLinker::SpriteLinker() {
	entitySheets = new HashMap<String, MinicraftImage*>();
	guiSheets = new HashMap<String, MinicraftImage*>();
	itemSheets = new HashMap<String, MinicraftImage*>();
	tileSheets = new HashMap<String, MinicraftImage*>();
	linkedSheets = new ArrayList<SpriteLinker::LinkedSprite*>();
}

void SpriteLinker::resetSprites() {
	entitySheets->clear();
	guiSheets->clear();
	itemSheets->clear();
	tileSheets->clear();
}

void SpriteLinker::setSprite(SpriteLinker::SpriteType* t, String key, MinicraftImage* spriteSheet) {
	switch (t->ordinal()) {
		case SpriteLinker::SpriteType::ORD_Entity:
			entitySheets->put(key, spriteSheet);
			break;
		case SpriteLinker::SpriteType::ORD_Gui:
			guiSheets->put(key, spriteSheet);
			break;
		case SpriteLinker::SpriteType::ORD_Item:
			itemSheets->put(key, spriteSheet);
			break;
		case SpriteLinker::SpriteType::ORD_Tile:
			tileSheets->put(key, spriteSheet);
			break;
	}
}

MinicraftImage* SpriteLinker::getSheet(SpriteLinker::SpriteType* t, String key) {
	switch (t->ordinal()) {
		case SpriteLinker::SpriteType::ORD_Entity:
			return entitySheets->get(key);
		case SpriteLinker::SpriteType::ORD_Gui:
			return guiSheets->get(key);
		case SpriteLinker::SpriteType::ORD_Item:
			return itemSheets->get(key);
		case SpriteLinker::SpriteType::ORD_Tile:
			return tileSheets->get(key);
	}

	return nullptr;
}

ArrayList<String>* SpriteLinker::getSheetKeys(SpriteLinker::SpriteType* t) {
	HashMap<String, MinicraftImage*>* sheets = nullptr;
	switch (t->ordinal()) {
		case SpriteLinker::SpriteType::ORD_Entity:
			sheets = entitySheets;
			break;
		case SpriteLinker::SpriteType::ORD_Gui:
			sheets = guiSheets;
			break;
		case SpriteLinker::SpriteType::ORD_Item:
			sheets = itemSheets;
			break;
		default:
			sheets = tileSheets;
			break;
	}
	return new ArrayList<String>(sheets->keySet());
}

void SpriteLinker::clearSkins() {
	for (String k : *(new ArrayList<String>(entitySheets->keySet()))) {
		if (k.startsWith(u"skin."_s)) {
			entitySheets->remove(k);
		}
	}
}

void SpriteLinker::setSkin(String key, MinicraftImage* spriteSheet) {
	setSprite(SpriteLinker::SpriteType::Entity, key, spriteSheet);
}

SpriteLinker::LinkedSprite* SpriteLinker::missingTexture(SpriteLinker::SpriteType* type) {
	switch (type->ordinal()) {
		case SpriteLinker::SpriteType::ORD_Entity:
			return new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, u"missing_entity"_s);
		case SpriteLinker::SpriteType::ORD_Item:
			return new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Item, u"missing_item"_s);
		case SpriteLinker::SpriteType::ORD_Tile:
			return new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Tile, u"missing_tile"_s);
		default:
			return nullptr;
	}
}

MinicraftImage* SpriteLinker::missingSheet(SpriteLinker::SpriteType* type) {
	switch (type->ordinal()) {
		// The sheets should be found.
		case SpriteLinker::SpriteType::ORD_Entity:
			return entitySheets->get(u"missing_entity"_s);
		case SpriteLinker::SpriteType::ORD_Item:
			return itemSheets->get(u"missing_item"_s);
		case SpriteLinker::SpriteType::ORD_Tile:
			return tileSheets->get(u"missing_tile"_s);
		default:
			return nullptr;
	}
}

void SpriteLinker::updateLinkedSheets() {
	Logging::SPRITE->debug(box(u"Updating all LinkedSprite."_s));
	linkedSheets->forEach(lambda<Consumer<SpriteLinker::LinkedSprite*>>([=, this](SpriteLinker::LinkedSprite* s) { s->reload(); }));
}

void SpriteLinker::removeMods() {
	for (HashMap<String, MinicraftImage*>* sheets : {entitySheets, itemSheets, tileSheets}) {
		for (String key : *new ArrayList<String>(sheets->keySet())) {
			if (key.contains(u"/"_s)) {
				sheets->remove(key);
			}
		}
	}
	auto* kept = new ArrayList<SpriteLinker::LinkedSprite*>();
	for (SpriteLinker::LinkedSprite* sprite : *linkedSheets) {
		if (!sprite->isFromMod()) {
			kept->add(sprite);
		}
	}
	linkedSheets = kept;
}

void SpriteLinker::linkSpriteSheet(SpriteLinker::LinkedSprite* sheet, SpriteLinker::SpriteType* type) {
	// Because of the private access.
	switch (type->ordinal()) {
		case SpriteLinker::SpriteType::ORD_Entity:
			sheet->linkedMap = Renderer::spriteLinker->entitySheets;
			break;
		case SpriteLinker::SpriteType::ORD_Gui:
			sheet->linkedMap = Renderer::spriteLinker->guiSheets;
			break;
		case SpriteLinker::SpriteType::ORD_Item:
			sheet->linkedMap = Renderer::spriteLinker->itemSheets;
			break;
		case SpriteLinker::SpriteType::ORD_Tile:
			sheet->linkedMap = Renderer::spriteLinker->tileSheets;
			break;
	}
}

SpriteLinker::SpriteType* SpriteLinker::SpriteType::Item = nullptr;
SpriteLinker::SpriteType* SpriteLinker::SpriteType::Gui = nullptr;
SpriteLinker::SpriteType* SpriteLinker::SpriteType::Tile = nullptr;
SpriteLinker::SpriteType* SpriteLinker::SpriteType::Entity = nullptr;

Array<SpriteLinker::SpriteType*> SpriteLinker::SpriteType::values() {
	return {Item, Gui, Tile, Entity};
}

SpriteLinker::SpriteType* SpriteLinker::SpriteType::valueOf(String name) {
	return enumValueOf(values(), name);
}

void SpriteLinker::SpriteType::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	Item = new SpriteLinker::SpriteType(u"Item"_s, 0);
	Gui = new SpriteLinker::SpriteType(u"Gui"_s, 1);
	Tile = new SpriteLinker::SpriteType(u"Tile"_s, 2);
	Entity = new SpriteLinker::SpriteType(u"Entity"_s, 3);
}

SpriteLinker::SpriteType::SpriteType(String enumName, int enumOrdinal) : Enum(enumName, enumOrdinal) {}

SpriteLinker::LinkedSprite::LinkedSprite(SpriteLinker::SpriteType* t, String key) {
	this->key = key;
	this->spriteType = t;
	Renderer::spriteLinker->linkSpriteSheet(this, t);
	Renderer::spriteLinker->linkedSheets->add(this);
}

MinicraftImage* SpriteLinker::LinkedSprite::getSheet() {
	return linkedMap->get(key);
}

SpriteLinker::LinkedSprite* SpriteLinker::LinkedSprite::setSpriteSize(int w, int h) {
	this->w = w;
	this->h = h;
	reloaded = false; // Reload this.
	return this;
}

SpriteLinker::LinkedSprite* SpriteLinker::LinkedSprite::setSpritePos(int x, int y) {
	this->x = x;
	this->y = y;
	reloaded = false; // Reload this.
	return this;
}

SpriteLinker::LinkedSprite* SpriteLinker::LinkedSprite::setSpriteDim(int x, int y, int w, int h) {
	setSpriteSize(w, h);
	setSpritePos(x, y);
	reloaded = false; // Reload this.
	return this;
}

SpriteLinker::LinkedSprite* SpriteLinker::LinkedSprite::setColor(int color) {
	this->color = color;
	reloaded = false; // Reload this.
	return this;
}

SpriteLinker::LinkedSprite* SpriteLinker::LinkedSprite::setMirror(int mirror) {
	this->mirror = mirror;
	reloaded = false; // Reload this.
	return this;
}

SpriteLinker::LinkedSprite* SpriteLinker::LinkedSprite::setFlip(int flip) {
	this->flip = flip;
	reloaded = false;
	return this;
}

Sprite* SpriteLinker::LinkedSprite::getSprite() {
	if (!reloaded) { // Reload if it requires to be reloaded.
		reloadSprite();
	}

	return sprite;
}

void SpriteLinker::LinkedSprite::reload() {
	reloaded = false;
}

void SpriteLinker::LinkedSprite::reloadSprite() {
	MinicraftImage* sheet = linkedMap->get(key);
	if (sheet != nullptr) {
		if (w <= 0) {
			w = sheet->width / 8;
		} // Set the size as the maximum size of the sheet.
		if (h <= 0) {
			h = sheet->height / 8;
		} // Set the size as the maximum size of the sheet.

		bool flipX = (0x01 & flip) > 0;
		bool flipY = (0x02 & flip) > 0;

		Array<Array<Sprite::Px*>> pixels = newArray<Array<Sprite::Px*>>(h, w);
		for (int r = 0; r < h; r++) {
			for (int c = 0; c < w; c++) {
				// The offsets are there to determine the pixel that will be there: the one in order, or on the opposite side.
				int xOffset = flipX ? w - 1 - c : c;
				int yOffset = flipY ? h - 1 - r : r;
				pixels[r][c] = new Sprite::Px(x + xOffset, y + yOffset, mirror, sheet);
			}
		}

		sprite = new Sprite(pixels);
		sprite->color = color;
	} else {
		Logging::SPRITE->warn(u"SpriteSheet with resource ID not found: {}"_s, Array<Object*> {box(key)});
		sprite = missingTexture(spriteType)->getSprite();
	}

	reloaded = true;
}

void SpriteLinker::LinkedSprite::destroy() {
	Renderer::spriteLinker->linkedSheets->removeElement(this); // Unlink this instance.
	destoryed = true;
}

bool SpriteLinker::LinkedSprite::isDestroyed() {
	return destoryed;
}

} // namespace minicraft

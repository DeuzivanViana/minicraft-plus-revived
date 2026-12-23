#include "minicraft/item/Item.h"

#include "minicraft/core/io/Localization.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"

namespace minicraft {

Item::Item(String name) {
	sprite = SpriteLinker::missingTexture(SpriteLinker::SpriteType::Item);
	this->name = name;
}

Item::Item(String name, SpriteLinker::LinkedSprite* sprite) {
	this->name = name;
	this->sprite = sprite;
}

void Item::renderHUD(Screen* screen, int x, int y, int fontColor) {
	String dispName = getDisplayName();
	screen->render(x, y, sprite);
	Font::drawBackground(dispName, screen, x + 8, y, fontColor);
}

bool Item::interactOn(Tile* tile, Level* level, int xt, int yt, Player* player, Direction* attackDir) {
	return false;
}

bool Item::isDepleted() {
	return false;
}

bool Item::canAttack() {
	return false;
}

bool Item::equals(Item* item) {
	return item != nullptr && Class::of(item)->equals(Class::of(this)) && item->name.equals(name);
}

int Item::hashCode() {
	return name.hashCode();
}

String Item::toString() {
	return name + u"-Item"_s;
}

String Item::getData() {
	return name;
}

String Item::getDescription() {
	return getName();
}

String Item::getName() {
	return name;
}

String Item::getDisplayName() {
	return u" "_s + Localization::getLocalized(getName(), Array<Object*>());
}

bool Item::interactsWithWorld() {
	return true;
}

} // namespace minicraft

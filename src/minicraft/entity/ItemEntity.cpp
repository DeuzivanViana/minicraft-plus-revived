#include "minicraft/entity/ItemEntity.h"

#include "minicraft/entity/Entity.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/multiplayer/Host.h"

namespace minicraft {

ItemEntity::ItemEntity(Item* item, int x, int y) : Entity(2, 2) {
	this->item = item->copy();
	this->x = x;
	this->y = y;
	xx = x;
	yy = y;

	zz = 2;
	// Random direction for each acceleration
	xa = random->nextGaussian() * 0.3;
	ya = random->nextGaussian() * 0.2;
	za = random->nextFloat() * 0.7 + 1;

	lifeTime = 60 * 10 + random->nextInt(70); // Sets the lifetime of the item. min = 600 ticks, max = 669 ticks.
											  // The idea was to have it last 10-11 seconds, I think.
}

ItemEntity::ItemEntity(Item* item, int x, int y, double zz, int lifetime, int time, double xa, double ya, double za)
	: ItemEntity(item, x, y) {
	this->lifeTime = lifetime;
	this->time = time;
	this->zz = zz;
	this->xa = xa;
	this->ya = ya;
	this->za = za;
}

String ItemEntity::getData() {
	return String::join(
		u":"_s, Array<String> {item->getData(), zz + u""_s, lifeTime + u""_s, time + u""_s, xa + u""_s, ya + u""_s, za + u""_s});
}

void ItemEntity::tick() {
	time++;
	if (time >= lifeTime) { // If the time is larger or equal to lifeTime then...
		remove();           // Remove from the world
		return;             // Skip the rest of the code
	}
	// Moves each coordinate by the its acceleration
	xx += xa;
	yy += ya;
	zz += za;
	if (zz < 0) { // If z pos is smaller than 0 (which probably marks hitting the ground)
		zz = 0;   // Set it to zero
		// Multiply the accelerations by an amount:
		za *= -0.5;
		xa *= 0.6;
		ya *= 0.6;
	}
	za -= 0.15; // Decrease z acceleration by 0.15

	// Storage of x and y positions before move
	int ox = x;
	int oy = y;

	// Integer conversion of the double x and y postions (which have already been updated):
	int nx = toInt(xx);
	int ny = toInt(yy);

	// The difference between the double->int new positions, and the inherited x and y positions:
	int expectedx = nx - x; // Expected movement distance
	int expectedy = ny - y;

	/// THIS is where x and y are changed.
	move(expectedx, expectedy); // Move the ItemEntity.

	// Finds the difference between the inherited before and after positions
	int gotx = x - ox;
	int goty = y - oy;

	// Basically, this accounts for any error in the whole double-to-int position conversion thing:
	xx += gotx - expectedx;
	yy += goty - expectedy;
}

bool ItemEntity::isSolid() {
	return false; // Mobs cannot block this
}

void ItemEntity::render(Screen* screen) {
	/* This first part is for the blinking effect */
	if (time >= lifeTime - 6 * 20) {
		if (time / 6 % 2 == 0) {
			return;
		}
	}

	screen->render(x - 4, y - 4, item->sprite->getSprite(), 0, false, Color::get(0, 31)); // Item shadow
	screen->render(x - 4, y - 4 - toInt(zz), item->sprite);                               // Item
}

void ItemEntity::touchedBy(Entity* entity) {
	if (!(instanceOf<Player>(entity)) || Host::isInMenu(cast<Player>(entity))) {
		return;
	} // For the time being, we only care when a player touches an item.

	if (time > 30) {     // Conditional prevents this from being collected immediately.
		if (!pickedUp) { // Don't register if we are online and a player touches it; the client will register that.
			pickedUp = true;
			cast<Player>(entity)->pickupItem(this);
			pickedUp = isRemoved();
		}
	}
}

List<String>* ItemEntity::getDataPrints() {
	List<String>* prints = Entity::getDataPrints();
	prints->add(0, item->toString());
	return prints;
}

} // namespace minicraft

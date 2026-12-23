#include "minicraft/entity/Entity.h"

#include "minicraft/core/Action.h"
#include "minicraft/core/Updater.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/ItemEntity.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Rectangle.h"
#include "minicraft/item/Item.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/network/Network.h"
#include "minicraft/util/Logging.h"

namespace minicraft {

Entity::Entity(int xr, int yr) {
	random = new Random();
	pushDir = Direction::NONE;
	// Add color to this later, in color update
	this->xr = xr;
	this->yr = yr;

	level = nullptr;
	removed = true;
	col = 0;

	eid = -1;
}

bool Entity::isRemoved() {
	return removed;
	/* || level == null*/
}

Level* Entity::getLevel() {
	return level;
}

Rectangle* Entity::getBounds() {
	return new Rectangle(x, y, xr * 2, yr * 2, Rectangle::CENTER_DIMS);
}

bool Entity::isTouching(Rectangle* area) {
	return area->intersects(getBounds());
}

bool Entity::isSolid() {
	return true;
}

bool Entity::blocks(Entity* e) {
	return isSolid() && e->isSolid();
}

bool Entity::canSwim() {
	return false;
}

void Entity::tryPush(Player* player) {
	if (pushTime == 0) {
		pushDir = player->dir;                         // Set pushDir to the player's dir.
		pushTime = multiPushTime = getPushTimeDelay(); // Set pushTime to 10.
	}
}

int Entity::getPushTimeDelay() {
	return 10;
}

bool Entity::canWool() {
	return false;
}

bool Entity::canBurn() {
	return true;
}

bool Entity::canBeAffectedByLava() {
	return true;
}

int Entity::getLightRadius() {
	return 0;
}

void Entity::touchedBy(Entity* entity) {}

bool Entity::interact(Player* player, Item* item, Direction* attackDir) {
	return false;
}

bool Entity::move(int xd, int yd) {
	// TODO Validate existence of `Updater.saving` here, may potentially cause issue
	if (Updater::saving || (xd == 0 && yd == 0)) {
		return true;
	} // Pretend that it kept moving

	bool stopped = true; // Used to check if the entity has BEEN stopped, COMPLETELY; below checks for a lack of collision.
	// Either xd or yd must be non-zero, so at least either one of them is invoked.

	if (xd != 0 && moveX(xd)) {
		stopped = false;
	} // Becomes false if horizontal movement was successful.
	if (yd != 0 && moveY(yd)) {
		stopped = false;
	} // Becomes false if vertical movement was successful.
	if (!stopped) {
		int xt = x >> 4; // The x tile coordinate that the entity is standing on.
		int yt = y >> 4; // The y tile coordinate that the entity is standing on.
		level->getTile(xt, yt)->steppedOn(level, xt, yt,
			this); // Calls the steppedOn() method in a tile's class. (used for tiles like sand (footprints) or lava (burning))
	}
	return !stopped;
}

bool Entity::moveX(int d) {
	//boolean interact = true;//!Game.isValidClient() || this instanceof ClientTickable;

	// Taking the axis of movement (towards) as the front axis, and the horizontal axis with another axis.
	// Signs taking front axis' directions, i.e. the x-axis.
	// Horizontal directions taking the number line directions, i.e. the y-axis.
	int sgn = toInt(Math::signum((float)d)); // -1 for LEFT; +1 for RIGHT
	int hitBoxLeft = y - yr;
	int hitBoxRight = y + yr;
	int hitBoxFront = x + xr * sgn;
	int maxFront = Level::calculateMaxFrontClosestTile(sgn, d, hitBoxLeft, hitBoxRight, hitBoxFront,
		lambda<BiPredicate<Integer, Integer>>([=, this](Integer front, Integer horTile) -> bool {
			return level->getTile(front, horTile)->mayPass(level, front, horTile, this);
		}));                       // Maximum position can be reached with front hit box
	if (maxFront == hitBoxFront) { // Bumping into the facing tile
		int hitBoxRightTile = hitBoxRight >> 4;
		int frontTile = (hitBoxFront + sgn) >> 4;
		for (int horTile = hitBoxLeft >> 4; horTile <= hitBoxRightTile; horTile++) {
			level->getTile(frontTile, horTile)->bumpedInto(level, frontTile, horTile, this);
		}
		return false; // No movement can be made.
	}
	return moveByEntityHitBoxChecks(sgn, hitBoxFront, maxFront, lambda<IntSupplier>([=, this]() -> int { return x + sgn; }),
		lambda<IntSupplier>([=, this]() -> int { return y; }), lambda<Action>([=, this]() { x += sgn; }), hitBoxLeft, hitBoxRight,
		lambda<BiConsumer<Integer, Integer>>(
			[=, this](Integer front, Integer horTile) { level->getTile(front, horTile)->bumpedInto(level, front, horTile, this); }),
		lambda<BiConsumer<Integer, Integer>>(
			[=, this](Integer front, Integer horTile) { level->getTile(front, horTile)->steppedOn(level, front, horTile, this); }));
}

bool Entity::moveY(int d) {
	//boolean interact = true;//!Game.isValidClient() || this instanceof ClientTickable;

	// Taking the axis of movement (towards) as the front axis, and the horizontal axis with another axis.
	// Signs taking front axis' directions, i.e. the y-axis.
	// Horizontal directions taking the number line directions, i.e. the x-axis.
	int sgn = toInt(Math::signum((float)d)); // -1 for UP; +1 for DOWN
	int hitBoxLeft = x - xr;
	int hitBoxRight = x + xr;
	int hitBoxFront = y + yr * sgn;
	int maxFront = Level::calculateMaxFrontClosestTile(sgn, d, hitBoxLeft, hitBoxRight, hitBoxFront,
		lambda<BiPredicate<Integer, Integer>>([=, this](Integer front, Integer horTile) -> bool {
			return level->getTile(horTile, front)->mayPass(level, horTile, front, this);
		}));                       // Maximum position can be reached with front hit box
	if (maxFront == hitBoxFront) { // Bumping into the facing tile
		int hitBoxRightTile = hitBoxRight >> 4;
		int frontTile = (hitBoxFront + sgn) >> 4;
		for (int horTile = hitBoxLeft >> 4; horTile <= hitBoxRightTile; horTile++) {
			level->getTile(horTile, frontTile)->bumpedInto(level, horTile, frontTile, this);
		}
		return false; // No movement can be made.
	}
	return moveByEntityHitBoxChecks(sgn, hitBoxFront, maxFront, lambda<IntSupplier>([=, this]() -> int { return x; }),
		lambda<IntSupplier>([=, this]() -> int { return y + sgn; }), lambda<Action>([=, this]() { y += sgn; }), hitBoxLeft, hitBoxRight,
		lambda<BiConsumer<Integer, Integer>>(
			[=, this](Integer front, Integer horTile) { level->getTile(horTile, front)->bumpedInto(level, horTile, front, this); }),
		lambda<BiConsumer<Integer, Integer>>(
			[=, this](Integer front, Integer horTile) { level->getTile(horTile, front)->steppedOn(level, horTile, front, this); }));
}

bool Entity::moveByEntityHitBoxChecks(int sgn, int hitBoxFront, int maxFront, IntSupplier* xMove, IntSupplier* yMove, Action* incrementMove,
	int hitBoxLeft, int hitBoxRight, BiConsumer<Integer, Integer>* bumpingHandler, BiConsumer<Integer, Integer>* steppingHandler) {
	bool successful = false;

	// These lists are named as if the entity has already moved-- it hasn't, though.
	HashSet<Entity*>* wasInside = new HashSet<Entity*>(
		level->getEntitiesInRect(getBounds())); // Gets all the entities that are inside this entity (aka: colliding) before moving.
	int frontTile = hitBoxFront << 4;           // The original tile the front boundary hit box staying on
	bool handleSteppedOn = false;               // Used together with frontTile
	for (int front = hitBoxFront; sgn < 0 ? front > maxFront : front < maxFront; front += sgn) {
		int newFrontTile = (front + sgn) >> 4;
		if (newFrontTile != frontTile) { // New tile touched
			int hitBoxRightTile = hitBoxRight >> 4;
			for (int horTile = hitBoxLeft >> 4; horTile <= hitBoxRightTile; horTile++) {
				bumpingHandler->accept(Integer(newFrontTile), Integer(horTile));
			}
			frontTile = newFrontTile;
			handleSteppedOn = true;
		}
		bool blocked = false; // If the entity prevents this one from movement, no movement.
		for (Entity* e :
			*level->getEntitiesInRect(new Rectangle(xMove->getAsInt(), yMove->getAsInt(), xr * 2, yr * 2, Rectangle::CENTER_DIMS))) {
			if (!wasInside->contains(e)) { // Skips entities that were touched.
				if (e != this) {
					if (!blocked) {
						blocked = e->blocks(this);
					}
					if (instanceOf<Player>(e)) {
						touchedBy(e);
					} else {
						e->touchedBy(this);
					}
				}
				wasInside->add(e); // Add entity into list.
			}
		}
		if (blocked) {
			break;
		}
		incrementMove->act();  // Movement successful
		if (handleSteppedOn) { // When the movement to a new tile successes
			int hitBoxRightTile = hitBoxRight >> 4;
			for (int horTile = hitBoxLeft >> 4; horTile <= hitBoxRightTile; horTile++) {
				steppingHandler->accept(Integer(frontTile),
					Integer(
						horTile)); // Calls the steppedOn() method in a tile's class. (used for tiles like sand (footprints) or lava (burning))
			}
		}
		successful = true;
	}

	return successful;
}

void Entity::handleDespawn() {}

void Entity::die() {
	remove();
}

void Entity::remove() {
	if (removed && !(instanceOf<ItemEntity>(this))) {
		// Apparently this happens fairly often with item entities.
		Logging::ENTITY->debug(box(u"Note: remove() called on removed entity: "_s + this));
	}

	removed = true;

	if (level == nullptr) {
		Logging::ENTITY->debug(box(u"Note: remove() called on entity with no level reference: "_s + Class::of(this)));
	} else {
		level->remove(this);
	}
}

void Entity::remove(Level* level) {
	if (level != this->level) {
		Logging::ENTITY->debug(
			box(u"Tried to remove entity "_s + this + u" from level it is not in: "_s + level + u"; in level "_s + this->level));
	} else {
		removed = true; // Should already be set.
		this->level = nullptr;
	}
}

void Entity::setLevel(Level* level, int x, int y) {
	if (level == nullptr) {
		Logging::ENTITY->debug(box(u"Tried to set level of entity "_s + this + u" to a null level; Should use remove(level)"_s));
		return;
	}

	this->level = level;
	removed = false;
	this->x = x;
	this->y = y;

	if (eid < 0) {
		eid = Network::generateUniqueEntityId();
	}
}

bool Entity::isWithin(int tileRadius, Entity* other) {
	if (level == nullptr || other->getLevel() == nullptr) {
		return false;
	}
	if (level->depth != other->getLevel()->depth) {
		return false;
	} // Obviously, if they are on different levels, they can't be next to each other.

	double distance =
		Math::abs(Math::hypot(x - other->x, y - other->y)); // Calculate the distance between the two entities, in entity coordinates.

	return Math::round(distance) >> 4 <= tileRadius; // Compare the distance (converted to tile units) with the specified radius.
}

Player* Entity::getClosestPlayer() {
	return getClosestPlayer(true);
}

Player* Entity::getClosestPlayer(bool returnSelf) {
	if (instanceOf<Player>(this) && returnSelf) {
		return cast<Player>(this);
	}

	if (level == nullptr) {
		return nullptr;
	}

	return level->getClosestPlayer(x, y);
}

String Entity::toString() {
	return Class::of(this)->getSimpleName() + getDataPrints();
}

List<String>* Entity::getDataPrints() {
	List<String>* prints = new ArrayList<String>();
	prints->add(u"eid="_s + eid);
	return prints;
}

bool Entity::equals(Object* other) {
	return instanceOf<Entity>(other) && hashCode() == other->hashCode();
}

int Entity::hashCode() {
	return eid;
}

} // namespace minicraft

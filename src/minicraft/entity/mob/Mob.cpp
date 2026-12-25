#include "minicraft/entity/mob/Mob.h"

#include "minicraft/core/Game.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/furniture/Tnt.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/entity/particle/BurnParticle.h"
#include "minicraft/entity/particle/TextParticle.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/PotionType.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/mod/ModRules.h"

namespace minicraft {

Mob::Mob(Array<Array<SpriteLinker::LinkedSprite*>> sprites, int health) : Entity(4, 3) {
	dir = Direction::DOWN;
	this->sprites = sprites;
	this->health = this->maxHealth = health;
	walkTime = 1;
	speed = 1;
}

void Mob::tick() {
	tickTime++; // Increment our tick counter

	if (isRemoved()) {
		return;
	}
	noActionTime++;

	if (level != nullptr && level->getTile(x >> 4, y >> 4) == Tiles::get(u"lava"_s)) {
		// If we are trying to swim in lava
		hurt(Tiles::get(u"lava"_s), x, y, 4);
	} // Inflict 4 damage to ourselves, sourced from the lava Tile, with the direction as the opposite of ours.

	if (canBurn()) {
		if (this->burningDuration > 0) {
			if (level->getTile(x >> 4, y >> 4) == Tiles::get(u"water"_s)) {
				this->burningDuration = 0;
			}
			if (this->burningDuration % 10 == 0) {
				level->add(new BurnParticle(x - 8 + (random->nextInt(8) - 4), y - 8 + (random->nextInt(8) - 4)));
			}
			this->burningDuration--;
			if (instanceOf<Player>(this)) {
				if (this->burningDuration % 70 == 0 && !cast<Player>(this)->potioneffects->containsKey(PotionType::Lava)) {
					hurt(this, 1, Direction::NONE);
				} //burning damage
			} else {
				if (this->burningDuration % 70 == 0) {
					hurt(this, 2, Direction::NONE);
				} //burning damage
			}
		}
	}

	if (health <= 0) {
		die();
	} // Die if no health
	if (hurtTime > 0) {
		hurtTime--;
	} // If a timer preventing damage temporarily is set, decrement it's value

	/// The code below checks the direction of the knockback, moves the Mob accordingly, and brings the knockback closer to 0.
	int xd = 0;
	int yd = 0;
	if (xKnockback != 0) {
		xd = toInt(Math::ceil(xKnockback / 2));
		xKnockback -= divide(xKnockback, Math::abs(xKnockback));
	}
	if (yKnockback != 0) {
		yd = toInt(Math::ceil(yKnockback / 2));
		yKnockback -= divide(yKnockback, Math::abs(yKnockback));
	}

	move(xd, yd, false);
}

bool Mob::move(int xd, int yd) {
	return move(xd, yd, true);
}

bool Mob::move(int xd, int yd, bool changeDir) {
	// Knockback shouldn't change mob direction
	if (level == nullptr) {
		return false;
	} // Stopped b/c there's no level to move in!

	int oldxt = x >> 4;
	int oldyt = y >> 4;

	// These should return true b/c the mob is still technically moving; these are just to make it move *slower*.
	if (tickTime % 2 == 0 && (isSwimming() || (!(instanceOf<Player>(this)) && isWooling()))) {
		return true;
	}
	if (modulo(tickTime, walkTime) == 0 && walkTime > 1) {
		return true;
	}

	bool moved = true;

	if (hurtTime == 0
		|| instanceOf<Player>(
			this)) { // If a mobAi has been hurt recently and hasn't yet cooled down, it won't perform the movement (by not calling super)
		if (xd != 0 || yd != 0) {
			if (changeDir) {
				dir = Direction::getDirection(xd, yd);
			} // Set the mob's direction; NEVER set it to NONE
			walkDist++;
		}

		// This part makes it so you can't move in a direction that you are currently being knocked back from.
		if (xKnockback != 0) {
			xd = Math::copySign((float)xd, (float)xKnockback) * -1 != xd ? xd : 0;
		} // If xKnockback and xd have different signs, do nothing, otherwise, set xd to 0.
		if (yKnockback != 0) {
			yd = Math::copySign((float)yd, (float)yKnockback) * -1 != yd ? yd : 0;
		} // Same as above.

		moved = Entity::move(xd, yd); // Call the move method from Entity
	}

	return moved;
}

int Mob::getDespawnDistance() {
	return 1280;
}

int Mob::getNoDespawnDistance() {
	return 640;
}

bool Mob::removeWhenFarAway(double distance) {
	return true;
}

Array<SpriteLinker::LinkedSprite*> Mob::compileSpriteList(
	int sheetX, int sheetY, int width, int height, int mirror, int number, String key) {
	Array<SpriteLinker::LinkedSprite*> sprites = newArray<SpriteLinker::LinkedSprite*>(number);
	for (int i = 0; i < sprites.length; i++) {
		sprites[i] = (new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Entity, key))
						 ->setSpriteDim(sheetX + width * i, sheetY, width, height)
						 ->setMirror(mirror)
						 ->setFlip(mirror);
	}

	return sprites;
}

Array<Array<SpriteLinker::LinkedSprite*>> Mob::compileMobSpriteAnimations(int sheetX, int sheetY, String key, int size) {
	Array<Array<SpriteLinker::LinkedSprite*>> sprites = newArray<Array<SpriteLinker::LinkedSprite*>>(4, 2);
	// dir numbers: 0=down, 1=up, 2=left, 3=right.
	/// On the spritesheet, most mobs have 4 sprites there, first facing down, then up, then right 1, then right 2. The first two get flipped to animate them, but the last two get flipped to change direction.

	// Contents: down 1, up 1, right 1, right 2
	Array<SpriteLinker::LinkedSprite*> set1 = compileSpriteList(sheetX, sheetY, size, size, 0, 4, key);

	// Contents: down 2, up 2, left 1, left 2
	Array<SpriteLinker::LinkedSprite*> set2 = compileSpriteList(sheetX, sheetY, size, size, 1, 4, key);

	// Down
	sprites[0][0] = set1[0];
	sprites[0][1] = set2[0];

	// Up
	sprites[1][0] = set1[1];
	sprites[1][1] = set2[1];

	// Left
	sprites[2][0] = set2[2];
	sprites[2][1] = set2[3];

	// Right
	sprites[3][0] = set1[2];
	sprites[3][1] = set1[3];

	return sprites;
}

bool Mob::isWooling() {
	// supposed to walk at half speed on wool
	if (level == nullptr) {
		return false;
	}
	Tile* tile = level->getTile(x >> 4, y >> 4);
	return tile == Tiles::get(u"white wool"_s);
}

bool Mob::isLight() {
	if (level == nullptr) {
		return false;
	}
	return level->isLight(x >> 4, y >> 4);
}

bool Mob::isSwimming() {
	if (level == nullptr) {
		return false;
	}
	Tile* tile = level->getTile(x >> 4, y >> 4);                            // Get the tile the mob is standing on (at x/16, y/16)
	return tile == Tiles::get(u"water"_s) || tile == Tiles::get(u"lava"_s); // Check if the tile is liquid, and return true if so
}

void Mob::hurt(Tile* tile, int x, int y, int damage) {
	// Hurt the mob, when the source of damage is a tile
	Direction* attackDir = Direction::getDirection(
		dir->getDir()
		^ 1); // Set attackDir to our own direction, inverted. XORing it with 1 flips the rightmost bit in the variable, this effectively adds one when even, and subtracts one when odd.
	if (!(tile == Tiles::get(u"lava"_s) && instanceOf<Player>(this) && cast<Player>(this)->potioneffects->containsKey(PotionType::Lava))) {
		doHurt(damage, tile->mayPass(level, x, y, this) ? Direction::NONE : attackDir);
	} // Call the method that actually performs damage, and set it to no particular direction
}

void Mob::hurt(Mob* mob, int damage) {
	hurt(mob, damage, getAttackDir(mob, this));
}

void Mob::hurt(Mob* mob, int damage, Direction* attackDir) {
	// Hurt the mob, when the source is another mob
	attacker = mob;
	if (instanceOf<Player>(mob) && Game::isMode(u"minicraft.settings.mode.creative"_s) && mob != this) {
		doHurt(health, attackDir);
	} else {
		// Kill the mob instantly
		if (instanceOf<Player>(mob) && mob != this) {
			damage = ModRules::scale(damage, ModRules::get().damageByPlayers);
		}
		doHurt(damage, attackDir);
	} // Call the method that actually performs damage, and use our provided attackDir
	attacker = nullptr;
}

void Mob::burn(int sec) {
	this->burningDuration = sec * 60;
}

void Mob::onExploded(Tnt* tnt, int dmg) {
	doHurt(dmg, getAttackDir(tnt, this));
}

void Mob::doHurt(int damage, Direction* attackDir) {
	if (isRemoved() || hurtTime > 0) {
		return;
	} // If the mob has been hurt recently and hasn't cooled down, don't continue

	health -= damage; // Actually change the health

	// Add the knockback in the correct direction
	xKnockback = attackDir->getX() * 6;
	yKnockback = attackDir->getY() * 6;
	hurtTime = 10; // Set a delay before we can be hurt again
}

void Mob::heal(int heal) {
	// Restore health on the mob
	if (hurtTime > 0) {
		return;
	} // If the mob has been hurt recently and hasn't cooled down, don't continue

	level->add(new TextParticle(u""_s + heal, x, y,
		Color::GREEN)); // Add a text particle in our level at our position, that is green and displays the amount healed
	health += heal;     // Actually add the amount to heal to our current health
	if (health > (Player::baseHealth + Player::extraHealth)) {
		health = (Player::baseHealth + Player::extraHealth);
	} // If our health has exceeded our maximum, lower it back down to said maximum
}

Direction* Mob::getAttackDir(Entity* attacker, Entity* hurt) {
	return Direction::getDirection(hurt->x - attacker->x, hurt->y - attacker->y);
}

int Mob::calculateEntityDamage(Entity* attacker, int damage) {
	return damage;
}

} // namespace minicraft

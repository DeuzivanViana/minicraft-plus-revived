#include "minicraft/entity/mob/ObsidianKnight.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/World.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Arrow.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/FireSpark.h"
#include "minicraft/entity/furniture/KnightStatue.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/level/Level.h"
#include "minicraft/screen/AchievementsDisplay.h"

namespace minicraft {

Array<Array<Array<SpriteLinker::LinkedSprite*>>> ObsidianKnight::armored;
Array<Array<Array<SpriteLinker::LinkedSprite*>>> ObsidianKnight::broken;
ObsidianKnight* ObsidianKnight::entity = nullptr;
bool ObsidianKnight::beaten = false;
bool ObsidianKnight::active = false;
Array<ObsidianKnight::AttackPhase*> ObsidianKnight::ATTACK_PHASES;

void ObsidianKnight::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Renderer::initClass();
	SpriteLinker::SpriteType::initClass();
	ObsidianKnight::AttackPhase::initClass();

	armored = Array<Array<Array<SpriteLinker::LinkedSprite*>>> {Mob::compileMobSpriteAnimations(0, 0, u"obsidian_knight_armored"_s),
		Mob::compileMobSpriteAnimations(0, 2, u"obsidian_knight_armored"_s),
		Mob::compileMobSpriteAnimations(0, 4, u"obsidian_knight_armored"_s),
		Mob::compileMobSpriteAnimations(0, 6, u"obsidian_knight_armored"_s)};
	broken = Array<Array<Array<SpriteLinker::LinkedSprite*>>> {Mob::compileMobSpriteAnimations(0, 0, u"obsidian_knight_broken"_s),
		Mob::compileMobSpriteAnimations(0, 2, u"obsidian_knight_broken"_s),
		Mob::compileMobSpriteAnimations(0, 4, u"obsidian_knight_broken"_s),
		Mob::compileMobSpriteAnimations(0, 6, u"obsidian_knight_broken"_s)};
	ATTACK_PHASES = ObsidianKnight::AttackPhase::values();
}

ObsidianKnight::ObsidianKnight(int health) : EnemyMob(1, armored, MaxHealth, false, 16 * 8, -1, 10, 50) {
	attackPhase = ObsidianKnight::AttackPhase::Attacking;

	Updater::notifyAll(
		Localization::getLocalized(u"minicraft.notification.obsidian_knight_awoken"_s, Array<Object*>())); // On spawn tell player.

	active = true;
	speed = 1;
	walkTime = 3;
	this->health = health;
	entity = this;

	Game::levels[World::lvlIdx(-4)]->regenerateBossRoom();
}

void ObsidianKnight::tick() {
	EnemyMob::tick();
	Player* player = getClosestPlayer();
	if (player == nullptr || player->isRemoved()) {
		active = false;
		KnightStatue* ks = new KnightStatue(health);
		level->add(ks, x, y, false);
		this->remove();
		return;
	}

	// Achieve phase 2
	if (health <= 2500 && phase == 0) { // Assume that phase would not turn back to phase 1
		phase = 1;
		lvlSprites = broken; // Refreshing phased sprites
	}

	if (Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		return;
	} // Should not attack if player is in creative

	if (attackPhaseCooldown == 0) {
		ObsidianKnight::AttackPhase* newPhase = nullptr;
		do {
			newPhase = ATTACK_PHASES[random->nextInt(ATTACK_PHASES.length)];
		} while (newPhase == attackPhase);
		attackPhase = newPhase;
		attackPhaseCooldown = 500;
	} else {
		attackPhaseCooldown--;
	}

	if (attackPhase == ObsidianKnight::AttackPhase::Attacking) {
		if (attackDelay > 0) {
			xmov = ymov = 0;
			int dir = (attackDelay - 35) / 4 % 4; // The direction of attack.
			dir = (dir * 2 % 4) + (dir / 2);      // Direction attack changes
			if (attackDelay < 35) {
				dir = 0;
			} // Direction is reset, if attackDelay is less than 45; prepping for attack.

			this->dir = Direction::getDirection(dir);
			attackDelay--;
			if (attackDelay == 0) {
				if (health < maxHealth / 2) {
					attackLevel = 1;
				} // If at 1000 health (50%) or lower, attackLevel = 1
				if (health < maxHealth / 10) {
					attackLevel = 2;
				} // If at 200 health (10%) or lower, attackLevel = 2
				attackTime = 120; // attackTime set to 120 (2 seconds, at default 60 ticks/sec)
			}

			return; // Skips the rest of the code (attackDelay must have been > 0)
		}

		// Send out sparks
		if (attackTime > 0) {
			xmov = ymov = 0;
			attackTime--;
			int attackDir = 0; // The degree of attack. {0, 45, 90, 135, 180, -45, -90, -135}
			double atan2 = Math::toDegrees(Math::atan2(player->y - y, player->x - x));
			if (atan2 > 157.5 || atan2 < -157.5) {
				attackDir = 270;
			} else if (atan2 > 112.5) {
				attackDir = 135;
			} else if (atan2 > 67.5) {
				attackDir = 90;
			} else if (atan2 > 22.5) {
				attackDir = 45;
			} else if (atan2 < -112.5) {
				attackDir = -135;
			} else if (atan2 < -67.5) {
				attackDir = -90;
			} else if (atan2 < -22.5) {
				attackDir = -45;
			} else {
				attackDir = 0;
			}
			double speed = 1 + attackLevel * 0.2
						   + attackTime / 10.0 * 0.01; // speed is dependent on the attackType. (higher attackType, faster speeds)
			// The range of attack is 90 degrees. With little random factor.
			int phi = attackDir - 36 + (attackTime % 5) * 18 + random->nextInt(7) - 3;
			level->add(new FireSpark(this, Math::cos(Math::toRadians(phi)) * speed,
				Math::sin(Math::toRadians(phi)) * speed)); // Adds a spark entity with the cosine and sine of dir times speed.
			return;                                        // Skips the rest of the code (attackTime was > 0; ie we're attacking.)
		}

		if (player != nullptr && randomWalkTime == 0) { // If there is a player around, and the walking is not random
			int xd = player->x - x;                     // The horizontal distance between the player and the Obsidian Knight.
			int yd = player->y - y;                     // The vertical distance between the player and the Obsidian Knight.
			if (xd * xd + yd * yd < 16 * 16 * 2 * 2) {
				/// Move away from the player if less than 2 blocks away

				this->xmov = 0; // Velocity
				this->ymov = 0;

				// These four statements basically just find which direction is away from the player:
				if (xd < 0) {
					this->xmov = +1;
				}
				if (xd > 0) {
					this->xmov = -1;
				}
				if (yd < 0) {
					this->ymov = +1;
				}
				if (yd > 0) {
					this->ymov = -1;
				}
			} else if (xd * xd + yd * yd > 16 * 16 * 15 * 15) { // 15 squares away
				/// Drags the Obsidian Knight to the player, maintaining relative position.
				double hypot = Math::sqrt(xd * xd + yd * yd);
				int newxd = toInt(xd * Math::sqrt(16 * 16 * 15 * 15) / hypot);
				int newyd = toInt(yd * Math::sqrt(16 * 16 * 15 * 15) / hypot);
				x = player->x - newxd;
				y = player->y - newyd;
			}

			xd = player->x - x; // Recalculate these two
			yd = player->y - y;
			// If a random number, 0-3, equals 0, and the player is less than 50 blocks away, and attackDelay and attackTime equal 0...
			if (random->nextInt(4) == 0 && xd * xd + yd * yd < 50 * 50 && attackDelay == 0 && attackTime == 0) {
				attackDelay = 60 * 2; // ...then set attackDelay to 120 (2 seconds at default 60 ticks/sec)
			}
		}
		// AttackPhase.Walking is handled by Mob.java like normal mob.
	} else if (phase
			   == 1) { // AttackPhase.Dashing is handled here only in second phase. Otherwise, it is handled as same as AttackPhase.Walking.
		if (attackPhase == ObsidianKnight::AttackPhase::Dashing) {
			if (dashCooldown < 1) {
				dashTime = 40;
				dashCooldown = 250;
			} else {
				dashCooldown--;
			}
			if (dashTime == 0) {
				this->speed = 1;
				dashCooldown--; // We want cooldown
			}

			if (dashTime > 0) {
				dashTime--;
				this->speed = 2;
				level->add(new FireSpark(this, 0, 0)); // Fiery trail
			}
		}
	}
}

void ObsidianKnight::doHurt(int damage, Direction* attackDir) {
	EnemyMob::doHurt(damage, attackDir);
	if (attackDelay == 0 && attackTime == 0) {
		attackDelay = 60 * 2;
	}
}

void ObsidianKnight::render(Screen* screen) {
	EnemyMob::render(screen);

	int textcol = Color::get(1, 0, 204, 0);
	int textcol2 = Color::get(1, 0, 51, 0);
	int percent = divide(health, maxHealth / 100);
	String h = percent + u"%"_s;

	if (percent < 1) {
		h = u"1%"_s;
	}

	if (percent < 16) {
		textcol = Color::get(1, 204, 0, 0);
		textcol2 = Color::get(1, 51, 0, 0);
	} else if (percent < 51) {
		textcol = Color::get(1, 204, 204, 9);
		textcol2 = Color::get(1, 51, 51, 0);
	}
	int textwidth = Font::textWidth(h);
	Font::draw(h, screen, (x - textwidth / 2) + 1, y - 17, textcol2);
	Font::draw(h, screen, x - textwidth / 2, y - 18, textcol);
}

void ObsidianKnight::touchedBy(Entity* entity) {
	if (instanceOf<Player>(entity)) {
		// If the entity is the Player, then deal them 2 damage points.
		cast<Player>(entity)->hurt(this, 2);
		if (attackPhase == ObsidianKnight::AttackPhase::Dashing) {
			dashTime = Math::max(dashTime - 10, 0);
		}
	}
}

void ObsidianKnight::die() {
	Array<Player*> players = level->getPlayers();
	if (players.length > 0) { // If the player is still here
		for (Player* p : players) {
			p->addScore(300000); // Give the player 300K points.
			dropItem(15, 25, Array<Item*> {Items::get(u"shard"_s)});
			dropItem(1, 1, Array<Item*> {Items::get(u"Obsidian Heart"_s)}); // Drop it's precious item.
		}
	}

	Sound::play(u"bossdeath"_s);

	//Analytics.AirWizardDeath.ping();
	Updater::notifyAll(Localization::getLocalized(u"minicraft.notification.obsidian_knight_defeated"_s, Array<Object*>()));

	// If this is the first time we beat the obsidian knight.
	if (!beaten) {
		AchievementsDisplay::setAchievement(u"minicraft.achievement.obsidianknight"_s, true);

		//Analytics.FirstAirWizardDeath.ping();
	}

	beaten = true;
	active = false;
	entity = nullptr;

	EnemyMob::die(); // Calls the die() method in EnemyMob.java
}

int ObsidianKnight::calculateEntityDamage(Entity* attacker, int damage) {
	if (instanceOf<Arrow>(attacker) && phase == 0) {
		attacker->remove();
		return 0;
	}

	return EnemyMob::calculateEntityDamage(attacker, damage);
}

ObsidianKnight::AttackPhase* ObsidianKnight::AttackPhase::Attacking = nullptr;
ObsidianKnight::AttackPhase* ObsidianKnight::AttackPhase::Dashing = nullptr;
ObsidianKnight::AttackPhase* ObsidianKnight::AttackPhase::Walking = nullptr;

Array<ObsidianKnight::AttackPhase*> ObsidianKnight::AttackPhase::values() {
	return {Attacking, Dashing, Walking};
}

ObsidianKnight::AttackPhase* ObsidianKnight::AttackPhase::valueOf(String name) {
	return enumValueOf(values(), name);
}

void ObsidianKnight::AttackPhase::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	Attacking = new ObsidianKnight::AttackPhase(u"Attacking"_s, 0);
	Dashing = new ObsidianKnight::AttackPhase(u"Dashing"_s, 1);
	Walking = new ObsidianKnight::AttackPhase(u"Walking"_s, 2);
}

ObsidianKnight::AttackPhase::AttackPhase(String enumName, int enumOrdinal) : Enum(enumName, enumOrdinal) {}

} // namespace minicraft

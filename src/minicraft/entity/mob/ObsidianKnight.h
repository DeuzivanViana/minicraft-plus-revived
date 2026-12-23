#pragma once

#include "minicraft/entity/mob/EnemyMob.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Entity;
class Screen;

class ObsidianKnight : public EnemyMob {
public:
	class AttackPhase;

private:
	static Array<Array<Array<SpriteLinker::LinkedSprite*>>> armored;
	static Array<Array<Array<SpriteLinker::LinkedSprite*>>> broken;

public:
	static ObsidianKnight* entity;
	static constexpr int MaxHealth = 5000;
	static bool beaten; // If the boss was beaten
	static bool active; // If the boss is active

private:
	int phase = 0;               // The phase of the boss. {0, 1}
	int attackPhaseCooldown = 0; // Cooldown between attacks
	ObsidianKnight::AttackPhase* attackPhase = nullptr;

public:
	class AttackPhase : public Enum {
	public:
		/** The ordinals of the constants, to be used in switch statements. */
		enum Ordinal {
			ORD_Attacking,
			ORD_Dashing,
			ORD_Walking,
		};

		static AttackPhase* Attacking;
		static AttackPhase* Dashing;
		static AttackPhase* Walking;

		static Array<AttackPhase*> values();
		static AttackPhase* valueOf(String name);

		AttackPhase(String enumName, int enumOrdinal);

		/** Runs the static initializers of this class once. */
		static void initClass();
	};

private:
	static Array<ObsidianKnight::AttackPhase*> ATTACK_PHASES;
	int dashTime = 0;
	int dashCooldown = 1000;
	int attackDelay = 0;
	int attackTime = 0;
	int attackLevel = 0; // Attack level is set to 0, as the default.

public:
	/**
	 * Constructor for the ObsidianKnight.
	 */
	explicit ObsidianKnight(int health);
	void tick() override;
	void doHurt(int damage, Direction* attackDir) override;
	void render(Screen* screen) override;
	void touchedBy(Entity* entity) override;

	/**
	 * What happens when the obsidian knight dies
	 */
	void die() override;
	int calculateEntityDamage(Entity* attacker, int damage) override;
	using MobAi::die;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft

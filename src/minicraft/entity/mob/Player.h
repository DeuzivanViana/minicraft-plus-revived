#pragma once

#include "minicraft/entity/ClientTickable.h"
#include "minicraft/entity/ItemHolder.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/Inventory.h"
#include "runtime/Runtime.h"

namespace minicraft {

class ArmorItem;
class Direction;
class Entity;
class InputHandler;
class Item;
class ItemEntity;
class Level;
class Point;
class PotionType;
class Rectangle;
class Screen;
class Tnt;

class Player : public Mob, public ItemHolder, public ClientTickable {
public:
	class CustomInventory;

protected:
	InputHandler* input = nullptr;

private:
	static constexpr int playerHurtTime = 30;

public:
	static constexpr int INTERACT_DIST = 12;

private:
	static constexpr int ATTACK_DIST = 20;
	static constexpr int mtm = 300; // Time given to increase multiplier before it goes back to 1.

public:
	static constexpr int MAX_MULTIPLIER = 50; // Maximum score multiplier.
	double moveSpeed = 1;                     // The number of coordinate squares to move; each tile is 16x16.

private:
	int score = 0;                    // The player's score
	int multipliertime = Player::mtm; // Time left on the current multiplier.
	int multiplier = 1;               // Score multiplier

public:
	// These 2 ints are ints saved from the first spawn - this way the spawn pos is always saved.
	int spawnx = 0; // These are stored as tile coordinates, not entity coordinates.

	// These 2 ints are ints saved from the first spawn - this way the spawn pos is always saved.
	int spawny = 0; // These are stored as tile coordinates, not entity coordinates.

	// The maximum stats that the player can have.
	static constexpr int maxStat = 10;
	static constexpr int maxHealth = 30;
	static constexpr int maxStamina = Player::maxStat;
	static constexpr int maxHunger = Player::maxStat;
	static int extraHealth;
	static int baseHealth;
	static constexpr int maxArmor = 100;
	static Array<Array<SpriteLinker::LinkedSprite*>> sprites;
	static Array<Array<SpriteLinker::LinkedSprite*>> carrySprites;

private:
	Inventory* inventory = nullptr;

public:
	Item* activeItem = nullptr;
	Item* attackItem = nullptr; // attackItem is useful again b/c of the power glove.

private:
	Item* prevItem = nullptr; // Holds the item held before using the POW glove.

public:
	int attackTime = 0;
	Direction* attackDir = nullptr;

private:
	int onStairDelay = 0; // The delay before changing levels.
	int onFallDelay = 0;  // The delay before falling b/c we're on an InfiniteFallTile

public:
	int hunger = 0;  // The current stats
	int stamina = 0; // The current stats
	int armor = 0;   // The current stats
	int armorDamageBuffer = 0;
	ArmorItem* curArmor = nullptr; // The color/type of armor to be displayed.

private:
	int staminaRecharge = 0;                      // The ticks before charging a bolt of the player's stamina
	static constexpr int maxStaminaRecharge = 10; // Cutoff value for staminaRecharge

public:
	int staminaRechargeDelay = 0; // The recharge delay ticks when the player uses up their stamina.

private:
	int hungerRest = 0;                        // What is left of a tick of hunger after the rule of a mod, in percent
	int hungerStamCnt = 0;                     // Tiers of hunger penalties before losing a burger.
	int stamHungerTicks = 0;                   // Tiers of hunger penalties before losing a burger.
	static constexpr int maxHungerTicks = 400; // The cutoff value for stamHungerTicks
	static Array<int> maxHungerStams;          // TungerStamCnt required to lose a burger.
	static Array<int> hungerTickCount;         // Ticks before decrementing stamHungerTicks.
	static Array<int> hungerStepCount;         // Steps before decrementing stamHungerTicks.
	static Array<int> minStarveHealth;         // Min hearts required for hunger to hurt you.
	static constexpr int maxRideStaminaTick = 180;
	int stepCount = 0; // Used to penalize hunger for movement.
	int rideStaminaTick = 0;
	int hungerChargeDelay = 0; // The delay between each time the hunger bar increases your health
	int hungerStarveDelay = 0; // The delay between each time the hunger bar decreases your health

public:
	HashMap<PotionType*, Integer>* potioneffects = nullptr; // The potion effects currently applied to the player
	bool showpotioneffects = false;                         // Whether to display the current potion effects on screen
	bool simpPotionEffects = false;
	bool renderGUI = false;
	int questExpanding = 0; // Lets the display keeps expanded.

private:
	int cooldowninfo = 0; // Prevents you from toggling the info pane on and off super fast.
	int regentick = 0;    // Counts time between each time the regen potion effect heals you.

public:
	int shirtColor = 0; // Player shirt color.
	bool isFishing = false;
	int maxFishingTicks = 120;
	int fishingTicks = 0;
	int fishingLevel = 0;

private:
	Entity* ride = nullptr;
	SpriteLinker::LinkedSprite* hudSheet = nullptr;

public:
	// Note: the player's health & max health are inherited from Mob.java
	Player(Player* previousInstance, InputHandler* input);
	int getMultiplier();
	void resetMultiplier();
	void addMultiplier(int value);
	void tickMultiplier();
	int getScore();
	void setScore(int score);
	void addScore(int points);

	/**
	 * Adds a new potion effect to the player.
	 * @param type Type of potion.
	 * @param duration How long the effect lasts.
	 */
	void addPotionEffect(PotionType* type, int duration);

	/**
	 * Adds a potion effect to the player.
	 * @param type Type of effect.
	 */
	void addPotionEffect(PotionType* type);

	/**
	 * Returns all the potion effects currently affecting the player.
	 * @return all potion effects on the player.
	 */
	HashMap<PotionType*, Integer>* getPotionEffects();
	void tick() override;

	/**
	 * Removes an held item and places it back into the inventory.
	 * Looks complicated to so it can handle the powerglove.
	 */
	void resolveHeldItem();

	/** Gets off, if the player rides something. */
	void stopRiding() {
		if (ride != nullptr) {
			stopRiding(ride);
		}
	}

private:
	void stopRiding(Entity* ride);
	bool isTileForLand(Level* level, int x, int y);
	Point* findNearestLand();
	Point* findAlternativeLandingPoint();

protected:
	/**
	 * This method is called when we press the attack button.
	 */
	void attack();

private:
	Rectangle* getInteractionBox(int range);
	Point* getInteractionTile();
	void goFishing();
	bool use();

	/**
	 * called by other use method; this serves as a buffer in case there is no entity in front of the player.
	 */
	bool use(Rectangle* area);
	bool canRide();
	Entity* getRide();

	/**
	 * same, but for interaction.
	 */
	bool interact(Rectangle* area);

	/**
	 * same, but for attacking.
	 */
	bool hurt(Rectangle* area);

	/**
	 * Calculates how much damage the player will do.
	 * @param e Entity being attacked.
	 * @return How much damage the player does.
	 */
	int getAttackDamage(Entity* e);

public:
	/**
	 * Updates the sprite to render on demand.
	 */
	void updateSprites();
	void render(Screen* screen) override;

	/** What happens when the player interacts with a itemEntity */
	void pickupItem(ItemEntity* itemEntity);

	// The player can swim.
	bool canSwim() override;

	// Can walk on wool tiles..? quickly..?
	bool canWool() override;

	/**
	 * Finds a starting position for the player.
	 * @param level Level which the player wants to start in.
	 * @param spawnSeed Spawn seed.
	 */
	void findStartPos(Level* level, int64_t spawnSeed);

	/**
	 * Finds the starting position for the player in a level.
	 * @param level The level.
	 */
	void findStartPos(Level* level);
	void findStartPos(Level* level, bool setSpawn);

	/**
	 * Finds a location where the player can respawn in a given level.
	 * @param level The level.
	 */
	/** Takes everything that another player carries and wears. */
	void takeItems(Player* other);
	void respawn(Level* level);

	/**
	 * Uses an amount of stamina to do an action.
	 * @param cost How much stamina the action requires.
	 * @return true if the player had enough stamina, false if not.
	 */
	bool payStamina(int cost);

	/**
	 * Gets the player's light radius underground
	 */
	int getLightRadius() override;

	/**
	 * What happens when the player dies
	 */
	void die() override;
	void onExploded(Tnt* tnt, int dmg) override;

	/**
	 * Hurt the player.
	 * @param damage How much damage to do to player.
	 * @param attackDir What direction to attack.
	 */
	void hurt(int damage, Direction* attackDir);
	void doHurt(int damage, Direction* attackDir) override;

private:
	/**
	 * Hurt the player directly. Don't use the armor as a shield.
	 * @param damage Amount of damage to do to player
	 * @param attackDir The direction of attack.
	 */
	void directHurt(int damage, Direction* attackDir);

public:
	void remove() override;
	Inventory* getInventory() override;
	String getDebugHunger();

	/**
	 * Trying to add a stack of item(s) to the top of player inventory.
	 * If there is/are no more item(s) can be added to the inventory, drop the item(s) near the player.
	 */
	void tryAddToInvOrDrop(Item* item);
	using Entity::interact;
	using Entity::remove;
	using Mob::hurt;

	/** Runs the static initializers of this class once. */
	static void initClass();

	class CustomInventory : public Inventory {
		Player* outer;

	public:
		CustomInventory(Player* outer);

	private:
		void triggerTrigger();

	public:
		void clearInv() override;
		Item* remove(int idx) override;
		Item* add(Item* item) override;
		void removeItems(Item* given, int count) override;
		void updateInv(String items) override;
		using Inventory::add;
	};
};

} // namespace minicraft

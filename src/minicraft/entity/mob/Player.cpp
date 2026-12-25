#include "minicraft/entity/mob/Player.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/World.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/Arrow.h"
#include "minicraft/entity/Direction.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/ItemEntity.h"
#include "minicraft/entity/PlayerRideable.h"
#include "minicraft/entity/furniture/Bed.h"
#include "minicraft/entity/furniture/DeathChest.h"
#include "minicraft/entity/furniture/Furniture.h"
#include "minicraft/entity/furniture/Tnt.h"
#include "minicraft/entity/mob/Mob.h"
#include "minicraft/entity/particle/Particle.h"
#include "minicraft/entity/particle/TextParticle.h"
#include "minicraft/entity/vehicle/Boat.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/gfx/Font.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/Rectangle.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/Sprite.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/item/ArmorItem.h"
#include "minicraft/item/FishingData.h"
#include "minicraft/item/FishingRodItem.h"
#include "minicraft/item/FurnitureItem.h"
#include "minicraft/item/Inventory.h"
#include "minicraft/item/Item.h"
#include "minicraft/item/Items.h"
#include "minicraft/item/PotionItem.h"
#include "minicraft/item/PotionType.h"
#include "minicraft/item/PowerGloveItem.h"
#include "minicraft/item/Recipe.h"
#include "minicraft/item/Recipes.h"
#include "minicraft/item/StackableItem.h"
#include "minicraft/item/TileItem.h"
#include "minicraft/item/ToolItem.h"
#include "minicraft/item/ToolType.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/LavaTile.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/level/tile/WaterTile.h"
#include "minicraft/mod/ModRules.h"
#include "minicraft/mod/script/ModScripts.h"
#include "minicraft/multiplayer/Host.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/screen/AchievementsDisplay.h"
#include "minicraft/screen/CraftingDisplay.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/InfoDisplay.h"
#include "minicraft/screen/LoadingDisplay.h"
#include "minicraft/screen/PauseDisplay.h"
#include "minicraft/screen/PlayerInvDisplay.h"
#include "minicraft/screen/SkinDisplay.h"
#include "minicraft/screen/WorldSelectDisplay.h"
#include "minicraft/util/AdvancementElement.h"
#include "minicraft/util/Logging.h"
#include "minicraft/util/Vector2.h"

namespace minicraft {

int Player::extraHealth = 0;
int Player::baseHealth = 10;
Array<Array<SpriteLinker::LinkedSprite*>> Player::sprites;
Array<Array<SpriteLinker::LinkedSprite*>> Player::carrySprites;
Array<int> Player::maxHungerStams;
Array<int> Player::hungerTickCount;
Array<int> Player::hungerStepCount;
Array<int> Player::minStarveHealth;

void Player::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	maxHungerStams = Array<int> {10, 7, 5};
	hungerTickCount = Array<int> {120, 30, 10};
	hungerStepCount = Array<int> {8, 3, 1};
	minStarveHealth = Array<int> {5, 3, 0};
}

Player::Player(Player* previousInstance, InputHandler* input) : Mob(nullptr, baseHealth) {
	shirtColor = Color::get(1, 51, 51, 0);
	fishingTicks = maxFishingTicks;

	x = 24;
	y = 24;
	this->input = input;
	// Since this implementation will be deleted by Better Creative Mode Inventory might not implemented correctly
	inventory = new CustomInventory(this);
	// Registering all triggers to InventoryChanged.

	potioneffects = new HashMap<PotionType*, Integer>();
	showpotioneffects = true;
	simpPotionEffects = false;
	renderGUI = true;

	cooldowninfo = 0;
	regentick = 0;
	questExpanding = 0;

	attackDir = dir;
	armor = 0;
	curArmor = nullptr;
	armorDamageBuffer = 0;
	stamina = maxStamina;
	hunger = maxHunger;

	hungerStamCnt = maxHungerStams[Settings::getIdx(u"diff"_s)];
	stamHungerTicks = maxHungerTicks;

	if (previousInstance != nullptr) {
		spawnx = previousInstance->spawnx;
		spawny = previousInstance->spawny;
	}

	hudSheet = new SpriteLinker::LinkedSprite(SpriteLinker::SpriteType::Gui, u"hud"_s);

	updateSprites();
}

int Player::getMultiplier() {
	return Game::isMode(u"minicraft.settings.mode.score"_s) ? multiplier : 1;
}

void Player::resetMultiplier() {
	multiplier = 1;
	multipliertime = mtm;
}

void Player::addMultiplier(int value) {
	if (!Game::isMode(u"minicraft.settings.mode.score"_s)) {
		return;
	}
	multiplier = Math::min(MAX_MULTIPLIER, multiplier + value);
	multipliertime = Math::max(multipliertime, mtm - 5);
}

void Player::tickMultiplier() {
	if ((!Updater::paused) && multiplier > 1) {
		if (multipliertime != 0) {
			multipliertime--;
		}
		if (multipliertime <= 0) {
			resetMultiplier();
		}
	}
}

int Player::getScore() {
	return score;
}

void Player::setScore(int score) {
	this->score = score;
}

void Player::addScore(int points) {
	score += points * getMultiplier();
}

void Player::addPotionEffect(PotionType* type, int duration) {
	potioneffects->put(type, Integer(duration));
}

void Player::addPotionEffect(PotionType* type) {
	addPotionEffect(type, type->duration);
}

HashMap<PotionType*, Integer>* Player::getPotionEffects() {
	return potioneffects;
}

void Player::tick() {
	if (level == nullptr || isRemoved()) {
		return;
	}
	if (Game::getDisplay() != nullptr) {
		return;
	} // Don't tick player when menu is open
	if (input->getMappedKey(u"F3-Y"_s)->isClicked()) {
		World::scheduleLevelChange(1);
		return;
	} else if (input->getMappedKey(u"F3-H"_s)->isClicked()) {
		World::scheduleLevelChange(-1);
		return;
	}

	// Ensure chunks generated around player
	level->loadChunksAround(x >> 4, y >> 4);

	Mob::tick(); // Ticks Mob.java

	tickMultiplier();

	if ((baseHealth + extraHealth) > maxHealth) {
		extraHealth = maxHealth - 10;
		Logging::PLAYER->warn(box(u"Current Max Health is greater than Max Health, downgrading."_s));
	}

	if (potioneffects->size() > 0 && !Bed::inBed(this)) {
		for (PotionType* potionType : potioneffects->keySet()->toArray(newArray<PotionType*>(0))) {
			if (potioneffects->get(potionType) <= 1) {
				// If time is zero (going to be set to 0 in a moment)...
				PotionItem::applyPotion(this, potionType, false);
			} else {
				// Automatically removes this potion effect.

				potioneffects->put(potionType, Integer(potioneffects->get(potionType) - 1));
			} // Otherwise, replace it with one less.
		}
	}

	if (isFishing) {
		if (!Bed::inBed(this) && !isSwimming()) {
			fishingTicks--;
			if (fishingTicks <= 0) {
				goFishing();
			}
		} else {
			isFishing = false;
			fishingTicks = maxFishingTicks;
		}
	}

	if (cooldowninfo > 0) {
		cooldowninfo--;
	}
	if (questExpanding > 0) {
		questExpanding--;
	}

	if (input->inputPressed(u"potionEffects"_s) && cooldowninfo == 0) {
		cooldowninfo = 10;
		showpotioneffects = !showpotioneffects;
	}

	if (input->inputPressed(u"simpPotionEffects"_s)) {
		simpPotionEffects = !simpPotionEffects;
	}

	if (input->inputPressed(u"toggleHUD"_s)) {
		renderGUI = !renderGUI;
	}

	if (input->inputPressed(u"expandQuestDisplay"_s)) {
		questExpanding = 30;
	}

	Tile* onTile = level->getTile(x >> 4, y >> 4); // Gets the current tile the player is on.
	if (onTile == Tiles::get(u"Stairs Down"_s) || onTile == Tiles::get(u"Stairs Up"_s)) {
		if (onStairDelay <= 0) {                                                         // When the delay time has passed...
			World::scheduleLevelChange((onTile == Tiles::get(u"Stairs Up"_s)) ? 1 : -1); // Decide whether to go up or down.
			onStairDelay = 10; // Resets delay, since the level has now been changed.
			return;            // SKIPS the rest of the tick() method.
		}

		onStairDelay =
			10; // Resets the delay, if on a stairs tile, but the delay is greater than 0. In other words, this prevents you from ever activating a level change on a stair tile, UNTIL you get off the tile for 10+ ticks.
	} else if (onStairDelay > 0) {
		onStairDelay--;
	} // Decrements stairDelay if it's > 0, but not on stair tile... does the player get removed from the tile beforehand, or something?

	if (onTile == Tiles::get(u"Infinite Fall"_s) && !Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		if (onFallDelay <= 0) {
			World::scheduleLevelChange(-1);
			onFallDelay = 40;
			return;
		}
	} else if (onFallDelay > 0) {
		onFallDelay--;
	}

	if (Game::isMode(u"minicraft.settings.mode.creative"_s)) {
		// Prevent stamina/hunger decay in creative mode.
		stamina = maxStamina;
		hunger = maxHunger;
	}

	// Remember: staminaRechargeDelay is a penalty delay for when the player uses up all their stamina.
	// staminaRecharge is the rate of stamina recharge, in some sort of unknown units.
	if (stamina <= 0 && staminaRechargeDelay == 0 && staminaRecharge == 0) {
		staminaRechargeDelay = 40; // Delay before resuming adding to stamina.
	}

	if (staminaRechargeDelay > 0 && stamina < maxStamina) {
		staminaRechargeDelay--;
	}

	if (staminaRechargeDelay == 0) {
		staminaRecharge++; // Ticks since last recharge, accounting for the time potion effect.

		if (isSwimming() && !potioneffects->containsKey(PotionType::Swim) && this->ride == nullptr) {
			staminaRecharge = 0;
		} // Don't recharge stamina while swimming.
		if (instanceOf<Boat>(this->ride) && cast<Boat>(this->ride)->isMoving()) {
			staminaRecharge = 0;
		} // Don't recharge stamina while rowing the boat.

		// Recharge a bolt for each multiple of maxStaminaRecharge.
		while (staminaRecharge > maxStaminaRecharge) {
			staminaRecharge -= maxStaminaRecharge;
			if (stamina < maxStamina) {
				stamina++;
			} // Recharge one stamina bolt per "charge".
		}
	}

	int diffIdx = Settings::getIdx(u"diff"_s);

	if (hunger < 0) {
		hunger = 0;
	} // Error correction

	const int hungerTicksBefore = stamHungerTicks;
	if (stamina < maxStamina) {
		stamHungerTicks -= diffIdx; // Affect hunger if not at full stamina; this is 2 levels away from a hunger "burger".
		if (stamina == 0) {
			stamHungerTicks -= diffIdx;
		} // Double effect if no stamina at all.
	}

	// This if statement encapsulates the hunger system
	if (!Bed::inBed(this)) {
		if (hungerChargeDelay > 0) {        // If the hunger is recharging health...
			stamHungerTicks -= 2 + diffIdx; // Penalize the hunger
			if (hunger == 0) {
				stamHungerTicks -= diffIdx;
			} // Further penalty if at full hunger
		}

		if (modulo(Updater::tickCount, hungerTickCount[diffIdx]) == 0) {
			stamHungerTicks--;
		} // hunger due to time.

		if (stepCount >= hungerStepCount[diffIdx]) {
			stamHungerTicks--; // hunger due to exercise.
			stepCount = 0;     // reset.
		}

		if (ModRules::get().hunger != 100) {
			const int used = (hungerTicksBefore - stamHungerTicks) * ModRules::get().hunger + hungerRest;
			stamHungerTicks = hungerTicksBefore - used / 100;
			hungerRest = used % 100;
		}

		if (stamHungerTicks <= 0) {
			stamHungerTicks += maxHungerTicks; // Reset stamHungerTicks
			hungerStamCnt--;                   // Enter 1 level away from burger.
		}

		while (hungerStamCnt <= 0) {
			hunger--; // Reached burger level.
			hungerStamCnt += maxHungerStams[diffIdx];
		}

		/// System that heals you depending on your hunger
		if (health < (baseHealth + extraHealth) && hunger > maxHunger / 2) {
			hungerChargeDelay++;
			if (hungerChargeDelay > 20 * Math::pow(maxHunger - hunger + 2, 2)) {
				health++;
				hungerChargeDelay = 0;
			}
		} else {
			hungerChargeDelay = 0;
		}

		if (hungerStarveDelay == 0) {
			hungerStarveDelay = 120;
		}

		if (hunger == 0 && health > minStarveHealth[diffIdx]) {
			if (hungerStarveDelay > 0) {
				hungerStarveDelay--;
			}
			if (hungerStarveDelay == 0) {
				directHurt(1, Direction::NONE); // Do 1 damage to the player
			}
		}
	}

	// regen health
	if (potioneffects->containsKey(PotionType::Regen)) {
		regentick++;
		if (regentick > 60) {
			regentick = 0;
			if (health < 10) {
				health++;
			}
		}
	}

	if (Updater::savecooldown > 0 && !Updater::saving) {
		Updater::savecooldown--;
	}

	// Handle player input. Input is handled by the menu if we are in one.
	if (Game::getDisplay() == nullptr && !Bed::inBed(this)) {
		// Create the raw movement vector.
		Vector2* vec = new Vector2(0, 0);

		// Move while we are not falling.
		if (onFallDelay <= 0) {
			// controlInput.buttonPressed is used because otherwise the player will move one even if held down.
			if (input->inputDown(u"move-up"_s)) {
				vec->y--;
			}
			if (input->inputDown(u"move-down"_s)) {
				vec->y++;
			}
			if (input->inputDown(u"move-left"_s)) {
				vec->x--;
			}
			if (input->inputDown(u"move-right"_s)) {
				vec->x++;
			}
		}

		// Executes if not saving; and... essentially halves speed if out of stamina.
		if ((vec->x != 0 || vec->y != 0) && (staminaRechargeDelay % 2 == 0 || isSwimming()) && !Updater::saving) {
			Entity* ride = nullptr;
			if ((ride = getRide()) != nullptr && instanceOf<PlayerRideable>(ride)) {
				if (!cast<PlayerRideable>(ride)->rideTick(this, vec)) {
					cast<PlayerRideable>(ride)->stopRiding(this);
					this->ride = nullptr;
				}
			} else {
				double spd = moveSpeed * (potioneffects->containsKey(PotionType::Speed) ? 1.5 : 1);
				int xd = toInt(vec->x * spd);
				int yd = toInt(vec->y * spd);

				Direction* newDir = Direction::getDirection(xd, yd);
				if (newDir == Direction::NONE) {
					newDir = dir;
				}

				// Move the player
				bool moved = move(xd, yd); // THIS is where the player moves; part of Mob.java
				if (moved) {
					stepCount++;
				}
			}
		}

		if (isSwimming() && tickTime % 60 == 0 && !potioneffects->containsKey(PotionType::Swim)
			&& this->ride == nullptr) { // If drowning... :P
			if (stamina > 0) {
				payStamina(1);
			} else {
				// Take away stamina
				directHurt(1, Direction::NONE);
			} // If no stamina, take damage.
		}

		if (activeItem != nullptr && (input->inputPressed(u"drop-one"_s) || input->inputPressed(u"drop-stack"_s))) {
			Item* drop = activeItem->copy();

			if (!input->inputPressed(u"drop-stack"_s) || !(instanceOf<StackableItem>(drop)) || cast<StackableItem>(drop)->count <= 1) {
				activeItem = nullptr; // Remove it from the "inventory"
				if (isFishing) {
					isFishing = false;
					fishingTicks = maxFishingTicks;
				}
			} else {
				// Drop one from stack
				cast<StackableItem>(activeItem)->count--;
				cast<StackableItem>(drop)->count = 1;
			}

			level->dropItem(x, y, drop);
		}

		if ((activeItem == nullptr || !activeItem->used_pending) && (input->inputPressed(u"attack"_s)) && stamina != 0
			&& onFallDelay <= 0) { // This only allows attacks when such action is possible.
			if (!potioneffects->containsKey(PotionType::Energy)) {
				stamina--;
			}
			staminaRecharge = 0;

			attack();
		}

		if ((input->inputPressed(u"menu"_s) || input->inputPressed(u"craft"_s)) && activeItem != nullptr) {
			tryAddToInvOrDrop(activeItem);

			activeItem = nullptr;
			if (isFishing) {
				isFishing = false;
				fishingTicks = maxFishingTicks;
			}
		}

		if (Game::getDisplay() == nullptr) {
			if (input->inputPressed(u"craft"_s) && !use()) {
				Game::setDisplay(new CraftingDisplay(Recipes::craftRecipes, u"minicraft.displays.crafting"_s, this, true));
				return;
			} else if (
				input->inputPressed(u"menu"_s)
				&& !use()) { // !use() = no furniture in front of the player; this prevents player inventory from opening (will open furniture inventory instead)
				Game::setDisplay(new PlayerInvDisplay(this));
				return;
			} else if (input->inputPressed(u"pause"_s)) {
				Game::setDisplay(new PauseDisplay());
				return;
			} else if (input->inputDown(u"info"_s)) {
				Game::setDisplay(new InfoDisplay());
				return;
			}

			if (input->inputDown(u"quicksave"_s) && !Updater::saving) {
				Updater::saving = true;
				LoadingDisplay::setPercentage(0);
				new Save(WorldSelectDisplay::getWorldName());
			}
			//debug feature:
			if (input->inputDown(u"F3-p"_s)) { // Remove all potion effects
				for (PotionType* potionType : *potioneffects->keySet()) {
					PotionItem::applyPotion(this, potionType, false);
				}
			}

			if (input->inputPressed(u"pickup"_s) && (activeItem == nullptr || !activeItem->used_pending)) {
				if (!(instanceOf<PowerGloveItem>(
						activeItem))) {    // If you are not already holding a power glove (aka in the middle of a separate interaction)...
					prevItem = activeItem; // Then save the current item...
					if (isFishing) {
						isFishing = false;
						fishingTicks = maxFishingTicks;
					}
					activeItem = new PowerGloveItem(); // and replace it with a power glove.
				}
				attack(); // Attack (with the power glove)
				resolveHeldItem();
			}
		}

		if (attackTime > 0) {
			attackTime--;
			if (attackTime == 0) {
				attackItem = nullptr;
			} // null the attackItem once we are done attacking.
		}
	}
}

void Player::resolveHeldItem() {
	if (!(instanceOf<PowerGloveItem>(activeItem))) { // If you are now holding something other than a power glove...
		if (prevItem != nullptr) {                   // and you had a previous item that we should care about...
			tryAddToInvOrDrop(prevItem);             // Then add that previous item to your inventory so it isn't lost.
		} // If something other than a power glove is being held, but the previous item is null, then nothing happens; nothing added to inventory, and current item remains as the new one.
	} else {
		activeItem = prevItem;
	} // Otherwise, if you're holding a power glove, then the held item didn't change, so we can remove the power glove and make it what it was before.

	prevItem = nullptr; // This is no longer of use.

	if (instanceOf<PowerGloveItem>(activeItem)) {
		// If, for some odd reason, you are still holding a power glove at this point, then null it because it's useless and shouldn't remain in hand.
		activeItem = nullptr;
	}
}

void Player::stopRiding(Entity* ride) {
	if (this->ride != ride || !(instanceOf<PlayerRideable>(ride))) {
		return;
	}
	Point* p = findNearestLand();
	cast<PlayerRideable>(ride)->stopRiding(this);
	this->ride = nullptr;
	if (p != nullptr) {
		x = p->x * 16 + 8;
		y = p->y * 16 + 8;
	} else {
		p = findAlternativeLandingPoint();
		x = p->x;
		y = p->y;
	}
}

bool Player::isTileForLand(Level* level, int x, int y) {
	Tile* tile = level->getTile(x, y);
	return tile->mayPass(level, x, y, this) && !(instanceOf<WaterTile>(tile) || instanceOf<LavaTile>(tile));
}

Point* Player::findNearestLand() {
	// Tiles nearby
	int xt = x >> 4;
	int yt = y >> 4;
	if (dir->getX() != 0) { // x-axis
		// orthogonal to the direction pointing to
		if (isTileForLand(level, xt, yt - 1)) {
			return new Point(xt, yt - 1);
		}
		if (isTileForLand(level, xt, yt + 1)) {
			return new Point(xt, yt + 1);
		}
		// parallel to the direction pointing to
		if (isTileForLand(level, xt - 1, yt)) {
			return new Point(xt - 1, yt);
		}
		if (isTileForLand(level, xt + 1, yt)) {
			return new Point(xt + 1, yt);
		}
	} else { // y-axis
		// orthogonal to the direction pointing to
		if (isTileForLand(level, xt - 1, yt)) {
			return new Point(xt - 1, yt);
		}
		if (isTileForLand(level, xt + 1, yt)) {
			return new Point(xt + 1, yt);
		}
		// parallel to the direction pointing to
		if (isTileForLand(level, xt, yt - 1)) {
			return new Point(xt, yt - 1);
		}
		if (isTileForLand(level, xt, yt + 1)) {
			return new Point(xt, yt + 1);
		}
	}

	// Cross-nearby
	if (isTileForLand(level, xt - 1, yt - 1)) {
		return new Point(xt - 1, yt - 1);
	}
	if (isTileForLand(level, xt + 1, yt - 1)) {
		return new Point(xt + 1, yt - 1);
	}
	if (isTileForLand(level, xt + 1, yt + 1)) {
		return new Point(xt + 1, yt + 1);
	}
	if (isTileForLand(level, xt - 1, yt + 1)) {
		return new Point(xt - 1, yt + 1);
	}

	return nullptr;
}

Point* Player::findAlternativeLandingPoint() {
	int xt = x >> 4;
	int yt = y >> 4;
	// Right-hand-side or left-hand-side tile
	switch (dir->ordinal()) {
		case Direction::ORD_DOWN:
			xt = (x - 12) >> 4;
			if (level->getTile(xt, yt)->mayPass(level, xt, yt, this)) {
				return new Point(x - 12, y);
			}
			xt = (x + 12) >> 4;
			if (level->getTile(xt, yt)->mayPass(level, xt, yt, this)) {
				return new Point(x + 12, y);
			}
			break;
		case Direction::ORD_UP:
			xt = (x + 12) >> 4;
			if (level->getTile(xt, yt)->mayPass(level, xt, yt, this)) {
				return new Point(x + 12, y);
			}
			xt = (x - 12) >> 4;
			if (level->getTile(xt, yt)->mayPass(level, xt, yt, this)) {
				return new Point(x - 12, y);
			}
			break;
		case Direction::ORD_LEFT:
			yt = (y - 12) >> 4;
			if (level->getTile(xt, yt)->mayPass(level, xt, yt, this)) {
				return new Point(x, y - 12);
			}
			yt = (y + 12) >> 4;
			if (level->getTile(xt, yt)->mayPass(level, xt, yt, this)) {
				return new Point(x, y + 12);
			}
			break;
		case Direction::ORD_RIGHT:
			yt = (y + 12) >> 4;
			if (level->getTile(xt, yt)->mayPass(level, xt, yt, this)) {
				return new Point(x, y + 12);
			}
			yt = (y - 12) >> 4;
			if (level->getTile(xt, yt)->mayPass(level, xt, yt, this)) {
				return new Point(x, y - 12);
			}
			break;
	}

	return new Point(x, y); // Same position
}

void Player::attack() {
	// walkDist is not synced, so this can happen for both the client and server.
	walkDist += 8; // Increase the walkDist (changes the sprite, like you moved your arm)

	if (ride != nullptr) { // Stops riding when the player interacts with attacking.
		stopRiding(ride);
		return;
	}

	if (isFishing) {
		isFishing = false;
		fishingTicks = maxFishingTicks;
	}

	if (activeItem != nullptr && !activeItem->interactsWithWorld()) {
		attackDir = dir;         // Make the attack direction equal the current direction
		attackItem = activeItem; // Make attackItem equal activeItem
		activeItem->interactOn(Tiles::get(u"rock"_s), level, 0, 0, this, attackDir);
		if (activeItem->isDepleted()) {
			activeItem = nullptr;
			if (isFishing) {
				isFishing = false;
				fishingTicks = maxFishingTicks;
			}
		}
		return;
	}

	attackDir = dir;         // Make the attack direction equal the current direction
	attackItem = activeItem; // Make attackItem equal activeItem

	// If we are holding an item.
	if (activeItem != nullptr) {
		attackTime = 10;
		bool done = false;
		activeItem->onSwing(this);

		// Fire a bow if we have the stamina and an arrow.
		if (instanceOf<ToolItem>(activeItem) && stamina - 1 >= 0) {
			ToolItem* tool = cast<ToolItem>(activeItem);
			if (tool->type == ToolType::Bow && tool->dur > 0 && inventory->count(Items::arrowItem) > 0) {
				inventory->removeItem(Items::arrowItem);
				level->add(new Arrow(this, attackDir, tool->level));
				attackTime = 10;

				if (!Game::isMode(u"minicraft.settings.mode.creative"_s)) {
					tool->dur--;
				}

				AchievementsDisplay::setAchievement(u"minicraft.achievement.bow"_s, true);

				return;
			}
		}

		// If the interaction between you and an entity is successful, then return.
		if (interact(getInteractionBox(INTERACT_DIST))) {
			if (activeItem->isDepleted()) {
				activeItem = nullptr;
			}
			return;
		}

		// Attempt to interact with the tile.
		Point* t = getInteractionTile();

		// If the target coordinates are a valid tile.
		// if (t.x >= 0 && t.y >= 0 && t.x < level.w && t.y < level.h) {
		// Get any entities (except dropped items and particles) on the tile.
		List<Entity*>* tileEntities =
			level->getEntitiesInTiles(t->x, t->y, t->x, t->y, false, Array<Class*> {Class::of<ItemEntity>(), Class::of<Particle>()});

		// If there are no other entities than us on the tile.
		if (tileEntities->size() == 0 || (tileEntities->size() == 1 && tileEntities->get(0) == this)) {
			Tile* tile = level->getTile(t->x, t->y);

			// If the item successfully interacts with the target tile.
			if (activeItem->interactOn(tile, level, t->x, t->y, this, attackDir)) {
				done = true;

				// Returns true if the target tile successfully interacts with the item.
			} else if (tile->interact(level, t->x, t->y, this, activeItem, attackDir)) {
				done = true;
			}
		}

		if (activeItem->isDepleted()) {
			// If the activeItem has 0 items left, then "destroy" it.
			activeItem = nullptr;
			if (isFishing) {
				isFishing = false;
				fishingTicks = maxFishingTicks;
			}
		}
		// }
		if (done) {
			return;
		} // Skip the rest if interaction was handled
	}

	if (activeItem == nullptr || activeItem->canAttack()) { // If there is no active item, OR if the item can be used to attack...
		attackTime = 5;
		// Attacks the enemy in the appropriate direction.
		bool used = hurt(getInteractionBox(ATTACK_DIST));

		// Attempts to hurt the tile in the appropriate direction.
		Point* t = getInteractionTile();

		// Check if tile is in bounds of the map.
		// if (t.x >= 0 && t.y >= 0 && t.x < level.w && t.y < level.h) {
		Tile* tile = level->getTile(t->x, t->y);
		used = tile->hurt(level, t->x, t->y, this, random->nextInt(3) + 1, attackDir) || used;
		// }

		if (used && instanceOf<ToolItem>(activeItem)) {
			cast<ToolItem>(activeItem)->payDurability();
		}
	}
}

Rectangle* Player::getInteractionBox(int range) {
	int x = this->x;
	int y = this->y - 2;

	int paraClose = 4;
	int paraFar = range;
	int perpClose = 0;
	int perpFar = 8;

	int xClose = x + dir->getX() * paraClose + dir->getY() * perpClose;
	int yClose = y + dir->getY() * paraClose + dir->getX() * perpClose;
	int xFar = x + dir->getX() * paraFar + dir->getY() * perpFar;
	int yFar = y + dir->getY() * paraFar + dir->getX() * perpFar;

	return new Rectangle(
		Math::min(xClose, xFar), Math::min(yClose, yFar), Math::max(xClose, xFar), Math::max(yClose, yFar), Rectangle::CORNERS);
}

Point* Player::getInteractionTile() {
	int x = this->x;
	int y = this->y - 2;

	x += dir->getX() * INTERACT_DIST;
	y += dir->getY() * INTERACT_DIST;

	return new Point(x >> 4, y >> 4);
}

void Player::goFishing() {
	int fcatch = random->nextInt(100);

	bool caught = false;

	// Figure out which table to roll for
	List<String>* data = nullptr;
	if (fcatch > FishingRodItem::getChance(0, fishingLevel)) {
		data = FishingData::fishData;
	} else if (fcatch > FishingRodItem::getChance(1, fishingLevel)) {
		data = FishingData::junkData;
	} else if (fcatch > FishingRodItem::getChance(2, fishingLevel)) {
		data = FishingData::toolData;
	} else if (fcatch >= FishingRodItem::getChance(3, fishingLevel)) {
		data = FishingData::rareData;
	}

	if (data != nullptr) { // If you've caught something
		for (String line : *data) {
			// Check all the entries in the data
			// The number is a percent, if one fails, it moves down the list
			// For entries with a "," it chooses between the options

			int chance = Integer::parseInt(line.split(u":"_s)[0]);
			String itemData = line.split(u":"_s)[1];
			if (random->nextInt(100) + 1 <= chance) {
				if (itemData.contains(u","_s)) { // If it has multiple items choose between them
					Array<String> extendedData = itemData.split(u","_s);
					int randomChance = random->nextInt(extendedData.length);
					itemData = extendedData[randomChance];
				}
				if (itemData.startsWith(u";"_s)) {
					// For secret messages :=)
					Game::notifications->add(itemData.substring(1));
				} else {
					if (Items::get(itemData)->equals(Items::get(u"Raw Fish"_s))) {
						AchievementsDisplay::setAchievement(u"minicraft.achievement.fish"_s, true);
					}
					level->dropItem(x, y, Items::get(itemData));
					caught = true;
					break; // Don't let people catch more than one thing with one use
				}
			}
		}
	} else {
		caught = true; // End this fishing session
	}

	if (caught) {
		isFishing = false;
	}
	fishingTicks = maxFishingTicks; // If you didn't catch anything, try again in 120 ticks
}

bool Player::use() {
	return use(getInteractionBox(INTERACT_DIST));
}

bool Player::use(Rectangle* area) {
	List<Entity*>* entities = level->getEntitiesInRect(area); // Gets the entities within the 4 points
	for (Entity* e : *entities) {
		if (instanceOf<Furniture>(e) && cast<Furniture>(e)->use(this)) {
			return true;
		} else if (instanceOf<PlayerRideable>(e) && getRide() != e && canRide() && cast<PlayerRideable>(e)->startRiding(this)) {
			// If the entity is not the player, then call it's use method, and return the result. Only some furniture classes use this.

			ride = e;
			return true;
		}
	}
	return false;
}

bool Player::canRide() {
	return ride == nullptr;
}

Entity* Player::getRide() {
	return ride;
}

bool Player::interact(Rectangle* area) {
	List<Entity*>* entities = level->getEntitiesInRect(area);
	for (Entity* e : *entities) {
		if (e != this && e->interact(this, activeItem, attackDir)) {
			return true;
		} // This is the ONLY place that the Entity.interact method is actually called.
	}
	return false;
}

bool Player::hurt(Rectangle* area) {
	List<Entity*>* entities = level->getEntitiesInRect(area);
	int maxDmg = 0;
	for (Entity* e : *entities) {
		if (instanceOf<Player>(e)) {
			continue; // Players are on the same side.
		}
		if (instanceOf<Mob>(e)) {
			int dmg = getAttackDamage(e);
			maxDmg = Math::max(dmg, maxDmg);
			int before = cast<Mob>(e)->health;
			cast<Mob>(e)->hurt(this, dmg, attackDir);
			if (activeItem != nullptr && cast<Mob>(e)->health < before) {
				activeItem->onHit(this, cast<Mob>(e), before - cast<Mob>(e)->health);
			}
		} else if (instanceOf<Furniture>(e)) {
			e->interact(this, nullptr, attackDir);
		} else if (instanceOf<Boat>(e) && e != ride) {
			cast<Boat>(e)->hurt();
		}
	}
	return maxDmg > 0;
}

int Player::getAttackDamage(Entity* e) {
	int dmg = random->nextInt(2) + 1;
	if (activeItem != nullptr && instanceOf<ToolItem>(activeItem)) {
		dmg += cast<ToolItem>(activeItem)->getAttackDamageBonus(e); // Sword/Axe are more effective at dealing damage.
	}
	return dmg;
}

void Player::updateSprites() {
	// Get the current skin we are using as a MobSprite array.
	Array<Array<Array<SpriteLinker::LinkedSprite*>>> selectedSkin = SkinDisplay::getSkinAsMobSprite();

	// Assign the skin to the states.
	sprites = selectedSkin[0];
	carrySprites = selectedSkin[1];
}

void Player::render(Screen* screen) {
	if (this != Game::player && Host::hasGuests()) {
		String name = Host::getName(this);
		if (name == nullptr) {
			name = Localization::getLocalized(u"minicraft.multiplayer.host"_s, Array<Object*>());
		}
		Font::draw(name, screen, x - Font::textWidth(name) / 2, y - 22, Color::WHITE);
	}

	/* Offset locations to start drawing the sprite relative to our position */
	int xo = x - 8;  // Horizontal
	int yo = y - 11; // Vertical

	// Renders swimming
	if (isSwimming() && onFallDelay <= 0 && ride == nullptr) {
		yo += 4; // y offset is moved up by 4
		if (level->getTile(x >> 4, y >> 4) == Tiles::get(u"water"_s)) {
			// animation effect
			if (tickTime / 8 % 2 == 0) {
				screen->render(xo + 0, yo + 3, 5, 0, 0, hudSheet->getSheet()); // Render the water graphic
				screen->render(xo + 8, yo + 3, 5, 0, 1, hudSheet->getSheet()); // Render the mirrored water graphic to the right.
			} else {
				screen->render(xo + 0, yo + 3, 5, 1, 0, hudSheet->getSheet());
				screen->render(xo + 8, yo + 3, 5, 1, 1, hudSheet->getSheet());
			}
		} else if (level->getTile(x >> 4, y >> 4) == Tiles::get(u"lava"_s)) {
			if (tickTime / 8 % 2 == 0) {
				screen->render(xo + 0, yo + 3, 6, 0, 1, hudSheet->getSheet()); // Render the lava graphic
				screen->render(xo + 8, yo + 3, 6, 0, 0, hudSheet->getSheet()); // Render the mirrored lava graphic to the right.
			} else {
				screen->render(xo + 0, yo + 3, 6, 1, 1, hudSheet->getSheet());
				screen->render(xo + 8, yo + 3, 6, 1, 0, hudSheet->getSheet());
			}
		}
	}

	// Renders indicator for what tile the item will be placed on
	if (instanceOf<TileItem>(activeItem) && !isSwimming()) {
		Point* t = getInteractionTile();
		screen->render(t->x * 16, t->y * 16, 3, 2, 0, hudSheet->getSheet());
		screen->render(t->x * 16 + 8, t->y * 16, 3, 2, 1, hudSheet->getSheet());
		screen->render(t->x * 16, t->y * 16 + 8, 3, 2, 2, hudSheet->getSheet());
		screen->render(t->x * 16 + 8, t->y * 16 + 8, 3, 2, 3, hudSheet->getSheet());
	}

	// Makes the player white if they have just gotten hurt
	if (hurtTime > playerHurtTime - 10) {
		col = Color::WHITE; // Make the sprite white.
	}

	Array<Array<SpriteLinker::LinkedSprite*>> spriteSet = instanceOf<FurnitureItem>(activeItem) ? carrySprites : sprites;

	// Renders falling
	SpriteLinker::LinkedSprite* curSprite = nullptr;
	if (onFallDelay > 0) {
		// This makes falling look really cool.
		int spriteToUse = modulo(Math::round(onFallDelay / 2.0f), carrySprites.length);
		curSprite = carrySprites[spriteToUse][(walkDist >> 3) & 1];
		screen->render(xo, yo - 4 * onFallDelay, curSprite->setColor(shirtColor));
	} else {
		curSprite = spriteSet[dir->getDir()][(walkDist >> 3) & 1]; // Gets the correct sprite to render.
		// Render each corner of the sprite
		if (isSwimming() && ride == nullptr) { // Don't render the bottom half if swimming.
			Sprite* sprite = curSprite->getSprite();
			screen->render(xo, yo, sprite->spritePixels[0][0], shirtColor);
			screen->render(xo + 8, yo, sprite->spritePixels[0][1], shirtColor);
		} else if (ride != nullptr) { // If we are riding an entity
			if (dir->getX() != 0) {   // if direction is x-axis (left/right)
				Sprite* sprite = curSprite->getSprite();
				screen->render(xo, yo + 2, sprite->spritePixels[0][0], shirtColor);
				screen->render(xo + 8, yo + 2, sprite->spritePixels[0][1], shirtColor);
			} else if (dir->getY() != 0) { // if direction is y-axis (up/down)
				screen->render(xo, yo, curSprite->setColor(shirtColor));
			} else {
				// Other direction is invalid
				throw new UnsupportedOperationException(u"dir should not be NONE"_s);
			}
		} else {
			screen->render(xo, yo - 4 * onFallDelay, curSprite->setColor(shirtColor));
		}
	}

	// Renders slashes:
	if (attackTime > 0) {
		switch (attackDir->ordinal()) {
			case Direction::ORD_UP:
				// If currently attacking upwards...
				screen->render(xo + 0, yo - 4, 3, 0, 0, hudSheet->getSheet()); // Render left half-slash
				screen->render(xo + 8, yo - 4, 3, 0, 1, hudSheet->getSheet()); // Render right half-slash (mirror of left).
				if (attackItem != nullptr
					&& !(instanceOf<PowerGloveItem>(attackItem))) { // If the player had an item when they last attacked...
					screen->render(xo + 4, yo - 4, attackItem->sprite->getSprite(), 1, false); // Then render the icon of the item, mirrored
				}
				break;
			case Direction::ORD_LEFT:
				// Attacking to the left... (Same as above)
				screen->render(xo - 4, yo, 4, 0, 1, hudSheet->getSheet());
				screen->render(xo - 4, yo + 8, 4, 0, 3, hudSheet->getSheet());
				if (attackItem != nullptr && !(instanceOf<PowerGloveItem>(attackItem))) {
					screen->render(xo - 4, yo + 4, attackItem->sprite->getSprite(), 1, false);
				}
				break;
			case Direction::ORD_RIGHT:
				// Attacking to the right (Same as above)
				screen->render(xo + 8 + 4, yo, 4, 0, 0, hudSheet->getSheet());
				screen->render(xo + 8 + 4, yo + 8, 4, 0, 2, hudSheet->getSheet());
				if (attackItem != nullptr && !(instanceOf<PowerGloveItem>(attackItem))) {
					screen->render(xo + 8 + 4, yo + 4, attackItem->sprite->getSprite());
				}
				break;
			case Direction::ORD_DOWN:
				// Attacking downwards (Same as above)
				screen->render(xo + 0, yo + 8 + 4, 3, 0, 2, hudSheet->getSheet());
				screen->render(xo + 8, yo + 8 + 4, 3, 0, 3, hudSheet->getSheet());
				if (attackItem != nullptr && !(instanceOf<PowerGloveItem>(attackItem))) {
					screen->render(xo + 4, yo + 8 + 4, attackItem->sprite->getSprite());
				}
				break;
			case Direction::ORD_NONE:
				break;
		}
	}

	// Renders the fishing rods when fishing
	if (isFishing) {
		switch (dir->ordinal()) {
			case Direction::ORD_UP:
				screen->render(xo + 4, yo - 4, activeItem->sprite->getSprite(), 1, false);
				break;
			case Direction::ORD_LEFT:
				screen->render(xo - 4, yo + 4, activeItem->sprite->getSprite(), 1, false);
				break;
			case Direction::ORD_RIGHT:
				screen->render(xo + 8 + 4, yo + 4, activeItem->sprite->getSprite());
				break;
			case Direction::ORD_DOWN:
				screen->render(xo + 4, yo + 8 + 4, activeItem->sprite->getSprite());
				break;
			case Direction::ORD_NONE:
				break;
		}
	}

	// Renders the furniture if the player is holding one.
	if (instanceOf<FurnitureItem>(activeItem)) {
		Furniture* furniture = cast<FurnitureItem>(activeItem)->furniture;
		furniture->x = x;
		furniture->y = yo - 4;
		furniture->render(screen);
	}
}

void Player::pickupItem(ItemEntity* itemEntity) {
	bool successful = false; // If there is any item successfully added to the player
	bool remove = false;     // Whether to remove the item entity (when empty)
	if (instanceOf<StackableItem>(itemEntity->item)
		&& cast<StackableItem>(itemEntity->item)->stacksWith(activeItem)) { // Picked up item equals the one in your hand
		int toAdd = Math::min(cast<StackableItem>(activeItem)->count + cast<StackableItem>(itemEntity->item)->count,
						cast<StackableItem>(activeItem)->maxCount)
					- cast<StackableItem>(activeItem)->count;
		if (toAdd > 0) {
			cast<StackableItem>(activeItem)->count += toAdd;
			cast<StackableItem>(itemEntity->item)->count -= toAdd;
			successful = true;
		}
		if (cast<StackableItem>(itemEntity->item)->count == 0) { // Empty
			remove = true;                                       // Remove the item entity
		}
	}

	if (!(instanceOf<StackableItem>(itemEntity->item) && cast<StackableItem>(itemEntity->item)->count == 0)) {
		// Add item to inventory
		Item* remaining = nullptr;
		if (instanceOf<StackableItem>(itemEntity->item)) {
			int orig = cast<StackableItem>(itemEntity->item)->count;
			remaining = inventory->add(itemEntity->item);
			if (remaining != nullptr && cast<StackableItem>(remaining)->count != orig) {
				successful = true;
			}
		} else {
			remaining = inventory->add(itemEntity->item);
		}
		if (remaining == nullptr) {
			successful = remove = true;
		}
	}

	if (remove) {
		itemEntity->remove();
	}
	if (successful) {
		Sound::play(u"pickup"_s);
		addScore(1);
	}
}

bool Player::canSwim() {
	return true;
}

bool Player::canWool() {
	return true;
}

void Player::findStartPos(Level* level, int64_t spawnSeed) {
	random->setSeed(spawnSeed);
	findStartPos(level);
}

void Player::findStartPos(Level* level) {
	findStartPos(level, true);
}

void Player::findStartPos(Level* level, bool setSpawn) {
	Point* spawnPos = nullptr;

	List<Point*>* spawnTilePositions = level->getMatchingTiles(Tiles::get(u"grass"_s));

	if (spawnTilePositions->size() == 0) {
		spawnTilePositions->addAll(
			level->getMatchingTiles(lambda<Level::TileCheck>([=, this](Tile* t, int x, int y) -> bool { return t->maySpawn(); })));
	}

	if (spawnTilePositions->size() == 0) {
		spawnTilePositions->addAll(level->getMatchingTiles(
			lambda<Level::TileCheck>([=, this](Tile* t, int x, int y) -> bool { return t->mayPass(level, x, y, this); })));
	}

	// There are no tiles in the entire map which the player is allowed to stand on. Not likely.
	if (spawnTilePositions->size() == 0) {
		spawnPos = new Point(random->nextInt(level->w / 4) + level->w * 3 / 8, random->nextInt(level->h / 4) + level->h * 3 / 8);
		level->setTile(spawnPos->x, spawnPos->y, Tiles::get(u"grass"_s));
	} else { // Gets random valid spawn tile position.
		spawnPos = spawnTilePositions->get(random->nextInt(spawnTilePositions->size()));
	}

	if (setSpawn) {
		// Used to save (tile) coordinates of spawn point outside this method.
		spawnx = spawnPos->x;
		spawny = spawnPos->y;
	}

	// Set (entity) coordinates of player to the center of the tile.
	this->x = spawnPos->x * 16 + 8; // conversion from tile coords to entity coords.
	this->y = spawnPos->y * 16 + 8;
}

void Player::takeItems(Player* other) {
	for (Item* item : *other->inventory->getItems()) {
		inventory->add(item);
	}
	other->inventory->clearInv();
	activeItem = other->activeItem;
	curArmor = other->curArmor;
	armor = other->armor;
	armorDamageBuffer = other->armorDamageBuffer;
	other->activeItem = nullptr;
	other->curArmor = nullptr;
}

void Player::respawn(Level* level) {
	if (!level->getTile(spawnx, spawny)->maySpawn()) {
		findStartPos(
			level); // If there's no bed to spawn from, and the stored coordinates don't point to a grass tile, then find a new point.
	}

	// Move the player to the spawn point
	this->x = spawnx * 16 + 8;
	this->y = spawny * 16 + 8;
}

bool Player::payStamina(int cost) {
	if (potioneffects->containsKey(PotionType::Energy)) {
		return true;
	} else if (stamina <= 0) {
		// If the player has the potion effect for infinite stamina, return true (without subtracting cost).
		return false;
	} // If the player doesn't have enough stamina, then return false; failure.

	if (cost < 0) {
		cost = 0;
	} // Error correction
	stamina -= Math::min(stamina, cost); // Subtract the cost from the current stamina
	return true;                         // Success
}

int Player::getLightRadius() {
	int r = 5; // The radius of the light.

	if (activeItem != nullptr && instanceOf<FurnitureItem>(activeItem)) {      // If player is holding furniture
		int rr = cast<FurnitureItem>(activeItem)->furniture->getLightRadius(); // Gets furniture light radius
		if (rr > r) {
			r = rr;
		} // Brings player light up to furniture light, if less, since the furnture is not yet part of the level and so doesn't emit light even if it should.
	}

	return r; // Return light radius
}

void Player::die() {
	score -= score / 3; // Subtracts score penalty (minus 1/3 of the original score)
	resetMultiplier();
	ModScripts::callWorlds("playerDied", {ModScripts::toValue(this)});
	if (ModRules::get().keepItems) { // The next player takes them.
		Sound::play(u"death"_s);
		Mob::die();
		return;
	}

	// Make death chest
	DeathChest* dc = new DeathChest(this);

	if (activeItem != nullptr) {
		dc->getInventory()->add(activeItem);
	}
	if (curArmor != nullptr) {
		dc->getInventory()->add(curArmor);
	}

	Sound::play(u"death"_s);

	// Add the death chest to the world.
	Game::levels[Game::currentLevel]->add(dc);

	Mob::die(); // Calls the die() method in Mob.java
}

void Player::onExploded(Tnt* tnt, int dmg) {
	Mob::onExploded(tnt, dmg);
	payStamina(dmg * 2);
}

void Player::hurt(int damage, Direction* attackDir) {
	doHurt(damage, attackDir);
}

void Player::doHurt(int damage, Direction* attackDir) {
	if (Game::isMode(u"minicraft.settings.mode.creative"_s) || hurtTime > 0 || Bed::inBed(this)) {
		return;
	} // Can't get hurt in creative, hurt cooldown, or while someone is in bed

	damage = ModRules::scale(damage, ModRules::get().damageToPlayers);

	int healthDam = 0;
	int armorDam = 0;
	if (curArmor == nullptr) { // No armor
		healthDam = damage;    // Subtract that amount
	} else {                   // Has armor
		armorDamageBuffer += damage;
		armorDam += damage;

		while (armorDamageBuffer >= curArmor->level + 1) {
			armorDamageBuffer -= curArmor->level + 1;
			healthDam++;
		}
	}

	// Adds a text particle telling how much damage was done to the player, and the armor.
	if (armorDam > 0) {
		level->add(new TextParticle(u""_s + damage, x, y, Color::GRAY));
		armor -= armorDam;
		if (armor <= 0) {
			healthDam -= armor; // Adds armor damage overflow to health damage (minus b/c armor would be negative)
			armor = 0;
			armorDamageBuffer = 0; // Ensures that new armor doesn't inherit partial breaking from this armor.
			curArmor = nullptr;    // Removes armor
		}
	}

	if (healthDam > 0) {
		level->add(new TextParticle(u""_s + damage, x, y, Color::get(-1, 504)));
		Mob::doHurt(healthDam, attackDir); // Sets knockback, and takes away health.
	}

	Sound::play(u"playerhurt"_s);
	hurtTime = playerHurtTime;
}

void Player::directHurt(int damage, Direction* attackDir) {
	if (Game::isMode(u"minicraft.settings.mode.creative"_s) || hurtTime > 0 || Bed::inBed(this)) {
		return;
	} // Can't get hurt in creative, hurt cooldown, or while someone is in bed

	if (damage > 0) {
		level->add(new TextParticle(u""_s + damage, x, y, Color::get(-1, 504)));
		Mob::doHurt(damage, attackDir); // Sets knockback, and takes away health.
	}

	Sound::play(u"playerhurt"_s);
	hurtTime = playerHurtTime;
}

void Player::remove() {
	Logging::WORLD->trace(box(u"Removing player from level "_s + getLevel()));
	Mob::remove();
}

Inventory* Player::getInventory() {
	return inventory;
}

String Player::getDebugHunger() {
	return hungerStamCnt + u"_"_s + stamHungerTicks;
}

void Player::tryAddToInvOrDrop(Item* item) {
	if (item != nullptr) {
		if (inventory->add(item) != nullptr) {
			getLevel()->dropItem(x, y, item);
		}
	}
}

Player::CustomInventory::CustomInventory(Player* outer) : outer(outer) {}

void Player::CustomInventory::triggerTrigger() {
	AdvancementElement::AdvancementTrigger::InventoryChangedTrigger::INSTANCE->trigger(new AdvancementElement::AdvancementTrigger::
			InventoryChangedTrigger::InventoryChangedTriggerConditionHandler::InventoryChangedTriggerConditions(this));
}

void Player::CustomInventory::clearInv() {
	Inventory::clearInv();
	triggerTrigger();
}

Item* Player::CustomInventory::remove(int idx) {
	Item* item = Inventory::remove(idx);
	triggerTrigger();
	return item;
}

Item* Player::CustomInventory::add(Item* item) {
	Item* res = Inventory::add(item);
	triggerTrigger();
	return res;
}

void Player::CustomInventory::removeItems(Item* given, int count) {
	Inventory::removeItems(given, count);
	triggerTrigger();
}

void Player::CustomInventory::updateInv(String items) {
	Inventory::updateInv(items);
	triggerTrigger();
}

} // namespace minicraft

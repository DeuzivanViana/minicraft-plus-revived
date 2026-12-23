#include "minicraft/item/PotionType.h"

#include "minicraft/core/Action.h"
#include "minicraft/core/Game.h"
#include "minicraft/core/World.h"
#include "minicraft/entity/Entity.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/gfx/Color.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"

namespace minicraft {

PotionType* PotionType::Awkward = nullptr;
PotionType* PotionType::Speed = nullptr;
PotionType* PotionType::Light = nullptr;
PotionType* PotionType::Swim = nullptr;
PotionType* PotionType::Energy = nullptr;
PotionType* PotionType::Regen = nullptr;
PotionType* PotionType::Health = nullptr;
PotionType* PotionType::Time = nullptr;
PotionType* PotionType::Lava = nullptr;
PotionType* PotionType::Shield = nullptr;
PotionType* PotionType::Haste = nullptr;
PotionType* PotionType::Escape = nullptr;
Array<PotionType*> PotionType::values_;

Array<PotionType*> PotionType::values() {
	return {Awkward, Speed, Light, Swim, Energy, Regen, Health, Time, Lava, Shield, Haste, Escape};
}

PotionType* PotionType::valueOf(String name) {
	return enumValueOf(values(), name);
}

void PotionType::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Color::initClass();

	Awkward = new PotionType(u"Awkward"_s, 0, Color::get(1, 41, 51, 255), 0);
	Speed = new PotionType::CustomPotionType(u"Speed"_s, 1, Color::get(1, 105, 209, 105), 4200);
	Light = new PotionType(u"Light"_s, 2, Color::get(1, 183, 183, 91), 6000);
	Swim = new PotionType(u"Swim"_s, 3, Color::get(1, 51, 51, 255), 4800);
	Energy = new PotionType(u"Energy"_s, 4, Color::get(1, 237, 110, 78), 8400);
	Regen = new PotionType(u"Regen"_s, 5, Color::get(1, 219, 70, 189), 1800);
	Health = new PotionType::CustomPotionType2(u"Health"_s, 6, Color::get(1, 194, 56, 84), 0);
	Time = new PotionType(u"Time"_s, 7, Color::get(1, 163), 1800);
	Lava = new PotionType(u"Lava"_s, 8, Color::get(1, 199, 58, 58), 7200);
	Shield = new PotionType(u"Shield"_s, 9, Color::get(1, 84, 84, 204), 5400);
	Haste = new PotionType(u"Haste"_s, 10, Color::get(1, 201, 71, 201), 4800);
	Escape = new PotionType::CustomPotionType3(u"Escape"_s, 11, Color::get(1, 222, 162, 162), 0);
	values_ = PotionType::values();
}

PotionType::PotionType(String enumName, int enumOrdinal, int col, int dur) : Enum(enumName, enumOrdinal) {
	dispColor = col;
	duration = dur;
	name_ = this + u" Potion"_s;
}

bool PotionType::toggleEffect(Player* player, bool addEffect) {
	return duration > 0; // If you have no duration and do nothing, then you can't be used.
}

bool PotionType::transmitEffect() {
	return true; // Any effect which could be duplicated and result poorly should not be sent to the server.
	// For the case of the Health potion, the player health is not transmitted separately until after the potion effect finishes, so having it send just gets the change there earlier.
}

PotionType::CustomPotionType::CustomPotionType(String enumName, int enumOrdinal, int col, int dur)
	: PotionType(enumName, enumOrdinal, col, dur) {}

bool PotionType::CustomPotionType::toggleEffect(Player* player, bool addEffect) {
	player->moveSpeed += (double)(addEffect ? 1 : (player->moveSpeed > 1 ? -1 : 0));
	return true;
}

PotionType::CustomPotionType2::CustomPotionType2(String enumName, int enumOrdinal, int col, int dur)
	: PotionType(enumName, enumOrdinal, col, dur) {}

bool PotionType::CustomPotionType2::toggleEffect(Player* player, bool addEffect) {
	if (addEffect) {
		player->heal(5);
	}
	return true;
}

PotionType::CustomPotionType3::CustomPotionType3(String enumName, int enumOrdinal, int col, int dur)
	: PotionType(enumName, enumOrdinal, col, dur) {}

bool PotionType::CustomPotionType3::toggleEffect(Player* player, bool addEffect) {
	if (addEffect) {
		int playerDepth = player->getLevel()->depth;

		if (playerDepth == 0) {
			// player is in overworld
			Game::notifications->add(u"You can't escape from here!"_s);
			return false;
		}

		int depthDiff = playerDepth > 0 ? -1 : 1;

		World::scheduleLevelChange(depthDiff, lambda<Action>([=, this]() {
			Level* plevel = Game::levels[World::lvlIdx(playerDepth + depthDiff)];
			if (plevel != nullptr
				&& !plevel->getTile(player->x >> 4, player->y >> 4)->mayPass(plevel, player->x >> 4, player->y >> 4, player)) {
				player->findStartPos(plevel, false);
			}
		}));
	}
	return true;
}

} // namespace minicraft

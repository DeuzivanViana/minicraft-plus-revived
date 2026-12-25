#include "dev/game/Cheats.h"

#include "dev/game/GameActions.h"

#include "minicraft/core/Updater.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/entity/mob/Player.h"

namespace dev {

using namespace minicraft;

static int oldX = 0, oldY = 0; // Where the player was before the tick

/** Moves the player along an axis on which something stopped them. */
static void moveThrough(int& position, int oldPosition, const String& back, const String& forward) {
	if (position != oldPosition)
		return;
	int direction = Game::input->inputDown(forward) - Game::input->inputDown(back);
	position += direction * Math::max(1, static_cast<int>(Game::player->moveSpeed));
}

void Cheats::turnOff() {
	godMode = endlessStamina = noHunger = stopTime = noclip = false;
}

void Cheats::beforeTick() {
	if (!GameActions::isWorldOpen())
		return;
	oldX = Game::player->x;
	oldY = Game::player->y;
}

void Cheats::afterTick() {
	static int stoppedAt = -1;
	if (!GameActions::isWorldOpen()) {
		stoppedAt = -1;
		return;
	}

	Player* player = Game::player;
	if (godMode && !player->isRemoved()) {
		player->health = Math::max(player->health, Player::baseHealth + Player::extraHealth);
		player->hurtTime = 2; // The player cannot be hurt again while this is above zero.
	}
	if (endlessStamina)
		player->stamina = Player::maxStamina;
	if (noHunger)
		player->hunger = Player::maxHunger;

	if (noclip && Game::getDisplay() == nullptr) {
		moveThrough(player->x, oldX, u"move-left"_s, u"move-right"_s);
		moveThrough(player->y, oldY, u"move-up"_s, u"move-down"_s);
	}

	if (!stopTime) {
		stoppedAt = -1;
	} else {
		// The clock only advances by one per tick; any other difference is a change of the time that must be kept.
		if (stoppedAt < 0 || Updater::tickCount != stoppedAt + 1)
			stoppedAt = Updater::tickCount;
		Updater::setTime(stoppedAt);
	}
}

} // namespace dev

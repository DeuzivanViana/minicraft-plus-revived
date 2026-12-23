#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Player;
class Vector2;

class PlayerRideable : public Interface {
public:
	/** @return `true` if the passenger is valid. */
	virtual bool rideTick(Player* passenger, Vector2* vec) = 0;

	/** @return `true` if the `player` successfully rode on the ride. */
	virtual bool startRiding(Player* player) = 0;

	/** Stops from the ride. */
	virtual void stopRiding(Player* player) = 0;
};

} // namespace minicraft

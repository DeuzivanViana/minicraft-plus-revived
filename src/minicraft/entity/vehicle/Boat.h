#pragma once

#include "minicraft/entity/Entity.h"
#include "minicraft/entity/PlayerRideable.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Direction;
class Player;
class Screen;
class Vector2;

class Boat : public Entity, public PlayerRideable {
	static Array<Array<SpriteLinker::LinkedSprite*>> boatSprites;
	static constexpr int MOVE_SPEED = 1;
	static constexpr int STAMINA_COST_TIME = 45; // a unit of stamina is consumed per this amount of time of move
	Entity* passenger = nullptr;
	Direction* dir = nullptr;
	int walkDist = 0;
	int unitMoveCounter = 0;

public:
	explicit Boat(Direction* dir);
	void render(Screen* screen) override;
	void tick() override;
	void hurt();
	void die() override;
	bool isInWater();
	bool isInLava();
	int getPushTimeDelay() override;
	void touchedBy(Entity* entity) override;

private:
	void syncPassengerState(Entity* passenger);

public:
	bool canSwim() override;
	bool rideTick(Player* passenger, Vector2* vec) override;
	Direction* getDir();
	bool isMoving();
	bool startRiding(Player* player) override;
	void stopRiding(Player* player) override;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft

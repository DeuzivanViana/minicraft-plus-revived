#include "minicraft/entity/Direction.h"

namespace minicraft {

Direction* Direction::NONE = nullptr;
Direction* Direction::DOWN = nullptr;
Direction* Direction::UP = nullptr;
Direction* Direction::LEFT = nullptr;
Direction* Direction::RIGHT = nullptr;
Array<Direction*> Direction::values_;

Array<Direction*> Direction::values() {
	return {NONE, DOWN, UP, LEFT, RIGHT};
}

Direction* Direction::valueOf(String name) {
	return enumValueOf(values(), name);
}

void Direction::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	NONE = new Direction(u"NONE"_s, 0, 0, 0);
	DOWN = new Direction(u"DOWN"_s, 1, 0, 1);
	UP = new Direction(u"UP"_s, 2, 0, -1);
	LEFT = new Direction(u"LEFT"_s, 3, -1, 0);
	RIGHT = new Direction(u"RIGHT"_s, 4, 1, 0);
	values_ = Direction::values();
}

Direction::Direction(String enumName, int enumOrdinal, int x, int y) : Enum(enumName, enumOrdinal) {
	this->x = x;
	this->y = y;
}

int Direction::getX() {
	return x;
}

int Direction::getY() {
	return y;
}

Direction* Direction::getDirection(int xd, int yd) {
	if (xd == 0 && yd == 0) {
		return NONE;
	} // The attack was from the same entity, probably; or at least the exact same space.

	if (Math::abs(xd) > Math::abs(yd)) {
		// The x distance is more prominent than the y distance
		if (xd < 0) {
			return LEFT;
		} else {
			return RIGHT;
		}
	} else {
		if (yd < 0) {
			return UP;
		} else {
			return DOWN;
		}
	}
}

Direction* Direction::getDirection(int dir) {
	return values_[dir + 1];
}

int Direction::getDir() {
	return ordinal() - 1;
}

} // namespace minicraft

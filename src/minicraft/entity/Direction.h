#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Direction : public Enum {
public:
	/** The ordinals of the constants, to be used in switch statements. */
	enum Ordinal {
		ORD_NONE,
		ORD_DOWN,
		ORD_UP,
		ORD_LEFT,
		ORD_RIGHT,
	};

	static Direction* NONE;
	static Direction* DOWN;
	static Direction* UP;
	static Direction* LEFT;
	static Direction* RIGHT;

	static Array<Direction*> values();
	static Direction* valueOf(String name);

private:
	int x = 0;
	int y = 0;

public:
	Direction(String enumName, int enumOrdinal, int x, int y);
	static Array<Direction*> values_;
	int getX();
	int getY();
	static Direction* getDirection(int xd, int yd);
	static Direction* getDirection(int dir);
	int getDir();

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft

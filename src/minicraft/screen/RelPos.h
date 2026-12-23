#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Dimension;
class Point;
class Rectangle;

// stands for "Relative Position"
class RelPos : public Enum {
public:
	/** The ordinals of the constants, to be used in switch statements. */
	enum Ordinal {
		ORD_TOP_LEFT,
		ORD_TOP,
		ORD_TOP_RIGHT,
		ORD_LEFT,
		ORD_CENTER,
		ORD_RIGHT,
		ORD_BOTTOM_LEFT,
		ORD_BOTTOM,
		ORD_BOTTOM_RIGHT,
	};

	static RelPos* TOP_LEFT;
	static RelPos* TOP;
	static RelPos* TOP_RIGHT;
	static RelPos* LEFT;
	static RelPos* CENTER;
	static RelPos* RIGHT;
	static RelPos* BOTTOM_LEFT;
	static RelPos* BOTTOM;
	static RelPos* BOTTOM_RIGHT;

	static Array<RelPos*> values();
	static RelPos* valueOf(String name);

	RelPos(String enumName, int enumOrdinal);
	int xIndex = 0;
	int yIndex = 0;
	static RelPos* getPos(int xIndex, int yIndex);
	RelPos* getOpposite();

	/**
	 * positions the given rect around the given anchor. The double size is what aligns it to a point rather than a rect.
	 */
	Point* positionRect(Dimension* rectSize, Point* anchor);

	// the point is returned as a rectangle with the given dimension and the found location, within the provided dummy rectangle.
	Rectangle* positionRect(Dimension* rectSize, Point* anchor, Rectangle* dummy);

	/**
	 * positions the given rect to a relative position in the container.
	 */
	Point* positionRect(Dimension* rectSize, Rectangle* container);

	// the point is returned as a rectangle with the given dimension and the found location, within the provided dummy rectangle.
	Rectangle* positionRect(Dimension* rectSize, Rectangle* container, Rectangle* dummy);

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft

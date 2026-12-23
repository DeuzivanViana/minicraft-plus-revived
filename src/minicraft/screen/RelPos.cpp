#include "minicraft/screen/RelPos.h"

#include "minicraft/gfx/Dimension.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/gfx/Rectangle.h"
#include "minicraft/util/MyUtils.h"

namespace minicraft {

RelPos* RelPos::TOP_LEFT = nullptr;
RelPos* RelPos::TOP = nullptr;
RelPos* RelPos::TOP_RIGHT = nullptr;
RelPos* RelPos::LEFT = nullptr;
RelPos* RelPos::CENTER = nullptr;
RelPos* RelPos::RIGHT = nullptr;
RelPos* RelPos::BOTTOM_LEFT = nullptr;
RelPos* RelPos::BOTTOM = nullptr;
RelPos* RelPos::BOTTOM_RIGHT = nullptr;

Array<RelPos*> RelPos::values() {
	return {TOP_LEFT, TOP, TOP_RIGHT, LEFT, CENTER, RIGHT, BOTTOM_LEFT, BOTTOM, BOTTOM_RIGHT};
}

RelPos* RelPos::valueOf(String name) {
	return enumValueOf(values(), name);
}

void RelPos::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	TOP_LEFT = new RelPos(u"TOP_LEFT"_s, 0);
	TOP = new RelPos(u"TOP"_s, 1);
	TOP_RIGHT = new RelPos(u"TOP_RIGHT"_s, 2);
	LEFT = new RelPos(u"LEFT"_s, 3);
	CENTER = new RelPos(u"CENTER"_s, 4);
	RIGHT = new RelPos(u"RIGHT"_s, 5);
	BOTTOM_LEFT = new RelPos(u"BOTTOM_LEFT"_s, 6);
	BOTTOM = new RelPos(u"BOTTOM"_s, 7);
	BOTTOM_RIGHT = new RelPos(u"BOTTOM_RIGHT"_s, 8);

	for (RelPos* rp : RelPos::values()) {
		int ord = rp->ordinal();
		rp->xIndex = ord % 3;
		rp->yIndex = ord / 3;
	}
}

RelPos::RelPos(String enumName, int enumOrdinal) : Enum(enumName, enumOrdinal) {}

RelPos* RelPos::getPos(int xIndex, int yIndex) {
	return values()[MyUtils::clamp(xIndex, 0, 2) + MyUtils::clamp(yIndex, 0, 2) * 3];
}

RelPos* RelPos::getOpposite() {
	int nx = -(xIndex - 1) + 1;
	int ny = -(yIndex - 1) + 1;
	return getPos(nx, ny);
}

Point* RelPos::positionRect(Dimension* rectSize, Point* anchor) {
	Rectangle* bounds = new Rectangle(anchor->x, anchor->y, rectSize->width * 2, rectSize->height * 2, Rectangle::CENTER_DIMS);
	return positionRect(rectSize, bounds);
}

Rectangle* RelPos::positionRect(Dimension* rectSize, Point* anchor, Rectangle* dummy) {
	Point* pos = positionRect(rectSize, anchor);
	dummy->setSize(rectSize, TOP_LEFT);
	dummy->setPosition(pos, TOP_LEFT);
	return dummy;
}

Point* RelPos::positionRect(Dimension* rectSize, Rectangle* container) {
	Point* tlcorner = container->getCenter();

	// this moves the inner box correctly
	tlcorner->x += ((xIndex - 1) * container->getWidth() / 2) - (xIndex * rectSize->width / 2);
	tlcorner->y += ((yIndex - 1) * container->getHeight() / 2) - (yIndex * rectSize->height / 2);

	return tlcorner;
}

Rectangle* RelPos::positionRect(Dimension* rectSize, Rectangle* container, Rectangle* dummy) {
	Point* pos = positionRect(rectSize, container);
	dummy->setSize(rectSize, TOP_LEFT);
	dummy->setPosition(pos, TOP_LEFT);
	return dummy;
}

} // namespace minicraft

#include "minicraft/gfx/Point.h"

namespace minicraft {

Point::Point() : Point(0, 0) {}

Point::Point(int x, int y) {
	this->x = x;
	this->y = y;
}

Point::Point(Point* model) {
	x = model->x;
	y = model->y;
}

void Point::translate(int xoff, int yoff) {
	x += xoff;
	y += yoff;
}

String Point::toString() {
	return u"("_s + x + u","_s + y + u")"_s;
}

bool Point::equals(Object* other) {
	if (!(instanceOf<Point>(other))) {
		return false;
	}
	Point* o = cast<Point>(other);
	return x == o->x && y == o->y;
}

int Point::hashCode() {
	return x * 71 + y;
}

} // namespace minicraft

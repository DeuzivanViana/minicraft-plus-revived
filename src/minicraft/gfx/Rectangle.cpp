#include "minicraft/gfx/Rectangle.h"

#include "minicraft/gfx/Dimension.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/screen/RelPos.h"

namespace minicraft {

Rectangle::Rectangle() {}

Rectangle::Rectangle(int x, int y, int x1, int y1, int type) {
	if (type < 0 || type > 2) {
		type = 0;
	}

	if (type != CENTER_DIMS) { // x and y are the coords of the top left corner.
		this->x = x;
		this->y = y;
	} else { // x and y are the coords of the center.
		this->x = x - x1 / 2;
		this->y = y - y1 / 2;
	}

	if (type != CORNERS) { // x1 and y1 are the width and height.
		this->w = x1;
		this->h = y1;
	} else { // x1 and y1 are the coords of the bottom right corner.
		this->w = x1 - x;
		this->h = y1 - y;
	}
}

Rectangle::Rectangle(Point* p, Dimension* d) : Rectangle(false, p, d) {}

Rectangle::Rectangle(bool isCenter, Point* p, Dimension* d)
	: Rectangle(p->x, p->y, d->width, d->height, isCenter ? CENTER_DIMS : CORNER_DIMS) {}

Rectangle::Rectangle(Rectangle* model) {
	x = model->x;
	y = model->y;
	w = model->w;
	h = model->h;
}

int Rectangle::getLeft() {
	return x;
}

int Rectangle::getRight() {
	return x + w;
}

int Rectangle::getTop() {
	return y;
}

int Rectangle::getBottom() {
	return y + h;
}

int Rectangle::getWidth() {
	return w;
}

int Rectangle::getHeight() {
	return h;
}

Point* Rectangle::getCenter() {
	return new Point(x + w / 2, y + h / 2);
}

Dimension* Rectangle::getSize() {
	return new Dimension(w, h);
}

Point* Rectangle::getPosition(RelPos* relPos) {
	Point* p = new Point(x, y);
	p->x += relPos->xIndex * w / 2;
	p->y += relPos->yIndex * h / 2;
	return p;
}

bool Rectangle::intersects(Rectangle* other) {
	return !(
		getLeft() > other->getRight() || other->getLeft() > getRight() || getBottom() < other->getTop() || other->getBottom() < getTop());
	// Left side is past the other right side
	// Other left side is past the right side
	// Other top is below the bottom
	// Top is below the other bottom
}

void Rectangle::setPosition(Point* p, RelPos* relPos) {
	setPosition(p->x, p->y, relPos);
}

void Rectangle::setPosition(int x, int y, RelPos* relPos) {
	this->x = x - relPos->xIndex * w / 2;
	this->y = y - relPos->yIndex * h / 2;
}

void Rectangle::translate(int xoff, int yoff) {
	x += xoff;
	y += yoff;
}

void Rectangle::setSize(Dimension* d, RelPos* anchor) {
	setSize(d->width, d->height, anchor);
}

void Rectangle::setSize(int width, int height, RelPos* anchor) {
	Point* p = getPosition(anchor);
	this->w = width;
	this->h = height;
	setPosition(p, anchor);
}

String Rectangle::toString() {
	return Object::toString() + u"[center="_s + getCenter() + u"; size="_s + getSize() + u"]"_s;
}

} // namespace minicraft

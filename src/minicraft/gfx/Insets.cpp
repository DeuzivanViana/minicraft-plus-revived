#include "minicraft/gfx/Insets.h"

#include "minicraft/gfx/Dimension.h"
#include "minicraft/gfx/Rectangle.h"

namespace minicraft {

Insets::Insets() : Insets(0) {}

Insets::Insets(int dist) : Insets(dist, dist, dist, dist) {}

Insets::Insets(int left, int top, int right, int bottom) {
	this->left = left;
	this->top = top;
	this->right = right;
	this->bottom = bottom;
}

Rectangle* Insets::addTo(Rectangle* r) {
	return new Rectangle(r->getLeft() - left, r->getTop() - top, r->getRight() + right, r->getBottom() + bottom, Rectangle::CORNERS);
}

Rectangle* Insets::subtractFrom(Rectangle* r) {
	return new Rectangle(r->getLeft() + left, r->getTop() + top, r->getRight() - right, r->getBottom() - bottom, Rectangle::CORNERS);
}

Dimension* Insets::addTo(Dimension* d) {
	return new Dimension(d->width + left + right, d->height + top + bottom);
}

Dimension* Insets::subtractFrom(Dimension* d) {
	return new Dimension(d->width - left - right, d->height - top - bottom);
}

Insets* Insets::addInsets(Insets* s) {
	return new Insets(left + s->left, top + s->top, right + s->right, bottom + s->bottom);
}

Insets* Insets::subtractInsets(Insets* s) {
	return new Insets(left - s->left, top - s->top, right - s->right, bottom - s->bottom);
}

String Insets::toString() {
	return Object::toString() + u"[left="_s + left + u",top="_s + top + u",right="_s + right + u",bottom="_s + bottom + u"]"_s;
}

} // namespace minicraft

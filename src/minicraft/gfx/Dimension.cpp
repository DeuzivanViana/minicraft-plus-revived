#include "minicraft/gfx/Dimension.h"

namespace minicraft {

Dimension::Dimension() : Dimension(0, 0) {}

Dimension::Dimension(int width, int height) {
	this->width = width;
	this->height = height;
}

Dimension::Dimension(Dimension* model) {
	width = model->width;
	height = model->height;
}

String Dimension::toString() {
	return width + u"x"_s + height;
}

} // namespace minicraft

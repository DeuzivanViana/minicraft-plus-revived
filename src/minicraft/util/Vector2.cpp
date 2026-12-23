#include "minicraft/util/Vector2.h"

namespace minicraft {

Vector2::Vector2(double x, double y) {
	this->x = x;
	this->y = y;
}

Vector2* Vector2::normalized() {
	double max = Math::max(x, y);
	return new Vector2(x / max, y / max);
}

Vector2* Vector2::normalize(Vector2* vec) {
	double max = Math::max(vec->x, vec->y);
	return new Vector2(vec->x / max, vec->y / max);
}

double Vector2::distance(double x, double y) {
	return Math::sqrt(x * x + y * y);
}

} // namespace minicraft

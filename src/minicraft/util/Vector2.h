#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Vector2 : public Object {
public:
	double x = 0;
	double y = 0;
	Vector2(double x, double y);
	Vector2* normalized();
	static Vector2* normalize(Vector2* vec);
	static double distance(double x, double y);
};

} // namespace minicraft

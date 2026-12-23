#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Point : public Object {
public:
	int x = 0;
	int y = 0;
	Point();
	Point(int x, int y);
	explicit Point(Point* model);
	void translate(int xoff, int yoff);
	String toString() override;
	bool equals(Object* other) override;
	int hashCode() override;
};

} // namespace minicraft

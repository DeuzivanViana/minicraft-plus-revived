#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Dimension;
class Rectangle;

class Insets : public Object {
public:
	int left = 0;
	int top = 0;
	int right = 0;
	int bottom = 0;
	Insets();
	explicit Insets(int dist);
	Insets(int left, int top, int right, int bottom);
	Rectangle* addTo(Rectangle* r);
	Rectangle* subtractFrom(Rectangle* r);
	Dimension* addTo(Dimension* d);
	Dimension* subtractFrom(Dimension* d);
	Insets* addInsets(Insets* s);
	Insets* subtractInsets(Insets* s);
	String toString() override;
};

} // namespace minicraft

#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Dimension;
class Point;
class RelPos;

class Rectangle : public Object {
public:
	static constexpr int CORNER_DIMS = 0;
	static constexpr int CORNERS = 1;
	static constexpr int CENTER_DIMS = 2;

private:
	int x = 0;
	int y = 0;
	int w = 0;
	int h = 0;

public:
	Rectangle();
	Rectangle(int x, int y, int x1, int y1, int type);
	Rectangle(Point* p, Dimension* d);
	Rectangle(bool isCenter, Point* p, Dimension* d);
	explicit Rectangle(Rectangle* model);
	int getLeft();
	int getRight();
	int getTop();
	int getBottom();
	int getWidth();
	int getHeight();
	Point* getCenter();
	Dimension* getSize();
	Point* getPosition(RelPos* relPos);
	bool intersects(Rectangle* other);
	void setPosition(Point* p, RelPos* relPos);
	void setPosition(int x, int y, RelPos* relPos);
	void translate(int xoff, int yoff);
	void setSize(Dimension* d, RelPos* anchor);
	void setSize(int width, int height, RelPos* anchor);
	String toString() override;
};

} // namespace minicraft

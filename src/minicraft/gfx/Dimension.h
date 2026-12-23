#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Dimension : public Object {
public:
	int width = 0;
	int height = 0;
	Dimension();
	Dimension(int width, int height);
	explicit Dimension(Dimension* model);
	String toString() override;
};

} // namespace minicraft

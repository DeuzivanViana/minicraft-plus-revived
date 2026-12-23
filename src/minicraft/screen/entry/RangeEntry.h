#pragma once

#include "minicraft/screen/entry/ArrayEntry.h"
#include "runtime/Runtime.h"

namespace minicraft {

class RangeEntry : public ArrayEntry {
	static Array<Integer> getIntegerArray(int min, int max);
	int min = 0;
	int max = 0;

public:
	RangeEntry(String label, int min, int max, int initial);
	void setValue(Object* o) override;
};

} // namespace minicraft

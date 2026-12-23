#include "minicraft/screen/entry/RangeEntry.h"

namespace minicraft {

Array<Integer> RangeEntry::getIntegerArray(int min, int max) {
	Array<Integer> ints = newArray<Integer>(max - min + 1);

	for (int i = 0; i < ints.length; i++) {
		ints[i] = Integer(min + i);
	}

	return ints;
}

RangeEntry::RangeEntry(String label, int min, int max, int initial)
	: ArrayEntry(label, false, arrayCast<Object*>(getIntegerArray(min, max))) {
	this->min = min;
	this->max = max;

	setValue(box(initial));
}

void RangeEntry::setValue(Object* o) {
	if (!(isBoxed<Integer>(o))) {
		return;
	}

	setSelection((unbox<Integer>(o)) - min);
}

} // namespace minicraft

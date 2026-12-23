#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class FishingData : public Object {
public:
	static List<String>* fishData;
	static List<String>* toolData;
	static List<String>* junkData;
	static List<String>* rareData;
	static List<String>* getData(String name);

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft

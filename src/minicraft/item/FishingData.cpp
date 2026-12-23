#include "minicraft/item/FishingData.h"

#include "minicraft/saveload/Load.h"

namespace minicraft {

List<String>* FishingData::fishData = nullptr;
List<String>* FishingData::toolData = nullptr;
List<String>* FishingData::junkData = nullptr;
List<String>* FishingData::rareData = nullptr;

void FishingData::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Load::initClass();

	fishData = getData(u"fish"_s);
	toolData = getData(u"tool"_s);
	junkData = getData(u"junk"_s);
	rareData = getData(u"rare"_s);
}

List<String>* FishingData::getData(String name) {
	List<String>* data = nullptr;
	try {
		data = Load::loadFile(u"/resources/data/fishing/"_s + name + u"_loot.txt"_s);
	} catch (IOException* e) {
		(void)e;
		e->printStackTrace();
		data = new ArrayList<String>();
	}
	return data;
}

} // namespace minicraft

#include "minicraft/util/Logging.h"

namespace minicraft {

bool Logging::logTime = false;
bool Logging::logThread = false;
bool Logging::logTrace = false;
bool Logging::logLevel = false;
bool Logging::fileLogFull = false;
TaggedLogger* Logging::UNTAGGED = nullptr;
TaggedLogger* Logging::GAMEHANDLER = nullptr;
TaggedLogger* Logging::CRASHHANDLER = nullptr;
TaggedLogger* Logging::WORLD = nullptr;
TaggedLogger* Logging::RESOURCEHANDLER = nullptr;
TaggedLogger* Logging::RESOURCEHANDLER_LOCALIZATION = nullptr;
TaggedLogger* Logging::RESOURCEHANDLER_SOUND = nullptr;
TaggedLogger* Logging::RESOURCEHANDLER_SKIN = nullptr;
TaggedLogger* Logging::RESOURCEHANDLER_RESOURCEPACK = nullptr;
TaggedLogger* Logging::SAVELOAD = nullptr;
TaggedLogger* Logging::ACHIEVEMENT = nullptr;
TaggedLogger* Logging::ENTITY = nullptr;
TaggedLogger* Logging::INVENTORY = nullptr;
TaggedLogger* Logging::ITEMS = nullptr;
TaggedLogger* Logging::TILES = nullptr;
TaggedLogger* Logging::NETWORK = nullptr;
TaggedLogger* Logging::QUEST = nullptr;
TaggedLogger* Logging::TUTORIAL = nullptr;
TaggedLogger* Logging::SPRITE = nullptr;
TaggedLogger* Logging::CONTROLLER = nullptr;
TaggedLogger* Logging::PLAYER = nullptr;
TaggedLogger* Logging::WORLDNAMED = nullptr;

void Logging::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	UNTAGGED = Logger::tags(Array<String>());
	GAMEHANDLER = Logger::tag(u"Game Handler"_s);
	CRASHHANDLER = Logger::tag(u"Crash Handler"_s);
	WORLD = Logger::tag(u"World"_s);
	RESOURCEHANDLER = Logger::tag(u"Resource Handler"_s);
	RESOURCEHANDLER_LOCALIZATION = Logger::tag(u"Resource Handler/Localization"_s);
	RESOURCEHANDLER_SOUND = Logger::tag(u"Resource Handler/Sound"_s);
	RESOURCEHANDLER_SKIN = Logger::tag(u"Resource Handler/Skin"_s);
	RESOURCEHANDLER_RESOURCEPACK = Logger::tag(u"Resource Handler/Resource Pack"_s);
	SAVELOAD = Logger::tag(u"SaveLoad"_s);
	ACHIEVEMENT = Logger::tag(u"Achievement"_s);
	ENTITY = Logger::tag(u"Entity"_s);
	INVENTORY = Logger::tag(u"Inventory"_s);
	ITEMS = Logger::tag(u"Items"_s);
	TILES = Logger::tag(u"Tiles"_s);
	NETWORK = Logger::tag(u"Network"_s);
	QUEST = Logger::tag(u"Quest"_s);
	TUTORIAL = Logger::tag(u"Tutorial"_s);
	SPRITE = Logger::tag(u"Sprite"_s);
	CONTROLLER = Logger::tag(u"Controller"_s);
	PLAYER = Logger::tag(u"Player"_s);
	WORLDNAMED = Logger::tag(nullptr);
}

} // namespace minicraft

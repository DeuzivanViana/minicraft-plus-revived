#include "minicraft/network/MinicraftProtocol.h"

namespace minicraft {

MinicraftProtocol::InputType* MinicraftProtocol::InputType::INVALID = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::PING = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::USERNAMES = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::LOGIN = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::GAME = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::INIT = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::LOAD = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::TILES = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::ENTITIES = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::TILE = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::ENTITY = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::PLAYER = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::MOVE = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::ADD = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::REMOVE = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::DISCONNECT = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::SAVE = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::NOTIFY = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::INTERACT = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::PUSH = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::PICKUP = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::CHESTIN = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::CHESTOUT = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::ADDITEMS = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::BED = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::POTION = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::HURT = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::DIE = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::RESPAWN = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::DROP = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::STAMINA = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::SHIRT = nullptr;
MinicraftProtocol::InputType* MinicraftProtocol::InputType::STOPFISHING = nullptr;
Array<MinicraftProtocol::InputType*> MinicraftProtocol::InputType::values_;
List<MinicraftProtocol::InputType*>* MinicraftProtocol::InputType::serverOnly = nullptr;
List<MinicraftProtocol::InputType*>* MinicraftProtocol::InputType::entityUpdates = nullptr;
List<MinicraftProtocol::InputType*>* MinicraftProtocol::InputType::tileUpdates = nullptr;

Array<MinicraftProtocol::InputType*> MinicraftProtocol::InputType::values() {
	return {INVALID, PING, USERNAMES, LOGIN, GAME, INIT, LOAD, TILES, ENTITIES, TILE, ENTITY, PLAYER, MOVE, ADD, REMOVE, DISCONNECT, SAVE,
		NOTIFY, INTERACT, PUSH, PICKUP, CHESTIN, CHESTOUT, ADDITEMS, BED, POTION, HURT, DIE, RESPAWN, DROP, STAMINA, SHIRT, STOPFISHING};
}

MinicraftProtocol::InputType* MinicraftProtocol::InputType::valueOf(String name) {
	return enumValueOf(values(), name);
}

void MinicraftProtocol::InputType::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	INVALID = new MinicraftProtocol::InputType(u"INVALID"_s, 0);
	PING = new MinicraftProtocol::InputType(u"PING"_s, 1);
	USERNAMES = new MinicraftProtocol::InputType(u"USERNAMES"_s, 2);
	LOGIN = new MinicraftProtocol::InputType(u"LOGIN"_s, 3);
	GAME = new MinicraftProtocol::InputType(u"GAME"_s, 4);
	INIT = new MinicraftProtocol::InputType(u"INIT"_s, 5);
	LOAD = new MinicraftProtocol::InputType(u"LOAD"_s, 6);
	TILES = new MinicraftProtocol::InputType(u"TILES"_s, 7);
	ENTITIES = new MinicraftProtocol::InputType(u"ENTITIES"_s, 8);
	TILE = new MinicraftProtocol::InputType(u"TILE"_s, 9);
	ENTITY = new MinicraftProtocol::InputType(u"ENTITY"_s, 10);
	PLAYER = new MinicraftProtocol::InputType(u"PLAYER"_s, 11);
	MOVE = new MinicraftProtocol::InputType(u"MOVE"_s, 12);
	ADD = new MinicraftProtocol::InputType(u"ADD"_s, 13);
	REMOVE = new MinicraftProtocol::InputType(u"REMOVE"_s, 14);
	DISCONNECT = new MinicraftProtocol::InputType(u"DISCONNECT"_s, 15);
	SAVE = new MinicraftProtocol::InputType(u"SAVE"_s, 16);
	NOTIFY = new MinicraftProtocol::InputType(u"NOTIFY"_s, 17);
	INTERACT = new MinicraftProtocol::InputType(u"INTERACT"_s, 18);
	PUSH = new MinicraftProtocol::InputType(u"PUSH"_s, 19);
	PICKUP = new MinicraftProtocol::InputType(u"PICKUP"_s, 20);
	CHESTIN = new MinicraftProtocol::InputType(u"CHESTIN"_s, 21);
	CHESTOUT = new MinicraftProtocol::InputType(u"CHESTOUT"_s, 22);
	ADDITEMS = new MinicraftProtocol::InputType(u"ADDITEMS"_s, 23);
	BED = new MinicraftProtocol::InputType(u"BED"_s, 24);
	POTION = new MinicraftProtocol::InputType(u"POTION"_s, 25);
	HURT = new MinicraftProtocol::InputType(u"HURT"_s, 26);
	DIE = new MinicraftProtocol::InputType(u"DIE"_s, 27);
	RESPAWN = new MinicraftProtocol::InputType(u"RESPAWN"_s, 28);
	DROP = new MinicraftProtocol::InputType(u"DROP"_s, 29);
	STAMINA = new MinicraftProtocol::InputType(u"STAMINA"_s, 30);
	SHIRT = new MinicraftProtocol::InputType(u"SHIRT"_s, 31);
	STOPFISHING = new MinicraftProtocol::InputType(u"STOPFISHING"_s, 32);
	values_ = MinicraftProtocol::InputType::values();
	serverOnly = Arrays::asList<MinicraftProtocol::InputType*>(
		Array<MinicraftProtocol::InputType*> {INIT, TILES, ENTITIES, ADD, REMOVE, HURT, GAME, ADDITEMS, STAMINA, STOPFISHING});
	entityUpdates = Arrays::asList<MinicraftProtocol::InputType*>(Array<MinicraftProtocol::InputType*> {ENTITY, ADD, REMOVE});
	tileUpdates = Collections::singletonList<MinicraftProtocol::InputType*>(TILE);
}

MinicraftProtocol::InputType::InputType(String enumName, int enumOrdinal) : Enum(enumName, enumOrdinal) {}

} // namespace minicraft

#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class MinicraftProtocol : public Interface {
public:
	class InputType;

	static constexpr int PORT = 4225;
	class InputType : public Enum {
	public:
		/** The ordinals of the constants, to be used in switch statements. */
		enum Ordinal {
			ORD_INVALID,
			ORD_PING,
			ORD_USERNAMES,
			ORD_LOGIN,
			ORD_GAME,
			ORD_INIT,
			ORD_LOAD,
			ORD_TILES,
			ORD_ENTITIES,
			ORD_TILE,
			ORD_ENTITY,
			ORD_PLAYER,
			ORD_MOVE,
			ORD_ADD,
			ORD_REMOVE,
			ORD_DISCONNECT,
			ORD_SAVE,
			ORD_NOTIFY,
			ORD_INTERACT,
			ORD_PUSH,
			ORD_PICKUP,
			ORD_CHESTIN,
			ORD_CHESTOUT,
			ORD_ADDITEMS,
			ORD_BED,
			ORD_POTION,
			ORD_HURT,
			ORD_DIE,
			ORD_RESPAWN,
			ORD_DROP,
			ORD_STAMINA,
			ORD_SHIRT,
			ORD_STOPFISHING,
		};

		static InputType* INVALID;
		static InputType* PING;
		static InputType* USERNAMES;
		static InputType* LOGIN;
		static InputType* GAME;
		static InputType* INIT;
		static InputType* LOAD;
		static InputType* TILES;
		static InputType* ENTITIES;
		static InputType* TILE;
		static InputType* ENTITY;
		static InputType* PLAYER;
		static InputType* MOVE;
		static InputType* ADD;
		static InputType* REMOVE;
		static InputType* DISCONNECT;
		static InputType* SAVE;
		static InputType* NOTIFY;
		static InputType* INTERACT;
		static InputType* PUSH;
		static InputType* PICKUP;
		static InputType* CHESTIN;
		static InputType* CHESTOUT;
		static InputType* ADDITEMS;
		static InputType* BED;
		static InputType* POTION;
		static InputType* HURT;
		static InputType* DIE;
		static InputType* RESPAWN;
		static InputType* DROP;
		static InputType* STAMINA;
		static InputType* SHIRT;
		static InputType* STOPFISHING;

		static Array<InputType*> values();
		static InputType* valueOf(String name);

		InputType(String enumName, int enumOrdinal);
		static Array<MinicraftProtocol::InputType*> values_;
		static List<MinicraftProtocol::InputType*>* serverOnly;
		static List<MinicraftProtocol::InputType*>* entityUpdates;
		static List<MinicraftProtocol::InputType*>* tileUpdates;

		/** Runs the static initializers of this class once. */
		static void initClass();
	};
};

} // namespace minicraft

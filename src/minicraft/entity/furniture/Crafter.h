#pragma once

#include "minicraft/entity/furniture/Furniture.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Player;
class Recipe;

class Crafter : public Furniture {
public:
	class Type;

	class Type : public Enum {
	public:
		/** The ordinals of the constants, to be used in switch statements. */
		enum Ordinal {
			ORD_Workbench,
			ORD_Oven,
			ORD_Furnace,
			ORD_Anvil,
			ORD_Enchanter,
			ORD_Loom,
			ORD_DyeVat,
		};

		static Type* Workbench;
		static Type* Oven;
		static Type* Furnace;
		static Type* Anvil;
		static Type* Enchanter;
		static Type* Loom;
		static Type* DyeVat;

		static Array<Type*> values();
		static Type* valueOf(String name);

		ArrayList<Recipe*>* recipes = nullptr;
		SpriteLinker::LinkedSprite* sprite = nullptr;
		SpriteLinker::LinkedSprite* itemSprite = nullptr;
		int xr = 0;
		int yr = 0;
		Type(String enumName, int enumOrdinal, SpriteLinker::LinkedSprite* sprite, SpriteLinker::LinkedSprite* itemSprite, int xr, int yr,
			ArrayList<Recipe*>* list);

		/** Runs the static initializers of this class once. */
		static void initClass();
	};

	static ArrayList<String>* names;
	Crafter::Type* type = nullptr;

	/**
	 * Creates a crafter of a given type.
	 * @param type What type of crafter this is.
	 */
	explicit Crafter(Crafter::Type* type);
	bool use(Player* player) override;
	Furniture* copy() override;
	String toString() override;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft

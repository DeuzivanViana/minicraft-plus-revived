#pragma once

#include "minicraft/entity/furniture/Furniture.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Lantern : public Furniture {
public:
	class Type;

	class Type : public Enum {
	public:
		/** The ordinals of the constants, to be used in switch statements. */
		enum Ordinal {
			ORD_NORM,
			ORD_IRON,
			ORD_GOLD,
		};

		static Type* NORM;
		static Type* IRON;
		static Type* GOLD;

		static Array<Type*> values();
		static Type* valueOf(String name);

		int light = 0;

	protected:
		int offset = 0;

	public:
		String title;
		Type(String enumName, int enumOrdinal, String title, int light, int offset);

		/** Runs the static initializers of this class once. */
		static void initClass();
	};

	Lantern::Type* type = nullptr;

	/**
	 * Creates a lantern of a given type.
	 * @param type Type of lantern.
	 */
	explicit Lantern(Lantern::Type* type);
	Furniture* copy() override;

	/**
	 * Gets the size of the radius for light underground (Bigger number, larger light)
	 */
	int getLightRadius() override;
};

} // namespace minicraft

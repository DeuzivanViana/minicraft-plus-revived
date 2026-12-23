#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class Player;

class PotionType : public Enum {
public:
	class CustomPotionType;
	class CustomPotionType2;
	class CustomPotionType3;

	/** The ordinals of the constants, to be used in switch statements. */
	enum Ordinal {
		ORD_Awkward,
		ORD_Speed,
		ORD_Light,
		ORD_Swim,
		ORD_Energy,
		ORD_Regen,
		ORD_Health,
		ORD_Time,
		ORD_Lava,
		ORD_Shield,
		ORD_Haste,
		ORD_Escape,
	};

	static PotionType* Awkward;
	static PotionType* Speed;
	static PotionType* Light;
	static PotionType* Swim;
	static PotionType* Energy;
	static PotionType* Regen;
	static PotionType* Health;
	static PotionType* Time;
	static PotionType* Lava;
	static PotionType* Shield;
	static PotionType* Haste;
	static PotionType* Escape;

	static Array<PotionType*> values();
	static PotionType* valueOf(String name);

	int dispColor = 0;
	int duration = 0;
	String name_;
	PotionType(String enumName, int enumOrdinal, int col, int dur);
	virtual bool toggleEffect(Player* player, bool addEffect);
	bool transmitEffect();
	static Array<PotionType*> values_;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

class PotionType::CustomPotionType : public PotionType {
public:
	CustomPotionType(String enumName, int enumOrdinal, int col, int dur);
	bool toggleEffect(Player* player, bool addEffect) override;
};

class PotionType::CustomPotionType2 : public PotionType {
public:
	CustomPotionType2(String enumName, int enumOrdinal, int col, int dur);
	bool toggleEffect(Player* player, bool addEffect) override;
};

class PotionType::CustomPotionType3 : public PotionType {
public:
	CustomPotionType3(String enumName, int enumOrdinal, int col, int dur);
	bool toggleEffect(Player* player, bool addEffect) override;
};

} // namespace minicraft

#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class JsonReader;

/** The rules of the game that mods can change with `rules.json`. Without mods, every rule is as in the original game. */
class ModRules : public Object {
public:
	// In percent of the original game
	int dayLength = 100, hunger = 100, damageToPlayers = 100, damageByPlayers = 100, creatureLimit = 100;
	bool explosionsBreakTiles = true, keepItems = false;

	/** Reads the rules of one mod. Throws an `IOException` if one is unknown or outside of its limits. */
	static ModRules* read(JsonReader* reader);
	/** The rules of all mods together. */
	static const ModRules& get();
	/** Percentages of several mods are multiplied, within the limits. Another change wins over the original game. */
	static void add(const ModRules& rules);
	static void removeMods();

	/** A damage after a rule, which only becomes 0 if the rule is 0. */
	static int scale(int damage, int percent);
};

} // namespace minicraft

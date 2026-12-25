#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class ContentMod;
class JsonReader;

/**
 * Something that the player decides about a mod, in Options, Mods. Scripts only read it.
 * What was chosen is kept in `mods/options.json`, also for mods that are not installed at the moment.
 */
class ModOption : public Object {
public:
	enum class Type { Toggle, Number, Choice };
	static constexpr int MAX_OPTIONS = 30, MAX_VALUES = 1000;

	String name, title;
	Type type = Type::Toggle;
	Array<String> choices; // Only of `Choice`

private:
	int min = 0, max = 1; // For a toggle, 1 is on. For a choice, these are indexes.
	int fallback = 0, value = 0;

public:
	static ModOption* read(JsonReader* entry);
	int getMin() { return min; }
	int getMax() { return max; }
	int get() { return value; }
	/** Values that the option does not have are not used. */
	void set(int newValue);

	/** Gives the options of a mod the values that the player chose before. */
	static void load(ContentMod* mod);
	/** Throws an `IOException` if the file cannot be written. */
	static void save(ContentMod* mod);
};

} // namespace minicraft

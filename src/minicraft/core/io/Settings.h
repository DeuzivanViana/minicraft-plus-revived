#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class ArrayEntry;

class Settings final : public Object {
	static HashMap<String, ArrayEntry*>* options;

public:
	/**
	 * Returns the value of the specified option.
	 * @param option The setting to get.
	 * @return The value of the setting
	 */
	static Object* get(String option);

	/**
	 * Returns the index of the value in the list of values for the specified option.
	 * @param option The setting to get.
	 * @return The index of the setting.
	 */
	static int getIdx(String option);

	/**
	 * Return the ArrayEntry object associated with the given option name.
	 * @param option The setting to get.
	 * @return The ArrayEntry.
	 */
	static ArrayEntry* getEntry(String option);

	/**
	 * Sets the value of the given option name, to the given value, provided it is a valid value for that option.
	 * @param option The setting to edit.
	 * @param value The value to change to.
	 */
	static void set(String option, Object* value);

	/**
	 * Sets the index of the value of the given option, provided it is a valid index.
	 * @param option The setting to edit.
	 * @param idx Index to select.
	 */
	static void setIdx(String option, int idx);

private:
	/**
	 * Gets the refresh rate of the default monitor.
	 * Safely handles headless environments (if that were to happen for some reason).
	 * @return The refresh rate if successful. 60 if not.
	 */
	static int getDefaultRefreshRate();

public:
	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft

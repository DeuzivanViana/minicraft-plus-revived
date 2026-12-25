#pragma once

#include "minicraft/screen/Display.h"
#include "minicraft/screen/entry/SelectEntry.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Achievement;
class Action;
class InputHandler;
class ListEntry;
class Screen;

class AchievementsDisplay : public Display {
public:
	class CustomSelectEntry;

private:
	static HashMap<String, Achievement*>* achievements;
	static Achievement* selectedAchievement;
	static int achievementScore;

public:
	AchievementsDisplay();
	void init(Display* parent) override;
	void onExit() override;
	void tick(InputHandler* input) override;
	void render(Screen* screen) override;

	/**
	 * Use this to lock or unlock an achievement.
	 * @param id Achievement ID.
	 * @param unlocked Whether this achievement should be locked or unlocked.
	 * @return True if setting the achievement was successful.
	 */
	static bool setAchievement(String id, bool unlocked);
	static bool setAchievement(bool allowCreative, String id, bool unlocked);

private:
	static bool setAchievement(String id, bool unlocked, bool save, bool allowCreative);

public:
	/**
	 * Gets an array of all the unlocked achievements.
	 * @return A string array with each unlocked achievement's id in it.
	 */
	static Array<String> getUnlockedAchievements();
	/** All achievements by their ids. */
	static HashMap<String, Achievement*>* getAll() { return achievements; }
	static List<ListEntry*>* getAchievemensAsEntries();

	/**
	 * Unlocks a list of achievements.
	 * @param unlockedAchievements An array of all the achievements we want to load, ids.
	 */
	static void unlockAchievements(JSONArray* unlockedAchievements);

	/** Runs the static initializers of this class once. */
	static void initClass();

	class CustomSelectEntry : public SelectEntry {
		String id;

	public:
		CustomSelectEntry(String id, String text, Action* onSelect, bool localize);
		/**
		 * Change the color of the selection.
		 */
		int getColor(bool isSelected) override;
	};
};

} // namespace minicraft

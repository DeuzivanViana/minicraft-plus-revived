#pragma once

#include "minicraft/core/Game.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Action;

class World : public Game {
	World();

public:
	static Array<int>
		idxToDepth; /// This is to map the level depths to each level's index in Game's levels array. This must ALWAYS be the same length as the levels array, of course.
	static int minLevelDepth;
	static int maxLevelDepth;
	static int worldSize;          // The size of the world
	static int playerDeadTime;     // The time after you die before the dead menu shows up.
	static int pendingLevelChange; // Used to determine if the player should change levels or not.

private:
	static int64_t seed;
	static Random* random;

public:
	static Action*
		onChangeAction; // Allows action to be stored during a change schedule that should only occur once the screen is blacked out.

private:
	static int64_t lastWorldExitTime;  // When the world exited.
	static int64_t lastWorldEnterTime; // When the world entered.

public:
	/**
	 * This is for a contained way to find the index in the levels array of a level, based on it's depth. This is also helpful because add a new level in the future could change this.
	 */
	static int lvlIdx(int depth);

	/**
	 * This method is used when respawning, and by initWorld to reset the vars. It does not generate any new terrain.
	 */
	static void resetGame();
	static void resetGame(bool keepPlayer);

	/**
	 * This method is used to create a brand new world, or to load an existing one from a file.
	 * For the loading screen updates to work, it it assumed that *this* is called by a thread *other* than the one rendering the current *menu*.
	 **/
	static void initWorld();
	static int64_t getWorldSeed();
	static void setWorldSeed(int64_t seed);

	/**
	 * This method is called when you interact with stairs, this will give you the transition effect. While changeLevel(int) just changes the level.
	 */
	static void scheduleLevelChange(int dir);
	static void scheduleLevelChange(int dir, Action* changeAction);

	/**
	 * This method changes the level that the player is currently on.
	 * It takes 1 integer variable, which is used to tell the game which direction to go.
	 * For example, 'changeLevel(1)' will make you go up a level,
	 * while 'changeLevel(-1)' will make you go down a level.
	 */
	static void changeLevel(int dir);

	/**
	 * Called when the world exits.
	 */
	static void onWorldExits();
	static int64_t getLastWorldExitTime();
	static int64_t getLastWorldEnterTime();

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft

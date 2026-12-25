#pragma once

#include "minicraft/core/Game.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Updater : public Game {
public:
	class Time;

private:
	Updater();

public:
	// TIME AND TICKS
	static constexpr int normSpeed = 60;                        // Measured in ticks / second.
	static float gamespeed;                                     // Measured in MULTIPLES OF NORMSPEED.
	static bool paused;                                         // If the game is paused.
	static int tickCount;                                       // The number of ticks since the beginning of the game day.
	static int time;                                            // Facilites time of day / sunlight.
	static constexpr int dayLength = 64800;                     // This value determines how long one game day is.
	static constexpr int sleepEndTime = Updater::dayLength / 8; // This value determines when the player "wakes up" in the morning.
	static constexpr int sleepStartTime =
		Updater::dayLength / 2 + Updater::dayLength / 8; // This value determines when the player allowed to sleep.
	//public static int noon = 32400; // This value determines when the sky switches from getting lighter to getting darker.
	static int gameTime;  // This stores the total time (number of ticks) you've been playing your
	static bool pastDay1; // Used to prevent mob spawn on surface on day 1.
	static int scoreTime; // Time remaining for score mode

	/**
	 * Indicates if FullScreen Mode has been toggled.
	 */
	static bool FULLSCREEN;

	// AUTOSAVE AND NOTIFICATIONS
	static bool updateNoteTick;
	static int notetick; // "note"= notifications.

private:
	static constexpr int astime = 7200; // tands for Auto-Save Time (interval)

public:
	static int dayRest;      // The part of a tick of the day that is left after the rule of a mod, in percent of the original game
	static int asTick;       // The time interval between autosaves.
	static int unsavedTicks; // How long the world went on since it was saved.
	static bool saving;      // If the game is performing a save.
	static int savecooldown; // Prevents saving many times too fast, I think.
	static int screenshot;   // Counter for screenshot queries.
	class Time : public Enum {
	public:
		/** The ordinals of the constants, to be used in switch statements. */
		enum Ordinal {
			ORD_Morning,
			ORD_Day,
			ORD_Evening,
			ORD_Night,
		};

		static Time* Morning;
		static Time* Day;
		static Time* Evening;
		static Time* Night;

		static Array<Time*> values();
		static Time* valueOf(String name);

		int tickTime = 0;
		Time(String enumName, int enumOrdinal, int ticks);

		/** Runs the static initializers of this class once. */
		static void initClass();
	};

	static void updateFullscreen();

	// VERY IMPORTANT METHOD!! Makes everything keep happening.
	// In the end, calls menu.tick() if there's a menu, or level.tick() if no menu.
	static void tick();
	/** Opens and closes the displays that were asked for since the last tick. */
	static void updateDisplays();
	/** Opens the display of a player who died or uses stairs. */
	static void openPlayerDisplays();

	// This is the proper way to change the tickCount.
	static void setTime(int ticks);

	// This is the proper way to change the time of day.
	static void changeTimeOfDay(Updater::Time* t);

	// This one works too.
	static void changeTimeOfDay(int t);
	static Updater::Time* getTime();

	/**
	 * This adds a notification to all player games.
	 */
	static void notifyAll(String msg);
	static void notifyAll(String msg, int notetick);
};

} // namespace minicraft

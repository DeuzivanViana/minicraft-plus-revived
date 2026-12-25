#pragma once

#include "minicraft/mod/ModCreature.h"
#include "minicraft/mod/ModTile.h"

namespace minicraft {

class ContentMod;
class JsonReader;

/**
 * Creatures that come in waves around the players of a level, described in `events.json`. There is at most one at a time.
 * It belongs to the open world and is over when the world is closed.
 */
class ModEvent : public Object {
public:
	static constexpr int MAX_EVENTS = 100, MAX_WAVES = 20, MAX_WAVE_SIZE = 60;

	struct Group {
		ModCreature::Kind* kind = nullptr;
		int count = 0;
	};

	class Kind : public Object {
	public:
		String name;
		int level = 0;
		String time = nullptr; // When it can start by itself. Null: only scripts start it.
		int chance = 0, seconds = 0;
		Array<Array<Group>> waves;
		Array<ModTile::Drop> prize;

		static Kind* read(JsonReader* entry, String fullName, ContentMod* mod);
	};

private:
	Kind* kind;
	Level* level;
	int wave = 0, ticksLeft, pause = 0, absence = 0;
	ArrayList<ModCreature::Kind*>* waiting = new ArrayList<ModCreature::Kind*>(); // Those of this wave that are still to come
	ArrayList<ModCreature*>* creatures = new ArrayList<ModCreature*>();

	ModEvent(Kind* kind, Level* level);
	void startWave();
	/** Lets the next creature appear near a player, if there is room. */
	void spawn();
	void givePrize();
	void tickWave();
	void end(bool won);

public:
	Kind* getKind() { return kind; }
	int getWave() { return wave + 1; }
	int getSecondsLeft() { return ticksLeft / 60; }
	/** The creatures of this wave that are alive or still to come. */
	int getCreaturesLeft();
	int getPercentLeft();
	/** For the bar on the screen */
	String getTitle();
	Level* getLevel() { return level; }

	static void add(Kind* kind);
	static void removeMods();
	/** The world was closed. */
	static void forgetWorld();
	/** Has to be called in each tick in which the world goes on. */
	static void tick();
	/** The event that goes on, or null. */
	static ModEvent* getCurrent();
	/** Returns false if there is already one, or nobody is in the level. */
	static bool start(Kind* kind);
	/** Ends the current event, which is lost. */
	static void stop();
};

} // namespace minicraft

#pragma once

#include "minicraft/entity/Entity.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class ObsidianKnight;
class Screen;

class FireSpark : public Entity {
	static SpriteLinker::LinkedSprite* sprite;
	int lifeTime = 0; // How much time until the spark disappears
	double xa = 0;    // The x and y velocities
	double ya = 0;    // The x and y velocities
	double xx = 0;    // The x and y positions
	double yy = 0;    // The x and y positions
	int time = 0;     // The amount of time that has passed
	int stoppedTime = 0;
	bool stopped = false;
	ObsidianKnight* owner = nullptr; // The Obsidian Knight that created this spark

public:
	/**
	 * Creates a new spark. Owner is the Obsidian Knight which is spawning this spark.
	 * @param owner The Obsidian Knight spawning the spark.
	 * @param xa X velocity.
	 * @param ya Y velocity.
	 */
	FireSpark(ObsidianKnight* owner, double xa, double ya);
	void tick() override;
	bool move();

	/**
	 * Can this entity block you? Nope.
	 */
	bool isSolid() override;
	void render(Screen* screen) override;

	/**
	 * Returns the owners id as a string.
	 * @return the owners id as a string.
	 */
	String getData();
	using Entity::move;

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft

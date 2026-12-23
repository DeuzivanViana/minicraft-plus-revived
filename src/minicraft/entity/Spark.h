#pragma once

#include "minicraft/entity/Entity.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class AirWizard;
class Screen;

class Spark : public Entity {
	int lifeTime = 0; // How much time until the spark disappears
	double xa = 0;
	double ya = 0;              // The x and y acceleration
	double xx = 0;              // The x and y positions
	double yy = 0;              // The x and y positions
	int time = 0;               // The amount of time that has passed
	AirWizard* owner = nullptr; // The AirWizard that created this spark
	SpriteLinker::LinkedSprite* sprite = nullptr;

public:
	/**
	 * Creates a new spark. Owner is the AirWizard which is spawning this spark.
	 * @param owner The AirWizard spawning the spark.
	 * @param xa X velocity.
	 * @param ya Y velocity.
	 */
	Spark(AirWizard* owner, double xa, double ya);
	void tick() override;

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
};

} // namespace minicraft

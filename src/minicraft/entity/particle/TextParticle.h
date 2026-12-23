#pragma once

#include "minicraft/entity/particle/Particle.h"
#include "runtime/Runtime.h"

namespace minicraft {

class FontStyle;
class Screen;

class TextParticle : public Particle {
	String msg;    // Message of the text particle
	double xa = 0; // x, y, z acceleration
	double ya = 0; // x, y, z acceleration
	double za = 0; // x, y, z acceleration
	double xx = 0; // x, y, z coordinates
	double yy = 0; // x, y, z coordinates
	double zz = 0; // x, y, z coordinates
	FontStyle* style = nullptr;

public:
	/**
	 * Creates a text particle which shows a message on the screen.
	 * @param msg Message to display
	 * @param x X map position
	 * @param y Y map position
	 * @param col Text color
	 */
	TextParticle(String msg, int x, int y, int col);
	void tick() override;
	void render(Screen* screen) override;

	/**
	 * Returns the message and color divied by the character :.
	 * @return string representation of the particle
	 */
	String getData();
};

} // namespace minicraft

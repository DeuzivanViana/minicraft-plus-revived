#pragma once

#include "minicraft/gfx/Sprite.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "platform/Platform.h"
#include "runtime/Runtime.h"

namespace minicraft {

class MinicraftImage;
class Point;

class Screen : public Object {
public:
	class Rendering;
	class ClearRendering;
	class SolidClearRendering;
	class PlainClearRendering;
	class SpriteRendering;
	class FillRectRendering;
	class DrawRectRendering;
	class DrawLineRendering;
	class DrawLineSpecialRendering;
	class OverlayRendering;
	class LightOverlay;

	static int w; // Width of the screen
	static int h; // Height of the screen
	static Point* center;

private:
	static constexpr int MAXDARK = 128;

	/// x and y offset of screen:
	int xOffset = 0;
	int yOffset = 0;
	int origin = 0; // Where the drawing area starts, for displays that are narrower than the image

	// Used for mirroring an image:
	static constexpr int BIT_MIRROR_X = 0x01; // Written in hexadecimal; binary: 01
	static constexpr int BIT_MIRROR_Y = 0x02; // Binary: 10
	platform::Image* image = nullptr;
	Array<int> pixels;
	ArrayDeque<Screen::Rendering*>* renderings = nullptr;
	Screen::LightOverlay* lightOverlay = nullptr;
	Screen::ClearRendering* lastClearRendering = nullptr;

public:
	// Outdated Information:
	// Since each sheet is 256x256 pixels, each one has 1024 8x8 "tiles"
	// So 0 is the start of the item sheet 1024 the start of the tile sheet, 2048 the start of the entity sheet,
	// And 3072 the start of the gui sheet
	explicit Screen(platform::Image* image);
	class Rendering : public Interface {
	public:
		/** Invoked by `Renderer#render()`. */
		virtual void render(platform::Image* target) = 0;

		/** Implements this interface by calling a lambda. */
		template <class F, class Base = Rendering> class Lambda : public Base {
			F function;

		public:
			explicit Lambda(F function) : function(function) {}
			void render(platform::Image* target) override { return function(target); }
		};
	};

private:
	void queue(Screen::Rendering* rendering);

public:
	class ClearRendering : public Object, public Screen::Rendering {};

	class SolidClearRendering : public Screen::ClearRendering {
		int color = 0;

	public:
		explicit SolidClearRendering(int color);
		void render(platform::Image* target) override;
	};

	class PlainClearRendering : public Screen::ClearRendering {
	public:
		void render(platform::Image* target) override;
	};

	class SpriteRendering : public Object, public Screen::Rendering {
		Screen* outer;
		int xp = 0;
		int yp = 0;
		int xt = 0;
		int yt = 0;
		int tw = 0;
		int th = 0;
		int mirrors = 0;
		int whiteTint = 0;
		int color = 0;
		bool fullBright = false;
		MinicraftImage* sheet = nullptr;

	public:
		SpriteRendering(Screen* outer, int xp, int yp, int xt, int yt, int tw, int th, int mirrors, int whiteTint, bool fullBright,
			int color, MinicraftImage* sheet);
		void render(platform::Image* target) override;
	};

	class FillRectRendering : public Object, public Screen::Rendering {
		int xp = 0;
		int yp = 0;
		int w = 0;
		int h = 0;
		int color = 0;

	public:
		FillRectRendering(int xp, int yp, int w, int h, int color);
		void render(platform::Image* target) override;
	};

	class DrawRectRendering : public Object, public Screen::Rendering {
		int xp = 0;
		int yp = 0;
		int w = 0;
		int h = 0;
		int color = 0;

	public:
		DrawRectRendering(int xp, int yp, int w, int h, int color);
		void render(platform::Image* target) override;
	};

	class DrawLineRendering : public Object, public Screen::Rendering {
		int x0 = 0;
		int y0 = 0;
		int x1 = 0;
		int y1 = 0;
		int color = 0;

	public:
		DrawLineRendering(int x0, int y0, int x1, int y1, int color);
		void render(platform::Image* target) override;
	};

	/** Placeholder way, for Sign cursor rendering */
	class DrawLineSpecialRendering : public Object, public Screen::Rendering {
		Screen* outer;
		int x0 = 0;
		int y0 = 0;
		int l = 0;
		int axis = 0; // 0: x-axis; 1: Y-axis

	public:
		DrawLineSpecialRendering(Screen* outer, int x0, int y0, int l, int axis);
		void render(platform::Image* target) override;
	};

	class OverlayRendering : public Object, public Screen::Rendering {
		Screen* outer;
		int currentLevel = 0;
		int xa = 0;
		int ya = 0;
		double darkFactor = 0;

	public:
		OverlayRendering(Screen* outer, int currentLevel, int xa, int ya, double darkFactor);
		void render(platform::Image* target) override;
	};

	/**
	 * Clears all the colors on the screen
	 */
	void clear(int color);

private:
	void queueClearRendering(Screen::ClearRendering* clearRendering);

public:
	void flush();
	/** Draws a finished picture that is as high as the screen, in the middle of the whole image. */
	void drawPicture(Array<int> picture, int width);
	void render(int xp, int yp, int xt, int yt, int bits, MinicraftImage* sheet);
	void render(int xp, int yp, int xt, int yt, int bits, MinicraftImage* sheet, int whiteTint);

	/**
	 * This method takes care of assigning the correct spritesheet to assign to the sheet variable
	 **/
	void render(int xp, int yp, int xt, int yt, int bits, MinicraftImage* sheet, int whiteTint, bool fullbright);
	void render(int xp, int yp, SpriteLinker::LinkedSprite* sprite);
	void render(int xp, int yp, Sprite* sprite);
	void render(int xp, int yp, Sprite* sprite, bool fullbright);
	void render(int xp, int yp, Sprite* sprite, int mirror, bool fullbright);
	void render(int xp, int yp, Sprite* sprite, int mirror, bool fullbright, int color);
	void render(int xp, int yp, Sprite::Px* pixel);
	void render(int xp, int yp, Sprite::Px* pixel, int whiteTint);
	void render(int xp, int yp, Sprite::Px* pixel, int mirror, int whiteTint);
	void render(int xp, int yp, Sprite::Px* pixel, int mirror, int whiteTint, bool fullbright);
	void render(int xp, int yp, Sprite::Px* pixel, int mirror, int whiteTint, bool fullbright, int color);

	/**
	 * Renders an object from the sprite sheet based on screen coordinates, tile (SpriteSheet location), colors, and bits (for mirroring). I believe that xp and yp refer to the desired position of the upper-left-most pixel.
	 */
	virtual void render(int xp, int yp, int xt, int yt, int bits, MinicraftImage* sheet, int whiteTint, bool fullbright, int color);
	void render(int xp, int yp, int xt, int yt, int tw, int th, MinicraftImage* sheet);
	void render(int xp, int yp, int xt, int yt, int tw, int th, MinicraftImage* sheet, int mirrors);
	void render(int xp, int yp, int xt, int yt, int tw, int th, MinicraftImage* sheet, int mirrors, int whiteTint);
	void render(int xp, int yp, int xt, int yt, int tw, int th, MinicraftImage* sheet, int mirrors, int whiteTint, bool fullbright);
	// Any single pixel from the image can be rendered using this method.
	void render(
		int xp, int yp, int xt, int yt, int tw, int th, MinicraftImage* sheet, int mirrors, int whiteTint, bool fullBright, int color);
	void fillRect(int xp, int yp, int w, int h, int color);
	void drawRect(int xp, int yp, int w, int h, int color);
	/** Like `fillRect`, but what was there stays visible as far as the opacity from 0 to 1 allows. */
	void blendRect(int xp, int yp, int w, int h, int color, float opacity);

	/**
	 * Draw a straight line along an axis.
	 * @param axis The axis to draw along: `0` for x-axis; `1` for y-axis
	 * @param l The length of the line
	 */
	void drawAxisLine(int xp, int yp, int axis, int l, int color);
	void drawLine(int x0, int y0, int x1, int y1, int color);

	/** Placeholder line drawing method specialized for sign cursor drawing */
	void drawLineSpecial(int x0, int y0, int axis, int l);

	/**
	 * Sets the offset of the screen
	 */
	void setOffset(int xOffset, int yOffset);

	/** Uses only a part of the width for what is drawn from now on, so that it looks the same on wider screens. */
	void setArea(int left, int width);

	/* Used for the scattered dots at the edge of the light radius underground.

	These values represent the minimum light level, on a scale from 0 to 25 (255/10), 0 being no light, 25 being full light (which will be portrayed as transparent on the overlay lightScreen pixels) that a pixel must have in order to remain lit (not black).
	each row and column is repeated every 4 pixels in the proper direction, so the pixel lightness minimum varies. It's highly worth note that, as the rows progress and loop, there's two sets or rows (1,4 and 2,3) whose values in the same column add to 15. The exact same is true for columns (sets are also 1,4 and 2,3), execpt the sums of values in the same row and set differ for each row: 10, 18, 12, 20. Which... themselves... are another set... adding to 30... which makes sense, sort of, since each column totals 15+15=30.
	In the end, "every other every row", will need, for example in column 1, 15 light to be lit, then 0 light to be lit, then 12 light to be lit, then 3 light to be lit. So, the pixels of lower light levels will generally be lit every other pixel, while the brighter ones appear more often. The reason for the variance in values is to provide EVERY number between 0 and 15, so that all possible light levels (below 16) are represented fittingly with their own pattern of lit and not lit.
	16 is the minimum pixel lighness required to ensure that the pixel will always remain lit.
	 */

	/**
	 * Overlays the screen with pixels
	 */
	void overlay(int currentLevel, int xa, int ya);
	void renderLight(int x, int y, int r);
	class LightOverlay : public Object {
		static Array<int> dither;

	public:
		Array<float> graFractions;
		Array<int> graAlphas;
		platform::Image* buffer = nullptr;
		platform::Image* overlay = nullptr;
		Array<int> olPixels;
		int width, height;
		HashMap<Point*, Integer>* lights = nullptr;
		LightOverlay(int width, int height);

		/**
		 * Gets the overlay light darkness opacity instantly.
		 * @param currentLevel the current level index of the target
		 * @param darkFactor the tint factor to darken, from `1` to `128`
		 * @return opacity of darkness from `0` to `1`
		 */
		double getOverlayOpacity(int currentLevel, double darkFactor);
		void renderLight(int x, int y, int r);

	private:
		static bool allTrue(Array<bool> values);

	public:
		platform::Image* render(int xa, int ya);

		/** Runs the static initializers of this class once. */
		static void initClass();
	};

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft

#pragma once

#include "minicraft/gfx/SpriteLinker.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Level;
class Screen;
class Tile;

/**
 * This is not applicable for mob sprite animations. Only for generic sprite animations.
 */
class SpriteAnimation : public Object {
public:
	class TileConnectionChecker;

private:
	static ArrayList<SpriteAnimation*>* spriteAnimations;
	static HashMap<String, SpriteLinker::SpriteMeta*>* metas;

public:
	static void setMetadata(String key, SpriteLinker::SpriteMeta* meta);
	static void resetMetadata();
	static SpriteLinker::SpriteMeta* getMetadata(String key);

	/**
	 * Refreshing all currently registered animations.
	 */
	static void refreshAnimations();

private:
	Array<SpriteLinker::LinkedSprite*> animations;
	SpriteLinker::SpriteMeta* metadata = nullptr; // The metadata of the sprite sheet.
	int frame = 0;                                // The current frame of the animation.
	int frametick = 0;                            // The current tick of the current frame. It would be always 0 if no animation.
	int lastTick = 0;                             // The last tick gained from the updater.
	int64_t lastMillis = 0;                       // The last timestamp rendered.
	bool destoryed = false;                       // Whether this instance is still registered.

	// Border settings.
	SpriteLinker::LinkedSprite* border = nullptr;
	SpriteLinker::LinkedSprite* corner = nullptr;
	SpriteAnimation::TileConnectionChecker* connectionChecker = nullptr;
	bool singletonWithConnective = false;

	// Refreshing only data.
	SpriteLinker::SpriteType* type = nullptr;
	String key;

public:
	/**
	 * Constructing animations with the provided key. The meta is given by default.
	 * @param type The sprite category.
	 * @param key The sprite resource key.
	 */
	SpriteAnimation(SpriteLinker::SpriteType* type, String key);

	/**
	 * Constructing animations with the provided metadata and key. It should already be validated.
	 * @param meta The metadata of the sprite sheet.
	 * @param type The sprite category.
	 * @param key The sprite resource key.
	 */
	SpriteAnimation(SpriteLinker::SpriteMeta* meta, SpriteLinker::SpriteType* type, String key);
	class TileConnectionChecker : public Interface {
	public:
		virtual bool check(Level* level, int x, int y, Tile* tile, bool side) = 0;

		/** Implements this interface by calling a lambda. */
		template <class F, class Base = TileConnectionChecker> class Lambda : public Base {
			F function;

		public:
			explicit Lambda(F function) : function(function) {}
			bool check(Level* level, int x, int y, Tile* tile, bool side) override { return function(level, x, y, tile, side); }
		};
	};

	/**
	 * Setting the tile class of this animation used for tile connector rendering.
	 * @param connectionChecker The tile connection checker.
	 * @return The instance itself.
	 */
	SpriteAnimation* setConnectionChecker(SpriteAnimation::TileConnectionChecker* connectionChecker);

	/**
	 * Setting if the singleton sprite is used for other tile connective rendering.
	 * @param connective If used for connective rendering.
	 * @return The instance itself.
	 */
	SpriteAnimation* setSingletonWithConnective(bool connective);

	/**
	 * Setting the color of all animation frames.
	 * @param color The color of sprite.
	 * @return The instance itself.
	 */
	SpriteAnimation* setColor(int color);

	/**
	 * Setting the color of the specific animation frame.
	 * @param frame The specific frame.
	 * @param color The color of sprite.
	 * @return The instance itself.
	 */
	SpriteAnimation* setColor(int frame, int color);

	/**
	 * Setting the mirror of all animation frames.
	 * @param mirror The mirror of sprite/
	 * @return The instance itself.
	 */
	SpriteAnimation* setMirror(int mirror);

	/**
	 * Setting the mirror of the specific animation frame.
	 * @param frame The specific frame.
	 * @param mirror The mirror of sprite.
	 * @return The instance itself.
	 */
	SpriteAnimation* setMirror(int frame, int mirror);

	/**
	 * Setting the sprite sheet mirror of all frames.
	 * @param mirror The mirror of sprite sheet.
	 * @return The instance itself.
	 */
	SpriteAnimation* setSpriteMirror(int mirror);

	/**
	 * Getting the current frame of animation.
	 * @return The current frame sprite.
	 */
	SpriteLinker::LinkedSprite* getCurrentFrame();

	/**
	 * Getting the specific frame of animation.
	 * @param frame The specific frame.
	 * @return The frame sprite.
	 */
	SpriteLinker::LinkedSprite* getFrame(int frame);

	/**
	 * Rendering the animation on the screen.
	 * @param screen The screen instance.
	 * @param level The level for rendering.
	 * @param x The x coordinate level tile.
	 * @param y The y coordinate level tile.
	 */
	void render(Screen* screen, Level* level, int x, int y);

	/**
	 * Refreshing the animation data for this instance.
	 */
	void refreshAnimation(SpriteLinker::SpriteMeta* metadata);
	void destroy();
	bool isDestroyed();

	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft

#pragma once

#include "runtime/Runtime.h"

namespace minicraft {

class MinicraftImage;
class Sprite;

class SpriteLinker : public Object {
public:
	class SpriteMeta;
	class SpriteType;
	class LinkedSprite;

	SpriteLinker();

private:
	/**
	 * Buffering SpriteSheet for caching.
	 */
	HashMap<String, MinicraftImage*>* entitySheets = nullptr;
	/**
	 * Buffering SpriteSheet for caching.
	 */
	HashMap<String, MinicraftImage*>* guiSheets = nullptr;
	/**
	 * Buffering SpriteSheet for caching.
	 */
	HashMap<String, MinicraftImage*>* itemSheets = nullptr;
	/**
	 * Buffering SpriteSheet for caching.
	 */
	HashMap<String, MinicraftImage*>* tileSheets = nullptr;

	/**
	 * Storing all exist in-used LinkedSprite.
	 */
	ArrayList<SpriteLinker::LinkedSprite*>* linkedSheets = nullptr;

public:
	/**
	 * Clearing all Sprite buffers for the upcoming resource pack application.
	 */
	void resetSprites();

	/**
	 * The safe size check which will be required for the higher resolution sprites must be used
	 * before this method invoked. But in new rendering engine.
	 * @param t The sheet type.
	 * @param key The sheet key.
	 * @param spriteSheet The sheet.
	 */
	void setSprite(SpriteLinker::SpriteType* t, String key, MinicraftImage* spriteSheet);

	/**
	 * Getting the sprite sheet with the category and key.
	 * @param t The sprite category
	 * @param key The resource key.
	 * @return The sprite sheet. <code>null</code> if not found.
	 */
	MinicraftImage* getSheet(SpriteLinker::SpriteType* t, String key);

	/** Returns the keys of all loaded sheets of a type. */
	ArrayList<String>* getSheetKeys(SpriteLinker::SpriteType* t);

	/**
	 * Cleaing all skin sheets in entity sheets.
	 */
	void clearSkins();

	/**
	 * Setting the skin in entity sheet.
	 * @param key The key of the sheet.
	 * @param spriteSheet The sheet to be added.
	 */
	void setSkin(String key, MinicraftImage* spriteSheet);

	/**
	 * Getting the missing texture texture with the specific sprite type.
	 * @param type The sprite category.
	 * @return The missing texture or null if invalid sprite type.
	 */
	static SpriteLinker::LinkedSprite* missingTexture(SpriteLinker::SpriteType* type);

	/**
	 * Getting the sheet of missing texture with the specific sprite type.
	 * @param type The sprite category.
	 * @return Ths missing texture sprite sheet or null if invalid sprite type.
	 */
	MinicraftImage* missingSheet(SpriteLinker::SpriteType* type);

	/**
	 * Updating all existing LinkedSheet for resource pack application.
	 */
	void updateLinkedSheets();
	/** Forgets the sheets of mods, whose keys have a slash, and the sprites that use them. */
	void removeMods();

	/**
	 * The metadata of the sprite sheet.
	 */
	class SpriteMeta : public Object {
	public:
		/**
		 * The sprite animation configuration.
		 */
		int frames = 1; // Minimum with 1.
		/**
		 * The sprite animation configuration.
		 */
		int frametime = 0;
		/**
		 * The sprite connector configuration.
		 */
		String border = nullptr;
		/**
		 * The sprite connector configuration.
		 */
		String corner = nullptr;
	};

	/**
	 * The sprite categories in the image resources. TODO Removed for the new save system
	 */
	class SpriteType : public Enum {
	public:
		/** The ordinals of the constants, to be used in switch statements. */
		enum Ordinal {
			ORD_Item,
			ORD_Gui,
			ORD_Tile,
			ORD_Entity,
		};

		static SpriteType* Item;
		static SpriteType* Gui;
		static SpriteType* Tile;
		static SpriteType* Entity;

		static Array<SpriteType*> values();
		static SpriteType* valueOf(String name);

		SpriteType(String enumName, int enumOrdinal);

		/** Runs the static initializers of this class once. */
		static void initClass();
	};

	/**
	 * Linking the LinkedSprite into specific sheet map. This should only be used by `LinkedSprite`.
	 * @param sheet The sprite to be linked.
	 * @param type The sprite type to be linked.
	 */
	void linkSpriteSheet(SpriteLinker::LinkedSprite* sheet, SpriteLinker::SpriteType* type);

	/**
	 * A sprite collector with resource collector.
	 */
	class LinkedSprite : public Object {
		String key; // The resource key.

		/**
		 * The sprite configuration.
		 */
		int x = 0;

		/**
		 * The sprite configuration.
		 */
		int y = 0;

		/**
		 * The sprite configuration.
		 */
		int w = 0;

		/**
		 * The sprite configuration.
		 */
		int h = 0;

		/**
		 * The sprite configuration.
		 */
		int color = -1;

		/**
		 * The sprite configuration.
		 */
		int mirror = 0;

		/**
		 * The sprite configuration.
		 */
		int flip = 0;

	public:
		// Sprite data.
		HashMap<String, MinicraftImage*>* linkedMap = nullptr;

	private:
		SpriteLinker::SpriteType* spriteType = nullptr;
		Sprite* sprite = nullptr;
		bool destoryed = false; // It is not linked when destoryed.
		bool reloaded = false;  // Whether the sprite is reloaded.

	public:
		/**
		 * Create new LinkedSprite for the specific category and resource key.
		 * @param t The category of the sprite.
		 * @param key The resource key of the sprite.
		 */
		LinkedSprite(SpriteLinker::SpriteType* t, String key);
		/** Whether it uses the sheet of a mod. */
		bool isFromMod() { return key.contains(u"/"_s); }

		/**
		 * Getting the sprite sheet of the linked sprite.
		 * @return The current linked sprite.
		 */
		MinicraftImage* getSheet();

		/**
		 * Setting the sprite size.
		 * @param w The sprite width.
		 * @param h The sprite height
		 * @return The instance itself.
		 */
		SpriteLinker::LinkedSprite* setSpriteSize(int w, int h);

		/**
		 * Setting the sprite position.
		 * @param x The x position of the sprite.
		 * @param y The y position of the sprite.
		 * @return The instance itself.
		 */
		SpriteLinker::LinkedSprite* setSpritePos(int x, int y);

		/**
		 * Setting the sprite position and size.
		 * @param x The x position of the sprite.
		 * @param y The y position of the sprite.
		 * @param w The sprite width.
		 * @param h The sprite height
		 * @return The instance itself.
		 */
		SpriteLinker::LinkedSprite* setSpriteDim(int x, int y, int w, int h);

		/**
		 * Setting the white tint.
		 * @param color The color of the white tint.
		 * @return The instance itself.
		 */
		SpriteLinker::LinkedSprite* setColor(int color);

		/**
		 * Setting the mirror of the sprite.
		 * @param mirror The mirror of the sprite.
		 * @return The instance itself.
		 */
		SpriteLinker::LinkedSprite* setMirror(int mirror);

		/**
		 * Setting the flip of the sprite sheet.
		 * @param flip The mirror of the sprite sheet.
		 * @return The instance itself.
		 */
		SpriteLinker::LinkedSprite* setFlip(int flip);

		/**
		 * Getting the sprite with the configuration.
		 * @return The generated sprite.
		 */
		Sprite* getSprite();

		/**
		 * Requiring the sprite to be reloaded when the next time generated.
		 */
		void reload();

	private:
		/**
		 * Reloading the sprite with the configuration.
		 */
		void reloadSprite();

	public:
		/**
		 * Unlink this LinkedSprite from SpriteLinker.
		 */
		void destroy();

		/**
		 * If this LinkedSprite is unlinked from SpriteLinker.
		 */
		bool isDestroyed();
	};
};

} // namespace minicraft

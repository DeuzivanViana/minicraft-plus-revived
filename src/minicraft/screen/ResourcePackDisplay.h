#pragma once

#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/Menu.h"
#include "minicraft/screen/entry/SelectEntry.h"
#include "platform/Platform.h"
#include "runtime/Runtime.h"

namespace minicraft {

class TouchAction;
class Action;
class InputHandler;
class ListEntry;
class MinicraftImage;
class Screen;

class ResourcePackDisplay : public Display {
public:
	class WatcherThread;
	class ResourcePack;
	class CustomSelectEntry;

private:
	/* Resource Pack
	 * Current complete structure of resource packs:
	 * <root>
	 * 	├──	pack.json
	 * 	├──	pack.png
	 * 	└──	assets TODO Restructure the structure with the new IDS later
	 * 		├──	books
	 * 		│	└──	<name>.txt
	 * 		├──	localization
	 * 		│	└──	<locale>.json
	 * 		├──	sound
	 * 		│	└──	<name>.wav
	 * 		└──	textures
	 * 			├──	entity
	 * 			│	└──	<entity_name>.png
	 * 			├──	item
	 * 			│	└──	<item_name>.png
	 * 			├──	tile
	 * 			│	├──	<tile_name>.png
	 * 			│	└──	[<tile_name>.png.json]
	 * 			└──	gui
	 * 				├──	font.png
	 * 				├──	hud.png
	 * 				└──	title.png
	 *
	 * pack.json
	 * 	├──	(name) String
	 * 	├──	(description) String
	 * 	├──	pack_format int
	 * 	└──	(language object)
	 * 		└──	<locale>
	 * 			├──	name String
	 * 			└──	region String
	 */
	static ArrayList<ResourcePackDisplay::ResourcePack*>* resourcePacks; // List of all packs, in order of loading priority
	static File* FOLDER_LOCATION;
	static constexpr int VERSION = 1;
	static ResourcePackDisplay::ResourcePack* defaultPack; // Used to check if the resource pack default.
	static MinicraftImage* defaultLogo;
	static constexpr int padding = 10;
	ResourcePackDisplay::WatcherThread* fileWatcher = nullptr;
	ArrayList<ListEntry*>* entries = nullptr;
	ArrayList<ListEntry*>* toggleIndicators = nullptr;
	Menu::Builder* builder = nullptr;
	Menu::Builder* indicatorsBuilder = nullptr;
	bool changed = false;

public:
	/**
	 * Initializing the Display.
	 */
	ResourcePackDisplay();
	void onSelectionChange(int oldSel, int newSel) override;

private:
	/**
	 * Reloading the entries to refresh the current pack list.
	 */
	void reloadEntries();

	/**
	 * Applying the reloaded entries into the display.
	 */
	void refreshEntries();

public:
	/**
	 * Watching the directory changes. Allowing hot-loading.
	 */
	class WatcherThread : public Thread {
		ResourcePackDisplay* outer;
		platform::DirectoryWatcher* watcher = nullptr;
		bool running = true;

	public:
		explicit WatcherThread(ResourcePackDisplay* outer);
		void run() override;
		void close();
	};

	void onExit() override;
	void tick(InputHandler* input) override;
	Array<TouchAction*> getTouchActions() override;
	void render(Screen* screen) override;

	/**
	 * The object representation of resource pack.
	 */
	class ResourcePack : public Object {
	public:
		class FilesFilter;

		Path* packRoot = nullptr;

	private:
		/**
		 * 0 - before 2.2.0; 1 - 2.2.0-latest
		 */
		int packFormat = 0; // The pack format of the pack.

	public:
		String name;                    // The name of the pack.
		String description;             // The description of the pack.
		MinicraftImage* logo = nullptr; // The logo of the pack.

	private:
		bool enabled = false;
		bool locked = false;
		bool opened = false;                  // If the zip file stream is opened.
		platform::ZipFile* zipFile = nullptr; // The zip file stream.
		bool isZip = false;

	public:
		ResourcePack(Path* packRoot, int packFormat, String name, String desc);

		/**
		 * This does not include metadata refresh.
		 */
		void refreshPack();
		bool isEnabled();
		void lock();
		void enable();
		void toggle();

		/**
		 * Open the stream of the zip file.
		 * @return `true` if the stream has successfully been opened.
		 */
		bool openStream();

		/**
		 * Closing the stream of the zip file if opened.
		 */
		void close();

		/**
		 * Getting the stream by the path.
		 * @param path The path of the entry.
		 * @return The input stream of the specified entry.
		 * @throws IOException if an I/O error has occurred.
		 */
		platform::ByteStream* getResourceAsStream(String path);
		class FilesFilter : public Interface {
		public:
			virtual bool check(Path* path, bool isDir) = 0;

			/** Implements this interface by calling a lambda. */
			template <class F, class Base = FilesFilter> class Lambda : public Base {
				F function;

			public:
				explicit Lambda(F function) : function(function) {}
				bool check(Path* path, bool isDir) override { return function(path, isDir); }
			};
		};

		/**
		 * Getting the subfiles under the specified entry directrory.
		 * @param path The directory to be listed.
		 * @param filter The filter to be applied.
		 * @return The filtered (if any) subfile and subfolder list. Empty if not or invalid path.
		 */
		ArrayList<String>* getFiles(String path, ResourcePackDisplay::ResourcePack::FilesFilter* filter);
	};

	/**
	 * Reading the string from the input stream.
	 * @param in The input stream to be read.
	 * @return The returned string.
	 */
	static String readStringFromInputStream(platform::ByteStream* in);

	/**
	 * Construct a resource pack from a location, pack.json input stream, and default filename
	 * @param url The source location of the resource pack
	 * @param packMeta The input stream of a pack.json file
	 * @param filename The name to default to if no "name" key found in pack.json
	 */
	static ResourcePackDisplay::ResourcePack* loadPackFromStream(Path* url, platform::ByteStream* packMeta, String filename);

	/**
	 * Loading pack metadata of the pack.
	 * @param fileUrl The path of the pack.
	 * @return The loaded pack with metadata.
	 */
	static ResourcePackDisplay::ResourcePack* loadPackMetadata(Path* fileUrl);

	/**
	 * Intializing the packs from directory and loaded.
	 */
	static void initPacks();

private:
	/**
	 * Finding the pack by pack's file URL.
	 * @param url The url for query.
	 * @return The found resource pack. `null` if not found.
	 */
	static ResourcePackDisplay::ResourcePack* findPackByURL(Path* url);

	/**
	 * Refreshing the pack list by the urls.
	 * @param urls The packs' url to be refreshed.
	 */
	static void refreshResourcePacks(List<Path*>* urls);

public:
	/**
	 * Releasing the unloaded packs.
	 */
	static void releaseUnloadedPacks();

	/**
	 * Loading the resource packs when loading preferences. This should only be called by `minicraft.saveload.Load`.
	 * @param names The names of the packs.
	 */
	static void loadResourcePacks(Array<String> names);

	/**
	 * Getting the names of the loaded packs. This should only be called by `minicraft.saveload.Save`.
	 * @return The names of currently loaded packs.
	 */
	static ArrayList<String>* getLoadedPacks();

	/**
	 * Reloading all the resources with the currently packs to be loaded.
	 */
	static void reloadResources();

private:
	/**
	 * Loading the textures of the pack.
	 * @param pack The pack to be loaded.
	 * @throws IOException if I/O exception occurs.
	 */
	static void loadTextures(ResourcePackDisplay::ResourcePack* pack);

	/**
	 * Loading the categories of textures from the pack.
	 * @param pack The pack to be loaded.
	 * @param type The category of textures.
	 * @throws IOException if I/O exception occurs.
	 */
	static void loadTextures(ResourcePackDisplay::ResourcePack* pack, SpriteLinker::SpriteType* type);
	static void validateImageAsset(ResourcePackDisplay::ResourcePack* pack, String key, platform::Image* image);
	static void validateImageAsset(ResourcePackDisplay::ResourcePack* pack, String key, platform::Image* image, int width, int height);

	/**
	 * Loading localization from the pack.
	 * @param pack The pack to be loaded.
	 */
	static void loadLocalization(ResourcePackDisplay::ResourcePack* pack);

	/**
	 * Loading the books from the pack.
	 * @param pack The pack to be loaded.
	 */
	static void loadBooks(ResourcePackDisplay::ResourcePack* pack);

	/**
	 * Loading sounds from the pack.
	 * @param pack The pack to be loaded.
	 */
	static void loadSounds(ResourcePackDisplay::ResourcePack* pack);

public:
	/** Runs the static initializers of this class once. */
	static void initClass();

	class CustomSelectEntry : public SelectEntry {
		ResourcePackDisplay* outer;
		ResourcePackDisplay::ResourcePack* pack;

	public:
		CustomSelectEntry(
			ResourcePackDisplay* outer, ResourcePackDisplay::ResourcePack* pack, String text, Action* onSelect, bool localize);
		String toString() override;
		int getColor(bool isSelected) override;
	};
};

} // namespace minicraft

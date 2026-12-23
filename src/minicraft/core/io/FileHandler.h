#pragma once

#include "minicraft/core/Game.h"
#include "runtime/Runtime.h"

namespace minicraft {

class FileHandler : public Game {
	FileHandler();

public:
	static constexpr int REPLACE_EXISTING = 0;
	static constexpr int RENAME_COPY = 1;
	static constexpr int SKIP = 2;
	static String OS;

private:
	static String localGameDir;

public:
	static String systemGameDir;

	/**
	 * Determines the path the game will use to store worlds, settings, resource packs, etc.
	 * If saveDir is not null, use it as the game directory. Otherwise use the default path.
	 * <p>
	 * If the default path is used, check if old default path exists and if so move it to the new path.
	 * @param saveDir Value from --savedir argument. Null if it was not set.
	 */
	static void determineGameDir(String saveDir);
	static String getSystemGameDir();
	static String getLocalGameDir();

	/** Deletes a folder with everything in it. */
	static void deleteFolder(File* top);
	static void copyFolderContents(Path* origFolder, Path* newFolder, int ifExisting, bool deleteOriginal);

private:
	/**
	 * Copies every file under the specified folder, recursively, keeping the paths relative to `origFolder`.
	 */
	static void copyFolder(File* folder, Path* origFolder, Path* newFolder, int ifExisting);
	static void copyFile(Path* file, String newFilename, int ifExisting);

public:
	/** Runs the static initializers of this class once. */
	static void initClass();
};

} // namespace minicraft

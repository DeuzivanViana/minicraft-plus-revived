#include "minicraft/core/io/FileHandler.h"

#include "minicraft/core/CrashHandler.h"
#include "minicraft/core/Game.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/util/Logging.h"

namespace minicraft {

String FileHandler::OS;
String FileHandler::localGameDir;
String FileHandler::systemGameDir;

void FileHandler::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;
	Game::initClass();

	{
		OS = System::getProperty(u"os.name"_s).toLowerCase();
		String local = u"playminicraft/mods/Minicraft_Plus"_s;

		if (OS.contains(u"windows"_s)) {
			// windows
			systemGameDir = System::getenv(u"APPDATA"_s);
		} else {
			systemGameDir = System::getProperty(u"user.home"_s);
			if (!OS.contains(u"mac"_s)) {
				local = u"."_s + local;
			} // linux
		}

		localGameDir = u"/"_s + local;
	}
}

FileHandler::FileHandler() {}

void FileHandler::determineGameDir(String saveDir) {
	if (saveDir != nullptr) {
		gameDir = saveDir;
		Logging::GAMEHANDLER->debug(box(u"Determined gameDir: "_s + gameDir));

		File* gameDirFile = new File(gameDir);
		gameDirFile->mkdirs();
	} else {
		saveDir = FileHandler::getSystemGameDir();

		gameDir = saveDir + localGameDir;
		Logging::GAMEHANDLER->debug(box(u"Determined gameDir: "_s + gameDir));

		File* testFile = new File(gameDir);
		testFile->mkdirs();

		File* oldFolder = new File(saveDir + u"/.playminicraft/mods/Minicraft Plus"_s);
		if (oldFolder->exists()) {
			try {
				copyFolderContents(oldFolder->toPath(), testFile->toPath(), RENAME_COPY, true);
			} catch (IOException* e) {
				(void)e;
				CrashHandler::errorHandle(e);
			}
		}

		if (OS.contains(u"mac"_s)) {
			oldFolder = new File(saveDir + u"/.playminicraft"_s);
			if (oldFolder->exists()) {
				try {
					copyFolderContents(oldFolder->toPath(), testFile->toPath(), RENAME_COPY, true);
				} catch (IOException* e) {
					(void)e;
					CrashHandler::errorHandle(e);
				}
			}
		}
	}
}

String FileHandler::getSystemGameDir() {
	return systemGameDir;
}

String FileHandler::getLocalGameDir() {
	return localGameDir;
}

void FileHandler::deleteFolder(File* top) {
	if (top == nullptr) {
		return;
	}
	if (top->isDirectory() && !top->isLink()) { // The content of a link belongs to another place.
		Array<File*> subfiles = top->listFiles();
		if (subfiles != nullptr) {
			for (File* subfile : subfiles) {
				deleteFolder(subfile);
			}
		}
	}

	top->remove();
}

void FileHandler::copyFolderContents(Path* origFolder, Path* newFolder, int ifExisting, bool deleteOriginal) {
	// I can determine the local folder structure with origFolder.relativize(file), then use newFolder.resolve(relative).
	Logging::RESOURCEHANDLER->info(box(u"Copying contents of folder "_s + origFolder + u" to new folder "_s + newFolder));

	copyFolder(origFolder->toFile(), origFolder, newFolder, ifExisting);

	if (deleteOriginal) {
		deleteFolder(origFolder->toFile());
	}
}

void FileHandler::copyFolder(File* folder, Path* origFolder, Path* newFolder, int ifExisting) {
	Array<File*> files = folder->listFiles();
	if (files == nullptr) {
		return;
	}
	for (File* file : files) {
		if (file->isDirectory()) {
			copyFolder(file, origFolder, newFolder, ifExisting);
		} else {
			copyFile(file->toPath(), newFolder->resolve(origFolder->relativize(file->toPath()))->toString(), ifExisting);
		}
	}
}

void FileHandler::copyFile(Path* file, String newFilename, int ifExisting) {
	if ((new File(newFilename))->exists()) {
		if (ifExisting == SKIP) {
			return;
		} else if (ifExisting == RENAME_COPY) {
			newFilename = newFilename.substring(0, newFilename.lastIndexOf(u"."_s));
			do {
				newFilename += u"(Old)"_s;
			} while ((new File(newFilename))->exists());
			newFilename += Save::extension;
		}
	}

	Path* newFile = (new File(newFilename))->toPath();
	newFile->getParent()->toFile()->mkdirs();
	try {
		Files::copy(file, newFile);
	} catch (IOException* ex) {
		(void)ex;
		CrashHandler::errorHandle(ex);
	}
}

} // namespace minicraft

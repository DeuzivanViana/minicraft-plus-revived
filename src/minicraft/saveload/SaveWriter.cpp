#include "minicraft/saveload/SaveWriter.h"

#include "minicraft/core/Renderer.h"
#include "minicraft/core/Updater.h"
#include "minicraft/screen/PopupDisplay.h"
#include "minicraft/screen/WorldSelectDisplay.h"
#include "minicraft/util/Logging.h"

#include <condition_variable>
#include <mutex>

namespace minicraft {

SaveBatch::SaveBatch(String world, bool notify) : world(world), notify(notify) {
	paths = new ArrayList<String>();
	contents = new ArrayList<Supplier<String>*>();
	chunks = new ArrayList<ChunkManager::Chunk*>();
}

void SaveBatch::add(String path, Supplier<String>* content) {
	paths->add(path);
	contents->add(content);
}

void SaveBatch::add(String path, String content) {
	add(path, lambda<Supplier<String>>([content]() { return content; }));
}

void SaveBatch::write() {
	try {
		for (int i = 0; i < paths->size(); i++) {
			(new File((new File(paths->get(i)))->getParent()))->mkdirs();
			writeTextFile(paths->get(i) + Files::TEMPORARY_EXTENSION, contents->get(i)->get());
		}
		for (int i = 0; i < paths->size(); i++) {
			Files::move(Path::get(paths->get(i) + Files::TEMPORARY_EXTENSION), Path::get(paths->get(i)));
		}
	} catch (Throwable* error) {
		for (const String& path : *paths) { // They can fill the disk.
			(new File(path + Files::TEMPORARY_EXTENSION))->remove();
		}
		throw;
	}
}

namespace {

/** What the threads share. It is never deleted, because the thread runs until the process ends. */
struct Shared {
	std::mutex mutex;
	std::condition_variable submitted, finished;
	bool writing = false;
	/** After a failure, no batch is written until the game marked its chunks as changed again. */
	bool failed = false;
};
Shared& shared = *new Shared();
ArrayList<SaveBatch*>* waiting = nullptr;
ArrayList<SaveBatch*>* done = nullptr;

void writeBatches() {
	while (true) {
		SaveBatch* batch = nullptr;
		{
			std::unique_lock lock(shared.mutex);
			shared.submitted.wait(lock, [] { return !waiting->isEmpty(); });
			batch = waiting->remove(0);
			batch->failed = shared.failed;
			shared.writing = true;
		}
		if (!batch->failed) {
			try {
				batch->write();
			} catch (Throwable* error) {
				batch->failed = true;
				Logging::SAVELOAD->error(error, u"The world could not be saved"_s);
			}
		}
		{
			std::lock_guard lock(shared.mutex);
			shared.failed = batch->failed;
			shared.writing = false;
			done->add(batch);
		}
		shared.finished.notify_all();
	}
}

} // namespace

void SaveWriter::submit(SaveBatch* batch) {
	{
		std::lock_guard lock(shared.mutex);
		if (waiting == nullptr) {
			waiting = new ArrayList<SaveBatch*>();
			done = new ArrayList<SaveBatch*>();
			(new Thread(lambda<Runnable>([]() { writeBatches(); }), u"Save Writer"_s))->start();
		}
		waiting->add(batch);
	}
	shared.submitted.notify_one();
}

void SaveWriter::waitUntilIdle() {
	std::unique_lock lock(shared.mutex);
	shared.finished.wait(lock, [] { return waiting == nullptr || (waiting->isEmpty() && !shared.writing); });
}

bool SaveWriter::waitUntilSaved() {
	waitUntilIdle();
	std::lock_guard lock(shared.mutex);
	return !shared.failed;
}

void SaveWriter::poll() {
	ArrayList<SaveBatch*>* ended = nullptr;
	{
		std::lock_guard lock(shared.mutex);
		if (done == nullptr || done->isEmpty()) {
			return;
		}
		ended = done;
		done = new ArrayList<SaveBatch*>();
		shared.failed = false;
	}
	for (SaveBatch* batch : *ended) {
		if (batch->failed) {
			Updater::unsavedTicks += batch->unsavedTicks;
			for (ChunkManager::Chunk* chunk : *batch->chunks) {
				chunk->changed = true;
			}
			if (Renderer::readyToRenderGameplay) {
				Updater::notifyAll(u"minicraft.notification.save_failed"_s);
			} else { // Notifications are only visible in a world.
				Game::setDisplay(new PopupDisplay(
					(PopupDisplay::PopupConfig*)nullptr, Array<String> {u"minicraft.notification.save_failed"_s}));
			}
		} else {
			if (!WorldSelectDisplay::getWorldNames()->contains(batch->world)) {
				WorldSelectDisplay::updateWorlds();
			}
			if (batch->notify) {
				Updater::notifyAll(u"minicraft.notification.world_saved"_s);
			}
		}
	}
}

} // namespace minicraft

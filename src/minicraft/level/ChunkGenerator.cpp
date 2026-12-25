#include "minicraft/level/ChunkGenerator.h"

#include "minicraft/level/LevelGen.h"
#include "minicraft/util/Logging.h"

#include <condition_variable>
#include <mutex>
#include <thread>

namespace minicraft {

namespace {

/** The distance, in chunks, from which a request is no longer useful. */
constexpr int FORGET_DISTANCE = 8;
constexpr int MAX_THREADS = 3;

class Job : public Object {
public:
	ChunkManager* map;
	int x, y, level;
	int64_t seed;
	ChunkManager::Chunk* result = nullptr;

	Job(ChunkManager* map, int x, int y, int level, int64_t seed) : map(map), x(x), y(y), level(level), seed(seed) {}
};

/** What the threads share. It is never deleted, because the threads run until the process ends. */
struct Shared {
	std::mutex mutex;
	std::condition_variable requested, finished;
	int running = 0;
	/** The chunk of each player, by its place. */
	struct Focus { bool used = false; int x = 0, y = 0; } focuses[ChunkGenerator::MAX_PLAYERS] {{true}};
};
Shared& shared = *new Shared();
ArrayList<Job*>* waiting = nullptr;
ArrayList<Job*>* done = nullptr;

/** The distance to the nearest player */
int distance(Job* job) {
	int nearest = Integer::MAX_VALUE;
	for (const Shared::Focus& focus : shared.focuses) {
		if (focus.used) {
			nearest = Math::min(nearest, Math::max(Math::abs(job->x - focus.x), Math::abs(job->y - focus.y)));
		}
	}
	return nearest;
}

Job* takeNearest() {
	int nearest = 0;
	for (int i = 1; i < waiting->size(); i++) {
		if (distance(waiting->get(i)) < distance(waiting->get(nearest))) {
			nearest = i;
		}
	}
	Job* job = waiting->get(nearest);
	waiting->remove(nearest);
	return job;
}

void generateChunks() {
	while (true) {
		Job* job = nullptr;
		{
			std::unique_lock lock(shared.mutex);
			shared.requested.wait(lock, [] { return !waiting->isEmpty(); });
			job = takeNearest();
			shared.running++;
		}
		try {
			job->result = LevelGen::createChunk(job->x, job->y, job->level, job->seed);
		} catch (Throwable* error) {
			Logging::WORLD->error(error, u"A chunk could not be generated"_s);
		}
		{
			std::lock_guard lock(shared.mutex);
			shared.running--;
			done->add(job);
		}
		shared.finished.notify_all();
	}
}

void start() {
	waiting = new ArrayList<Job*>();
	done = new ArrayList<Job*>();
	int threads = Math::min(Math::max(static_cast<int>(std::thread::hardware_concurrency()) - 1, 1), MAX_THREADS);
	for (int i = 0; i < threads; i++) {
		(new Thread(lambda<Runnable>([]() { generateChunks(); }), u"Chunk Generator"_s))->start();
	}
}

} // namespace

void ChunkGenerator::request(ChunkManager* map, int x, int y, int level, int64_t seed) {
	ChunkManager::Chunk* chunk = map->getChunk(x, y);
	if (chunk->requested || chunk->stage >= ChunkManager::CHUNK_STAGE_UNFINISHED_STAIRS) {
		return;
	}
	if (waiting == nullptr) {
		start();
	}
	chunk->requested = true;
	{
		std::lock_guard lock(shared.mutex);
		waiting->add(new Job(map, x, y, level, seed));
	}
	shared.requested.notify_one();
}

void ChunkGenerator::removeFocus(int place) {
	std::lock_guard lock(shared.mutex);
	shared.focuses[place].used = false;
}

void ChunkGenerator::setFocus(int x, int y, int place) {
	std::lock_guard lock(shared.mutex);
	Shared::Focus& focus = shared.focuses[place];
	if (waiting == nullptr || (focus.used && x == focus.x && y == focus.y)) {
		return;
	}
	focus = {true, x, y};
	for (int i = waiting->size() - 1; i >= 0; i--) {
		Job* job = waiting->get(i);
		if (distance(job) > FORGET_DISTANCE) {
			job->map->getChunk(job->x, job->y)->requested = false;
			waiting->remove(i);
		}
	}
}

void ChunkGenerator::publish() {
	if (waiting == nullptr) {
		return;
	}
	ArrayList<Job*>* ready = nullptr;
	{
		std::lock_guard lock(shared.mutex);
		if (done->isEmpty()) {
			return;
		}
		ready = done;
		done = new ArrayList<Job*>();
	}
	for (Job* job : *ready) {
		if (job->result != nullptr) {
			job->map->publishChunk(job->result);
		} else {
			job->map->getChunk(job->x, job->y)->requested = false;
		}
	}
}

void ChunkGenerator::waitUntilIdle() {
	if (waiting == nullptr) {
		return;
	}
	{
		std::unique_lock lock(shared.mutex);
		shared.finished.wait(lock, [] { return waiting->isEmpty() && shared.running == 0; });
	}
	publish();
}

} // namespace minicraft

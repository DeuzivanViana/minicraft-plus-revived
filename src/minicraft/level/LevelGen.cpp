#include "minicraft/level/LevelGen.h"

#include "minicraft/core/io/Settings.h"
#include "minicraft/gfx/Point.h"
#include "minicraft/level/ChunkManager.h"
#include "minicraft/level/Structure.h"
#include "minicraft/level/biome/Biome.h"
#include "minicraft/level/biome/Biomes.h"
#include "minicraft/level/noise/LevelNoise.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/util/Simplex.h"

namespace minicraft {

int64_t LevelGen::worldSeed = 0;
Random* LevelGen::random = nullptr;
Simplex* LevelGen::noise = nullptr;
Long LevelGen::fixedTileSeed;

void LevelGen::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	random = new Random(worldSeed);
	noise = new Simplex(worldSeed);
}

LevelGen::LevelGen(int w, int h, int featureSize) : LevelGen(0, 0, w, h, featureSize, 0) {}

LevelGen::LevelGen(int w, int h, int featureSize, int layer) : LevelGen(0, 0, w, h, featureSize, layer) {}

LevelGen::LevelGen(int xOffset, int yOffset, int w, int h, int featureSize) : LevelGen(xOffset, yOffset, w, h, featureSize, 0) {}

LevelGen::LevelGen(int xOffset, int yOffset, int w, int h, int featureSize, int layer) {
	this->w = w;
	this->h = h;

	values = newArray<double>(w * h);

	for (int x = 0; x < w; x++) {
		for (int y = 0; y < h; y++) {
			setSample(
				x, y, noise->noise3((x + xOffset) / (double)featureSize, (y + yOffset) / (double)featureSize, layer * NOISE_LAYER_DIFF));
		}
	}
}

double LevelGen::sample(int x, int y) {
	return values[(x & (w - 1)) + (y & (h - 1)) * w];
}

void LevelGen::setSample(int x, int y, double value) {
	/*
	 * This method is short, but difficult to understand. This is what I think it does:
	 *
	 * The values array is like a 2D array, but formatted into a 1D array; so the basic "x + y * w" is used to access a given value.
	 *
	 * The value parameter is a random number, above set to be a random decimal from -1 to 1.
	 *
	 * From above, we can see that the x and y values passed in range from 0 to the width/height, and increment by a certain constant known as the "featureSize".
	 * This implies that the locations chosen from this array, to put the random value in, somehow determine the size of biomes, perhaps.
	 * The x/y value is taken and AND'ed with the size-1, which could be 127. This just caps the value at 127; however, it shouldn't be higher in the first place, so it is merely a safety measure.
	 *
	 * In other words, this is just "values[x + y * w] = value;"
	 */
	values[(x & (w - 1)) + (y & (h - 1)) * w] = value;
}

void LevelGen::generateChunk(ChunkManager* chunkManager, int x, int y, int level, int64_t seed) {
	worldSeed = seed;

	if (level == 1) {
		generateSkyChunk(chunkManager, x, y);
	} else if (level == 0) {
		generateTopChunk(chunkManager, x, y);
	} else if (level == -4) {
		generateDungeonChunk(chunkManager, x, y);
	} else if (level > -4 && level < 0) {
		generateUndergroundChunk(chunkManager, x, y, -level);
	} else {
		Logger::tag(u"LevelGen"_s)
			->error(box(u"Level index is not valid. Could not generate a chunk at "_s + x + u", "_s + y + u" on level "_s + level
						+ u" with seed "_s + seed));
	}

	chunkManager->setChunkStage(x, y, ChunkManager::CHUNK_STAGE_UNFINISHED_STAIRS);
}

ChunkManager* LevelGen::createAndValidateMap(int w, int h, int level, int64_t seed) {
	ChunkManager* cm = new ChunkManager();
	for (int i = 0; i < w / ChunkManager::CHUNK_SIZE; i++) {
		for (int j = 0; j < h / ChunkManager::CHUNK_SIZE; j++) {
			generateChunk(cm, i, j, level, seed);
		}
	}
	return cm;
}

void LevelGen::generateTopChunk(ChunkManager* map, int chunkX, int chunkY) {
	random->setSeed(worldSeed);
	noise->setSeed(worldSeed);

	// Brevity
	int S = ChunkManager::CHUNK_SIZE;

	// creates a bunch of value maps, some with small size...
	LevelGen* mnoise1 = new LevelGen(chunkX * S, chunkY * S, S, S, 16, 0);
	LevelGen* mnoise2 = new LevelGen(chunkX * S, chunkY * S, S, S, 16, 1);
	LevelGen* mnoise3 = new LevelGen(chunkX * S, chunkY * S, S, S, 16, 2);

	// ...and some with larger size.
	LevelGen* noise1 = new LevelGen(chunkX * S, chunkY * S, S, S, 32, 3);
	LevelGen* noise2 = new LevelGen(chunkX * S, chunkY * S, S, S, 32, 4);

	List<Point*>* rocks = new ArrayList<Point*>();

	int tileX = chunkX * S;
	int tileY = chunkY * S;
	for (int y = tileY; y < tileY + S; y++) {
		for (int x = tileX; x < tileX + S; x++) {
			int i = (x - tileX) + (y - tileY) * S;
			double val = Math::abs(noise1->values[i] - noise2->values[i]) * 3 - 1;
			double mval = Math::abs(mnoise1->values[i] - mnoise2->values[i]);
			mval = Math::abs(mval - mnoise3->values[i]) * 3 - 2;

			// This calculates a sort of distance based on the current coordinate.
			switch (indexOfString(unbox<String>(Settings::get(u"Type"_s)),
				{u"minicraft.settings.type.island"_s, u"minicraft.settings.type.box"_s, u"minicraft.settings.type.mountain"_s,
					u"minicraft.settings.type.irregular"_s})) {
				case 0: // "minicraft.settings.type.island"
					if (val < -0.5) {
						if (Settings::get(u"Theme"_s)->equals(box(u"minicraft.settings.theme.hell"_s))) {
							map->setTile(x, y, Tiles::get(u"lava"_s), 0);
						} else {
							map->setTile(x, y, Tiles::get(u"water"_s), 0);
						}
					} else if (val > 0.5 && mval < -1.5) {
						rocks->add(new Point(x, y));
						map->setTile(x, y, Tiles::get(u"rock"_s), 0);
					} else {
						map->setTile(x, y, Tiles::get(u"grass"_s), 0);
					}

					break;
				case 1: // "minicraft.settings.type.box"
					if (val < -1.5) {
						if (Settings::get(u"Theme"_s)->equals(box(u"minicraft.settings.theme.hell"_s))) {
							map->setTile(x, y, Tiles::get(u"lava"_s), 0);
						} else {
							map->setTile(x, y, Tiles::get(u"water"_s), 0);
						}
					} else if (val > 0.5 && mval < -1.5) {
						rocks->add(new Point(x, y));
						map->setTile(x, y, Tiles::get(u"rock"_s), 0);
					} else {
						map->setTile(x, y, Tiles::get(u"grass"_s), 0);
					}

					break;
				case 2: // "minicraft.settings.type.mountain"
					if (val < -0.4) {
						map->setTile(x, y, Tiles::get(u"grass"_s), 0);
					} else if (val > 0.5 && mval < -1.5) {
						if (Settings::get(u"Theme"_s)->equals(box(u"minicraft.settings.theme.hell"_s))) {
							map->setTile(x, y, Tiles::get(u"lava"_s), 0);
						} else {
							map->setTile(x, y, Tiles::get(u"water"_s), 0);
						}
					} else {
						rocks->add(new Point(x, y));
						map->setTile(x, y, Tiles::get(u"rock"_s), 0);
					}
					break;
				case 3: // "minicraft.settings.type.irregular"
					if (val < -0.5 && mval < -0.5) {
						if (Settings::get(u"Theme"_s)->equals(box(u"minicraft.settings.theme.hell"_s))) {
							map->setTile(x, y, Tiles::get(u"lava"_s), 0);
						}
						if (!Settings::get(u"Theme"_s)->equals(box(u"minicraft.settings.theme.hell"_s))) {
							map->setTile(x, y, Tiles::get(u"water"_s), 0);
						}
					} else if (val > 0.5 && mval < -1.5) {
						rocks->add(new Point(x, y));
						map->setTile(x, y, Tiles::get(u"rock"_s), 0);
					} else {
						map->setTile(x, y, Tiles::get(u"grass"_s), 0);
					}
					break;
			}
		}
	}

	if (Settings::get(u"Theme"_s)->equals(box(u"minicraft.settings.theme.desert"_s))) {
		for (int i = 0; i < S * S / 200; i++) {
			int xs = random->nextInt(S);
			int ys = random->nextInt(S);
			for (int k = 0; k < 10; k++) {
				int x = xs + random->nextInt(21) - 10;
				int y = ys + random->nextInt(21) - 10;
				for (int j = 0; j < 100; j++) {
					int xo = x + random->nextInt(5) - random->nextInt(5);
					int yo = y + random->nextInt(5) - random->nextInt(5);
					for (int yy = yo - 1; yy <= yo + 1; yy++) {
						for (int xx = xo - 1; xx <= xo + 1; xx++) {
							if (xx >= 0 && yy >= 0 && xx < S && yy < S) {
								if (map->getTile(xx + tileX, yy + tileY) == Tiles::get(u"grass"_s)) {
									map->setTile(xx + tileX, yy + tileY, Tiles::get(u"sand"_s), 0);
								}
							}
						}
					}
				}
			}
		}
	}

	if (!Settings::get(u"Theme"_s)->equals(box(u"minicraft.settings.theme.desert"_s))) {
		for (int i = 0; i < S * S / 2800; i++) {
			int xs = random->nextInt(S);
			int ys = random->nextInt(S);
			for (int k = 0; k < 10; k++) {
				int x = xs + random->nextInt(21) - 10;
				int y = ys + random->nextInt(21) - 10;
				for (int j = 0; j < 100; j++) {
					int xo = x + random->nextInt(5) - random->nextInt(5);
					int yo = y + random->nextInt(5) - random->nextInt(5);
					for (int yy = yo - 1; yy <= yo + 1; yy++) {
						for (int xx = xo - 1; xx <= xo + 1; xx++) {
							if (xx >= 0 && yy >= 0 && xx < S && yy < S) {
								if (map->getTile(xx + tileX, yy + tileY) == Tiles::get(u"grass"_s)) {
									map->setTile(xx + tileX, yy + tileY, Tiles::get(u"sand"_s), 0);
								}
							}
						}
					}
				}
			}
		}
	}

	if (Settings::get(u"Theme"_s)->equals(box(u"minicraft.settings.theme.forest"_s))) {
		for (int i = 0; i < S * S / 200; i++) {
			int x = random->nextInt(S);
			int y = random->nextInt(S);
			for (int j = 0; j < 200; j++) {
				int xx = x + random->nextInt(15) - random->nextInt(15);
				int yy = y + random->nextInt(15) - random->nextInt(15);
				if (xx >= 0 && yy >= 0 && xx < S && yy < S) {
					if (map->getTile(xx + tileX, yy + tileY) == Tiles::get(u"grass"_s)) {
						map->setTile(xx + tileX, yy + tileY, Tiles::get(u"tree"_s), 0);
					}
				}
			}
		}
	}
	if (!Settings::get(u"Theme"_s)->equals(box(u"minicraft.settings.theme.forest"_s))
		&& !Settings::get(u"Theme"_s)->equals(box(u"minicraft.settings.theme.plain"_s))) {
		for (int i = 0; i < S * S / 1200; i++) {
			int x = random->nextInt(S);
			int y = random->nextInt(S);
			for (int j = 0; j < 200; j++) {
				int xx = x + random->nextInt(15) - random->nextInt(15);
				int yy = y + random->nextInt(15) - random->nextInt(15);
				if (xx >= 0 && yy >= 0 && xx < S && yy < S) {
					if (map->getTile(xx + tileX, yy + tileY) == Tiles::get(u"grass"_s)) {
						map->setTile(xx + tileX, yy + tileY, Tiles::get(u"tree"_s), 0);
					}
				}
			}
		}
	}

	if (Settings::get(u"Theme"_s)->equals(box(u"minicraft.settings.theme.plain"_s))) {
		for (int i = 0; i < S * S / 2800; i++) {
			int x = random->nextInt(S);
			int y = random->nextInt(S);
			for (int j = 0; j < 200; j++) {
				int xx = x + random->nextInt(15) - random->nextInt(15);
				int yy = y + random->nextInt(15) - random->nextInt(15);
				if (xx >= 0 && yy >= 0 && xx < S && yy < S) {
					if (map->getTile(xx + tileX, yy + tileY) == Tiles::get(u"grass"_s)) {
						map->setTile(xx + tileX, yy + tileY, Tiles::get(u"tree"_s), 0);
					}
				}
			}
		}
	}
	if (!Settings::get(u"Theme"_s)->equals(box(u"minicraft.settings.theme.plain"_s))) {
		for (int i = 0; i < S * S / 400; i++) {
			int x = random->nextInt(S);
			int y = random->nextInt(S);
			for (int j = 0; j < 200; j++) {
				int xx = x + random->nextInt(15) - random->nextInt(15);
				int yy = y + random->nextInt(15) - random->nextInt(15);
				if (xx >= 0 && yy >= 0 && xx < S && yy < S) {
					if (map->getTile(xx + tileX, yy + tileY) == Tiles::get(u"grass"_s)) {
						map->setTile(xx + tileX, yy + tileY, Tiles::get(u"tree"_s), 0);
					}
				}
			}
		}
	}

	for (int i = 0; i < S * S / 400; i++) {
		int x = random->nextInt(S);
		int y = random->nextInt(S);
		int col = random->nextInt(4) * random->nextInt(4);
		for (int j = 0; j < 30; j++) {
			int xx = x + random->nextInt(5) - random->nextInt(5);
			int yy = y + random->nextInt(5) - random->nextInt(5);
			if (xx >= 0 && yy >= 0 && xx < S && yy < S) {
				if (map->getTile(xx + tileX, yy + tileY) == Tiles::get(u"grass"_s)) {
					map->setTile(
						xx + tileX, yy + tileY, Tiles::get(u"flower"_s), col + random->nextInt(3)); // Data determines what the flower is
				}
			}
		}
	}

	for (int i = 0; i < S * S / 100; i++) {
		int xx = random->nextInt(S);
		int yy = random->nextInt(S);
		if (xx < S && yy < S) {
			if (map->getTile(xx + tileX, yy + tileY) == Tiles::get(u"sand"_s)) {
				map->setTile(xx + tileX, yy + tileY, Tiles::get(u"cactus"_s), 0);
			}
		}
	}

	int count = 0;

	while (!rocks->isEmpty() && count < S / 21) { // Loops a certain number of times, more for bigger world sizes.
		int i = random->nextInt(rocks->size());

		Point* p = rocks->get(i);
		rocks->remove(i);

		// The first loop, which checks to make sure that a new stairs tile will be completely surrounded by rock.
		for (int yy = p->y - 1; yy <= p->y + 1; yy++) {
			for (int xx = p->x - 1; xx <= p->x + 1; xx++) {
				if (map->getTile(xx, yy) != Tiles::get(u"rock"_s)) {
					goto stairsLoopContinue;
				}
			}
		}

		// This should prevent any stairsDown tile from being within 30 tiles of any other stairsDown tile.
		for (int yy = p->y - stairRadius; yy <= p->y + stairRadius; yy++) {
			for (int xx = p->x - stairRadius; xx <= p->x + stairRadius; xx++) {
				if (map->getTile(xx, yy) == Tiles::get(u"Stairs Down"_s)) {
					goto stairsLoopContinue;
				}
			}
		}

		map->setTile(p->x, p->y, Tiles::get(u"Stairs Down"_s), 0);
		count++;
	stairsLoopContinue:;
	}
}

void LevelGen::generateDungeonChunk(ChunkManager* map, int chunkX, int chunkY) {
	int S = ChunkManager::CHUNK_SIZE;
	LevelGen* noise1 = new LevelGen(chunkX * S, chunkY * S, S, S, 10, 0);
	LevelGen* noise2 = new LevelGen(chunkX * S, chunkY * S, S, S, 10, 1);

	int tileX = chunkX * S;
	int tileY = chunkY * S;
	for (int y = tileY; y < tileY + S; y++) {
		for (int x = tileX; x < tileX + S; x++) {
			int i = (x - tileX) + (y - tileY) * S;

			double val = Math::abs(noise1->values[i] - noise2->values[i]) * -3 + 3.5;

			if (val < -0.05) {
				map->setTile(x, y, Tiles::get(u"Obsidian Wall"_s), 0);
			} else if (val >= -0.05 && val < -0.03) {
				map->setTile(x, y, Tiles::get(u"Lava"_s), 0);
			} else {
				if (random->nextInt(2) == 1) {
					if (random->nextInt(2) == 1) {
						map->setTile(x, y, Tiles::get(u"Obsidian"_s), 0);
					} else {
						map->setTile(x, y, Tiles::get(u"Raw Obsidian"_s), 0);
					}
				} else {
					map->setTile(x, y, Tiles::get(u"dirt"_s), 0);
				}
			}
		}
	}

	for (int i = 0; i < S * S / 450; i++) {
		int x = random->nextInt(S - 2) + 1;
		int y = random->nextInt(S - 2) + 1;

		for (int yy = y - 1; yy <= y + 1; yy++) {
			for (int xx = x - 1; xx <= x + 1; xx++) {
				if (map->getTile(xx, yy) != Tiles::get(u"Obsidian"_s)) {
					goto decorLoopContinue;
				}
			}
		}

		if (x > 8 && y > 8) {
			if (x < S - 8 && y < S - 8) {
				if (random->nextInt(2) == 0) {
					Structure::ornateLavaPool->draw(map, x, y);
				}
			}
		}
	decorLoopContinue:;
	}
}

void LevelGen::generateUndergroundChunk(ChunkManager* map, int chunkX, int chunkY, int depth) {
	random->setSeed(worldSeed);
	noise->setSeed(worldSeed);
	int S = ChunkManager::CHUNK_SIZE;
	LevelGen* mnoise1 = new LevelGen(chunkX * S, chunkY * S, S, S, 16, depth * 11 + 0);
	LevelGen* mnoise2 = new LevelGen(chunkX * S, chunkY * S, S, S, 16, depth * 11 + 1);
	LevelGen* mnoise3 = new LevelGen(chunkX * S, chunkY * S, S, S, 16, depth * 11 + 2);

	LevelGen* nnoise1 = new LevelGen(chunkX * S, chunkY * S, S, S, 16, depth * 11 + 3);
	LevelGen* nnoise2 = new LevelGen(chunkX * S, chunkY * S, S, S, 16, depth * 11 + 4);
	LevelGen* nnoise3 = new LevelGen(chunkX * S, chunkY * S, S, S, 16, depth * 11 + 5);

	LevelGen* wnoise1 = new LevelGen(chunkX * S, chunkY * S, S, S, 16, depth * 11 + 6);
	LevelGen* wnoise2 = new LevelGen(chunkX * S, chunkY * S, S, S, 16, depth * 11 + 7);
	LevelGen* wnoise3 = new LevelGen(chunkX * S, chunkY * S, S, S, 16, depth * 11 + 8);

	LevelGen* noise1 = new LevelGen(chunkX * S, chunkY * S, S, S, 32, depth * 11 + 9);
	LevelGen* noise2 = new LevelGen(chunkX * S, chunkY * S, S, S, 32, depth * 11 + 10);

	int tileX = chunkX * S;
	int tileY = chunkY * S;
	for (int y = tileY; y < tileY + S; y++) {
		for (int x = tileX; x < tileX + S; x++) {
			int i = (x - tileX) + (y - tileY) * S;

			double val = Math::abs(noise1->values[i] - noise2->values[i]) * 3 - 2;

			double mval = Math::abs(mnoise1->values[i] - mnoise2->values[i]);
			mval = Math::abs(mval - mnoise3->values[i]) * 3 - 2;

			double nval = Math::abs(nnoise1->values[i] - nnoise2->values[i]);
			nval = Math::abs(nval - nnoise3->values[i]) * 3 - 2;

			double wval = Math::abs(wnoise1->values[i] - wnoise2->values[i]);
			wval = Math::abs(wval - wnoise3->values[i]) * 3 - 2;

			if (val > -1 && wval < -1 + (depth) / 2.0 * 3) {
				if (depth == 3) {
					map->setTile(x, y, Tiles::get(u"lava"_s), 0);
				} else if (depth == 1) {
					map->setTile(x, y, Tiles::get(u"dirt"_s), 0);
				} else {
					map->setTile(x, y, Tiles::get(u"water"_s), 0);
				}
			} else if (val > -2 && (mval < -1.7 || nval < -1.4)) {
				map->setTile(x, y, Tiles::get(u"dirt"_s), 0);
			} else {
				map->setTile(x, y, Tiles::get(u"rock"_s), 0);
			}
		}
	}
	{
		int r = 2;
		for (int i = 0; i < S * S / 200; i++) {
			int x = tileX + random->nextInt(S);
			int y = tileY + random->nextInt(S);
			for (int j = 0; j < 30; j++) {
				int xx = x + random->nextInt(5) - random->nextInt(5);
				int yy = y + random->nextInt(5) - random->nextInt(5);
				// if (xx >= r && yy >= r && xx < S - r && yy < S - r) {
				if (map->getTile(xx, yy) == Tiles::get(u"rock"_s)) {
					map->setTile(xx, yy, Tiles::get((int16_t)(Tiles::get(u"iron Ore"_s)->id + depth - 1)), 0);
				}
				// }
			}
			for (int j = 0; j < 10; j++) {
				int xx = x + random->nextInt(3) - random->nextInt(2);
				int yy = y + random->nextInt(3) - random->nextInt(2);
				// if (xx >= r && yy >= r && xx < S - r && yy < S - r) {
				if (map->getTile(xx, yy) == Tiles::get(u"rock"_s)) {
					map->setTile(xx, yy, Tiles::get(u"Lapis"_s), 0);
				}
				// }
			}
		}
	}

	if (depth < 3) {
		int count = 0;
		for (int i = 0; i < S * S / 100; i++) {
			int x = tileX + random->nextInt(S);
			int y = tileY + random->nextInt(S);

			for (int yy = y - 1; yy <= y + 1; yy++) {
				for (int xx = x - 1; xx <= x + 1; xx++) {
					if (map->getTile(xx, yy) != Tiles::get(u"rock"_s)) {
						goto stairsLoopContinue;
					}
				}
			}

			// This should prevent any stairsDown tile from being within 30 tiles of any other stairsDown tile.
			for (int yy = Math::max(0, y - stairRadius); yy <= Math::min(S - 1, y + stairRadius); yy++) {
				for (int xx = Math::max(0, x - stairRadius); xx <= Math::min(S - 1, x + stairRadius); xx++) {
					if (map->getTile(xx, yy) == Tiles::get(u"Stairs Down"_s)) {
						goto stairsLoopContinue;
					}
				}
			}

			map->setTile(x, y, Tiles::get(u"Stairs Down"_s), 0);
			count++;
			if (count >= S / 32) {
				break;
			}
		stairsLoopContinue:;
		}
	}
}

void LevelGen::generateSkyChunk(ChunkManager* map, int chunkX, int chunkY) {
	int S = ChunkManager::CHUNK_SIZE;
	LevelGen* noise1 = new LevelGen(S * chunkX, S * chunkY, S, S, 8, 0);
	LevelGen* noise2 = new LevelGen(S * chunkX, S * chunkY, S, S, 8, 1);

	int tileX = chunkX * S;
	int tileY = chunkY * S;
	for (int y = tileY; y < tileY + S; y++) {
		for (int x = tileX; x < tileX + S; x++) {
			int i = (x - tileX) + (y - tileY) * S;

			double val = Math::abs(noise1->values[i] - noise2->values[i]) * 3 - 2;

			double dist = 0;
			val = -val * 1 - 2.2;
			val += 1.75 - dist * 20;

			if (val < -0.25) {
				map->setTile(x, y, Tiles::get(u"Infinite Fall"_s), 0);
			} else {
				map->setTile(x, y, Tiles::get(u"cloud"_s), 0);
			}
		}
	}

	for (int i = 0; i < S * S / 50; i++) {
		int x = tileX + random->nextInt(S - 2) + 1;
		int y = tileY + random->nextInt(S - 2) + 1;

		for (int yy = y - 1; yy <= y + 1; yy++) {
			for (int xx = x - 1; xx <= x + 1; xx++) {
				if (map->getTile(xx, yy) == Tiles::get(u"Infinite Fall"_s)) {
					goto stairsLoopContinue;
				}
			}
		}

		map->setTile(x, y, Tiles::get(u"Cloud Cactus"_s), 0);
	stairsLoopContinue:;
	}

	int count = 0;
	for (int i = 0; i < S * S; i++) {
		int x = random->nextInt(S - 2) + 1;
		int y = random->nextInt(S - 2) + 1;

		for (int yy = y - 1; yy <= y + 1; yy++) {
			for (int xx = x - 1; xx <= x + 1; xx++) {
				if (map->getTile(xx, yy) != Tiles::get(u"cloud"_s)) {
					goto stairsLoop2Continue;
				}
			}
		}

		// This should prevent any stairsDown tile from being within 30 tiles of any other stairsDown tile.
		for (int yy = Math::max(0, y - stairRadius); yy <= Math::min(S - 1, y + stairRadius); yy++) {
			for (int xx = Math::max(0, x - stairRadius); xx <= Math::min(S - 1, x + stairRadius); xx++) {
				if (map->getTile(xx, yy) == Tiles::get(u"Stairs Down"_s)) {
					goto stairsLoop2Continue;
				}
			}
		}

		map->setTile(x, y, Tiles::get(u"Stairs Down"_s), 0);
		count++;
		if (count >= S / 64) {
			break;
		}
	stairsLoop2Continue:;
	}
}

Random* LevelGen::tileRandom(int x, int y) {
	if (fixedTileSeed == nullptr) {
		return new Random(System::nanoTime());
	}
	return new Random((int64_t)fixedTileSeed * 31 + x * 341873128712LL + y * 132897987541LL);
}

void LevelGen::advanceChunk(ChunkManager* chunkManager, int x, int y, int level, int64_t seed) {
	int stage = chunkManager->getChunkStage(x, y);
	int S = ChunkManager::CHUNK_SIZE;
	LevelNoise* noise = chunkManager->getChunkNoise(x, y);
	switch (stage) {
		case ChunkManager::CHUNK_STAGE_NONE:
			chunkManager->setChunkNoise(x, y, new LevelNoise(seed, S * x, S * y, 0, S, S));
			chunkManager->setChunkStage(x, y, ChunkManager::CHUNK_STAGE_PRIMED_NOISE);
			break;
		case ChunkManager::CHUNK_STAGE_PRIMED_NOISE:
			for (int tileX = 0; tileX < S; tileX++) {
				for (int tileY = 0; tileY < S; tileY++) {
					Biome* biome = Biomes::getLayerBiomes(level)->getClosestBiome(noise, tileX, tileY);
					chunkManager->setBiome(tileX + S * x, tileY + S * y, biome);
				}
			}
			chunkManager->setChunkStage(x, y, ChunkManager::CHUNK_STAGE_ASSIGNED_BIOMES);
			break;
		case ChunkManager::CHUNK_STAGE_ASSIGNED_BIOMES:
			for (int tileX = 0; tileX < S; tileX++) {
				for (int tileY = 0; tileY < S; tileY++) {
					chunkManager->getBiome(tileX + S * x, tileY + S * y)->generate(chunkManager, tileX + S * x, tileY + S * y);
				}
			}
			chunkManager->setChunkStage(x, y, ChunkManager::CHUNK_STAGE_UNFINISHED_STAIRS);
			break;
	}
}

} // namespace minicraft

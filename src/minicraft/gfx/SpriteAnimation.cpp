#include "minicraft/gfx/SpriteAnimation.h"

#include "minicraft/core/Renderer.h"
#include "minicraft/core/Updater.h"
#include "minicraft/core/World.h"
#include "minicraft/gfx/MinicraftImage.h"
#include "minicraft/gfx/Screen.h"
#include "minicraft/gfx/Sprite.h"
#include "minicraft/gfx/SpriteLinker.h"
#include "minicraft/level/Level.h"
#include "minicraft/util/Logging.h"

namespace minicraft {

ArrayList<SpriteAnimation*>* SpriteAnimation::spriteAnimations = nullptr;
HashMap<String, SpriteLinker::SpriteMeta*>* SpriteAnimation::metas = nullptr;

void SpriteAnimation::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	spriteAnimations = new ArrayList<SpriteAnimation*>();
	metas = new HashMap<String, SpriteLinker::SpriteMeta*>();
}

void SpriteAnimation::setMetadata(String key, SpriteLinker::SpriteMeta* meta) {
	metas->put(key, meta);
}

void SpriteAnimation::resetMetadata() {
	metas->clear();
}

SpriteLinker::SpriteMeta* SpriteAnimation::getMetadata(String key) {
	return metas->get(key);
}

void SpriteAnimation::refreshAnimations() {
	spriteAnimations->forEach(lambda<Consumer<SpriteAnimation*>>([=](SpriteAnimation* a) { a->refreshAnimation(metas->get(a->key)); }));
}

SpriteAnimation::SpriteAnimation(SpriteLinker::SpriteType* type, String key) : SpriteAnimation(metas->get(key), type, key) {}

SpriteAnimation::SpriteAnimation(SpriteLinker::SpriteMeta* meta, SpriteLinker::SpriteType* type, String key) {
	lastTick = Updater::gameTime;
	lastMillis = System::currentTimeMillis();
	this->type = type;
	this->key = key;
	refreshAnimation(meta);

	spriteAnimations->add(this);
}

SpriteAnimation* SpriteAnimation::setConnectionChecker(SpriteAnimation::TileConnectionChecker* connectionChecker) {
	this->connectionChecker = connectionChecker;
	return this;
}

SpriteAnimation* SpriteAnimation::setSingletonWithConnective(bool connective) {
	this->singletonWithConnective = connective;
	return this;
}

SpriteAnimation* SpriteAnimation::setColor(int color) {
	for (SpriteLinker::LinkedSprite* sprite : animations) {
		sprite->setColor(color);
	}

	return this;
}

SpriteAnimation* SpriteAnimation::setColor(int frame, int color) {
	if (frame < 0) {
		frame = 0;
	}
	if (frame >= animations.length) {
		frame = animations.length - 1;
	}
	animations[frame]->setColor(color);

	return this;
}

SpriteAnimation* SpriteAnimation::setMirror(int mirror) {
	for (SpriteLinker::LinkedSprite* sprite : animations) {
		sprite->setMirror(mirror);
	}

	return this;
}

SpriteAnimation* SpriteAnimation::setMirror(int frame, int mirror) {
	if (frame < 0) {
		frame = 0;
	}
	if (frame >= animations.length) {
		frame = animations.length - 1;
	}
	animations[frame]->setMirror(mirror);

	return this;
}

SpriteAnimation* SpriteAnimation::setSpriteMirror(int mirror) {
	for (SpriteLinker::LinkedSprite* sprite : animations) {
		sprite->setFlip(mirror);
	}
	return this;
}

SpriteLinker::LinkedSprite* SpriteAnimation::getCurrentFrame() {
	return animations[frame];
}

SpriteLinker::LinkedSprite* SpriteAnimation::getFrame(int frame) {
	return animations[frame];
}

void SpriteAnimation::render(Screen* screen, Level* level, int x, int y) {
	// If border and the tile class is set.
	if (connectionChecker != nullptr && (border != nullptr || corner != nullptr)) {
		bool u = connectionChecker->check(level, x, y - 1, level->getTile(x, y - 1), true);
		bool d = connectionChecker->check(level, x, y + 1, level->getTile(x, y + 1), true);
		bool l = connectionChecker->check(level, x - 1, y, level->getTile(x - 1, y), true);
		bool r = connectionChecker->check(level, x + 1, y, level->getTile(x + 1, y), true);

		bool ul = connectionChecker->check(level, x - 1, y - 1, level->getTile(x - 1, y - 1), false);
		bool dl = connectionChecker->check(level, x - 1, y + 1, level->getTile(x - 1, y + 1), false);
		bool ur = connectionChecker->check(level, x + 1, y - 1, level->getTile(x + 1, y - 1), false);
		bool dr = connectionChecker->check(level, x + 1, y + 1, level->getTile(x + 1, y + 1), false);

		x = x << 4;
		y = y << 4;

		Sprite* full = animations[frame]->getSprite();                               // Singleton; Must be 2*2.
		Sprite* sparse = border != nullptr ? border->getSprite() : (Sprite*)nullptr; // Border; Must be 3*3.
		Sprite* sides = corner != nullptr ? corner->getSprite() : (Sprite*)nullptr;  // Corner; Must be 2*2.

		if (u && l) {
			int connectiveColor = singletonWithConnective ? full->color : sparse->color;
			Sprite::Px* connective = singletonWithConnective ? full->spritePixels[1][1] : sparse->spritePixels[1][1];
			if (ul) {
				screen->render(x, y, connective, connectiveColor);
			} else if (sides == nullptr) {
				screen->render(x, y, full->spritePixels[1][1], full->color);
			} else {
				screen->render(x, y, sides->spritePixels[0][0], 3, sides->color);
			}
		} else {
			screen->render(x, y, sparse->spritePixels[u ? 1 : 0][l ? 1 : 0], sparse->color);
		}

		if (u && r) {
			int connectiveColor = singletonWithConnective ? full->color : sparse->color;
			Sprite::Px* connective = singletonWithConnective ? full->spritePixels[1][0] : sparse->spritePixels[1][1];
			if (ur) {
				screen->render(x + 8, y, connective, connectiveColor);
			} else if (sides == nullptr) {
				screen->render(x + 8, y, full->spritePixels[1][0], full->color);
			} else {
				screen->render(x + 8, y, sides->spritePixels[0][1], 3, sides->color);
			}
		} else {
			screen->render(x + 8, y, sparse->spritePixels[u ? 1 : 0][r ? 1 : 2], sparse->color);
		}

		if (d && l) {
			int connectiveColor = singletonWithConnective ? full->color : sparse->color;
			Sprite::Px* connective = singletonWithConnective ? full->spritePixels[0][1] : sparse->spritePixels[1][1];
			if (dl) {
				screen->render(x, y + 8, connective, connectiveColor);
			} else if (sides == nullptr) {
				screen->render(x, y + 8, full->spritePixels[0][1], full->color);
			} else {
				screen->render(x, y + 8, sides->spritePixels[1][0], 3, sides->color);
			}
		} else {
			screen->render(x, y + 8, sparse->spritePixels[d ? 1 : 2][l ? 1 : 0], sparse->color);
		}

		if (d && r) {
			int connectiveColor = singletonWithConnective ? full->color : sparse->color;
			Sprite::Px* connective = singletonWithConnective ? full->spritePixels[0][0] : sparse->spritePixels[1][1];
			if (dr) {
				screen->render(x + 8, y + 8, connective, connectiveColor);
			} else if (sides == nullptr) {
				screen->render(x + 8, y + 8, full->spritePixels[0][0], full->color);
			} else {
				screen->render(x + 8, y + 8, sides->spritePixels[1][1], 3, sides->color);
			}
		} else {
			screen->render(x + 8, y + 8, sparse->spritePixels[d ? 1 : 2][r ? 1 : 2], sparse->color);
		}
	} else {
		screen->render(x << 4, y << 4, animations[frame]);
	}

	// If there is animation.
	if (animations.length > 1) {
		if (lastMillis < World::getLastWorldEnterTime()) { // Last time rendered is before this new world entered.
			lastTick = Updater::gameTime;                  // Reset game time. Depends on world.
			frame = 0;
			frametick = 0;
		}

		frametick += Updater::gameTime - lastTick;
		lastTick = Updater::gameTime;
		lastMillis = System::currentTimeMillis();

		// Checking frame increment.
		if (frametick >= metadata->frametime) {
			frame += divide(frametick, metadata->frametime);
			frametick %= metadata->frametime;
			if (frame >= animations.length - 1) {
				frame %= animations.length;
			}
		}
	}
}

void SpriteAnimation::refreshAnimation(SpriteLinker::SpriteMeta* metadata) {
	frame = 0;
	frametick = 0;
	this->metadata = metadata;
	MinicraftImage* sheet = Renderer::spriteLinker->getSheet(type, key);
	if (sheet == nullptr) {
		animations = Array<SpriteLinker::LinkedSprite*> {SpriteLinker::missingTexture(type)};
		border = nullptr;
		corner = nullptr;
		return;
	}

	int width = sheet->width / 8;

	// Destroying all previous LinkedSprite.
	try {
		if (animations != nullptr) {
			for (SpriteLinker::LinkedSprite* sprite : animations) {
				sprite->destroy();
			}
		}
		if (border != nullptr) {
			border->destroy();
		}
		if (corner != nullptr) {
			corner->destroy();
		}
	} catch (DestroyFailedException* e) {
		(void)e;
		Logging::SPRITE->trace(e);
	}

	if (metadata != nullptr) {
		if (metadata->frames < 1) {
			metadata->frames = 1;
		}
		animations = newArray<SpriteLinker::LinkedSprite*>(metadata->frames);
		for (int f = 0; f < animations.length; f++) {
			animations[f] = (new SpriteLinker::LinkedSprite(type, key))->setSpriteDim(0, f * width, width, width);
		}

		// Tile sprite only.
		if (metadata->border != nullptr) {
			border = new SpriteLinker::LinkedSprite(type, metadata->border);
		}
		if (metadata->corner != nullptr) {
			corner = new SpriteLinker::LinkedSprite(type, metadata->corner);
		}
	} else {
		animations = Array<SpriteLinker::LinkedSprite*> {(new SpriteLinker::LinkedSprite(type, key))->setSpriteSize(width, width)};
		border = nullptr;
		corner = nullptr;
	}
}

void SpriteAnimation::destroy() {
	spriteAnimations->removeElement(this);
	if (animations != nullptr) {
		for (SpriteLinker::LinkedSprite* sprite : animations) {
			sprite->destroy();
		}
	}
	if (border != nullptr) {
		border->destroy();
	}
	if (corner != nullptr) {
		corner->destroy();
	}
	destoryed = true;
}

bool SpriteAnimation::isDestroyed() {
	return destoryed;
}

} // namespace minicraft

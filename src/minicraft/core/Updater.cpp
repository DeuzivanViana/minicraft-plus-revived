#include "minicraft/core/Updater.h"

#include "minicraft/core/Game.h"
#include "minicraft/core/Renderer.h"
#include "minicraft/core/World.h"
#include "minicraft/core/io/InputHandler.h"
#include "minicraft/core/io/Localization.h"
#include "minicraft/core/io/Settings.h"
#include "minicraft/core/io/Sound.h"
#include "minicraft/entity/furniture/Bed.h"
#include "minicraft/entity/mob/Player.h"
#include "minicraft/level/Level.h"
#include "minicraft/level/tile/Tile.h"
#include "minicraft/level/tile/Tiles.h"
#include "minicraft/mod/ModEvent.h"
#include "minicraft/mod/ModRules.h"
#include "minicraft/mod/script/ModScripts.h"
#include "minicraft/mod/ui/ModInterface.h"
#include "minicraft/multiplayer/Client.h"
#include "minicraft/multiplayer/Host.h"
#include "minicraft/saveload/Save.h"
#include "minicraft/saveload/SaveWriter.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/ChunkWaitDisplay.h"
#include "minicraft/screen/EndGameDisplay.h"
#include "minicraft/screen/LevelTransitionDisplay.h"
#include "minicraft/screen/PlayerDeathDisplay.h"
#include "minicraft/screen/TutorialDisplayHandler.h"
#include "minicraft/screen/WorldSelectDisplay.h"
#include "minicraft/touch/TouchControls.h"
#include "minicraft/util/AdvancementElement.h"
#include "minicraft/util/Logging.h"
#include "platform/Platform.h"

namespace minicraft {

float Updater::gamespeed = 1;
bool Updater::paused = true;
int Updater::tickCount = 0;
int Updater::time = 0;
int Updater::gameTime = 0;
bool Updater::pastDay1 = true;
int Updater::scoreTime = 0;
bool Updater::FULLSCREEN = false;
bool Updater::updateNoteTick = false;
int Updater::notetick = 0;
int Updater::dayRest = 0;
int Updater::asTick = 0;
int Updater::unsavedTicks = 0;
bool Updater::saving = false;
int Updater::savecooldown = 0;
int Updater::screenshot = 0;

Updater::Updater() {}

void Updater::updateFullscreen() {
	platform::Window::setFullscreen(FULLSCREEN);
}

void Updater::updateDisplays() {
	if (currentDisplay == nullptr && displayQuery->isEmpty() && ChunkWaitDisplay::isNeeded()) {
		setDisplay(new ChunkWaitDisplay());
	}

	if (currentDisplay != displayQuery->peek() && !displayQuery->isEmpty()) {
		Display* prevDisplay = currentDisplay; // For both null or not null.
		currentDisplay = displayQuery->peek();
		assert(currentDisplay != nullptr);
		currentDisplay->init(prevDisplay);
	}

	if (currentDisplay != nullptr && displayQuery->isEmpty()) {
		currentDisplay->onExit();
		currentDisplay = nullptr;
	}

	assert(currentDisplay == displayQuery->peek()); // This should be true.
	while (displayQuery->size() > 1) {
		Display* prevDisplay = displayQuery->pop();
		// assert curDisplay == prevDisplay;
		currentDisplay = displayQuery->peek();
		assert(currentDisplay != nullptr);
		if (prevDisplay->getParent() == currentDisplay) {
			prevDisplay->onExit();
		} else {
			currentDisplay->init(prevDisplay);
		}
	}
}

void Updater::openPlayerDisplays() {
	// If player is alive, but no level change, nothing happens here.
	if (player->isRemoved() && Renderer::readyToRenderGameplay && !Bed::inBed(player)) {
		// Makes delay between death and death menu.
		World::playerDeadTime++;
		if (World::playerDeadTime > 60) {
			setDisplay(new PlayerDeathDisplay());
		}
	} else if (World::pendingLevelChange != 0) {
		setDisplay(new LevelTransitionDisplay(World::pendingLevelChange));
		World::pendingLevelChange = 0;
	}
}

void Updater::tick() {
	SaveWriter::poll();
	ModScripts::startTick();

	if (input->getMappedKey(u"FULLSCREEN"_s)->isClicked()) {
		FULLSCREEN = !FULLSCREEN;
		Updater::updateFullscreen();
	}

	if (input->getMappedKey(u"screenshot"_s)->isClicked()) {
		screenshot++;
	}

	updateDisplays();

	Level* level = levels[currentLevel];
	if (Bed::sleeping()) {
		// IN BED
		if (gamespeed != 20) {
			gamespeed = 20;
		}
		if (tickCount > sleepEndTime) {
			Logging::WORLD->trace(box(u"Passing midnight in bed."_s));
			pastDay1 = true;
			tickCount = 0;
		}
		if (tickCount <= sleepStartTime && tickCount >= sleepEndTime) { // It has reached morning.
			Logging::WORLD->trace(box(u"Reached morning, getting out of bed."_s));
			gamespeed = 1;
			Bed::restorePlayers();
		}
	}

	const bool running = !paused || Host::hasGuests(); // The world does not wait for the menus of one player.

	// Auto-save tick; marks when to do autosave.
	if (running) {
		asTick++;
		unsavedTicks++;
	}
	if (asTick > astime) {
		if (unbox<bool>(Settings::get(u"autosave"_s)) && !gameOver && player->health > 0) {
			new Save(WorldSelectDisplay::getWorldName());
		}

		asTick = 0;
	}

	// Increment tickCount if the game is not paused
	if (running) {
		const int length = ModRules::get().dayLength;
		dayRest += 100;
		if (dayRest >= length) {
			setTime(tickCount + dayRest / length);
			dayRest %= length;
		}
		ModEvent::tick();
	}

	// SCORE MODE ONLY

	if (isMode(u"minicraft.settings.mode.score"_s) && (!paused && !gameOver)) {
		if (scoreTime <= 0) { // GAME OVER
			gameOver = true;
			setDisplay(new EndGameDisplay());
		}

		scoreTime--;
	}

	if (updateNoteTick) {
		notetick++;
	}

	Sound::tick();

	Level* tickedLevel = nullptr;

	// This is the general action statement thing! Regulates menus, mostly.
	if (!platform::Window::hasFocus()) {
		input->releaseAll();
	}
	if (platform::Window::hasFocus()) {
		gameTime++;

		TouchControls::tick();
		input->tick(); // INPUT TICK; no other class should call this, I think...especially the *Menu classes.
		TutorialDisplayHandler::tick(input);
		ModInterface::tick();
		AdvancementElement::AdvancementTrigger::tick();

		if (currentDisplay != nullptr) {
			// A menu is active.
			if (player != nullptr) {
				player->tick();
			} // It is CRUCIAL that the player is ticked HERE, before the menu is ticked. I'm not quite sure why... the menus break otherwise, though.
			currentDisplay->tick(input);
			paused = true;
		} else {
			// No menu, currently.
			paused = false;

			openPlayerDisplays();

			player->tick(); // Ticks the player when there's no menu.

			if (level != nullptr) {
				Host::tickLevel(level);
				tickedLevel = level;
				Tile::tickCount++;
			}

			if (currentDisplay == nullptr && input->getMappedKey(u"F3"_s)->isClicked()) { // Shows debug info in upper-left
				Renderer::showDebugInfo = !Renderer::showDebugInfo;
			}

			// For debugging only
			{
				// Quick Level change: move the player for -1, or 1 levels
				if (isMode(u"minicraft.settings.mode.creative"_s) && input->getMappedKey(u"SHIFT-S"_s)->isClicked()) {
					Game::setDisplay(new LevelTransitionDisplay(-1));
				} else if (isMode(u"minicraft.settings.mode.creative"_s) && input->getMappedKey(u"SHIFT-W"_s)->isClicked()) {
					Game::setDisplay(new LevelTransitionDisplay(1));
				}

				if (input->getMappedKey(u"F3-L"_s)->isClicked()) {
					// Print all players on all levels, and their coordinates.
					Logging::WORLD->info(box(u"Printing players on all levels."_s));
					for (Level* value : levels) {
						if (value == nullptr) {
							continue;
						}
						value->printEntityLocs(Class::of<Player>());
					}
				}

				// Host-only cheats.
				if (input->getMappedKey(u"F3-T-1"_s)->isClicked()) {
					changeTimeOfDay(Updater::Time::Morning);
				}
				if (input->getMappedKey(u"F3-T-2"_s)->isClicked()) {
					changeTimeOfDay(Updater::Time::Day);
				}
				if (input->getMappedKey(u"F3-T-3"_s)->isClicked()) {
					changeTimeOfDay(Updater::Time::Evening);
				}
				if (input->getMappedKey(u"F3-T-4"_s)->isClicked()) {
					changeTimeOfDay(Updater::Time::Night);
				}

				String prevMode = unbox<String>(Settings::get(u"mode"_s));
				if (input->getMappedKey(u"F3-F4-2"_s)->isClicked()) {
					Settings::set(u"mode"_s, box(u"minicraft.settings.mode.creative"_s));
					Logging::WORLDNAMED->trace(u"Game mode changed from {} into {}."_s,
						Array<Object*> {box(prevMode), box(u"minicraft.settings.mode.creative"_s)});
				}
				if (input->getMappedKey(u"F3-F4-1"_s)->isClicked()) {
					Settings::set(u"mode"_s, box(u"minicraft.settings.mode.survival"_s));
					Logging::WORLDNAMED->trace(u"Game mode changed from {} into {}."_s,
						Array<Object*> {box(prevMode), box(u"minicraft.settings.mode.survival"_s)});
				}
				if (input->getMappedKey(u"F3-F4-3"_s)->isClicked()) {
					Settings::set(u"mode"_s, box(u"minicraft.settings.mode.score"_s));
					Logging::WORLDNAMED->trace(
						u"Game mode changed from {} into {}."_s, Array<Object*> {box(prevMode), box(u"minicraft.settings.mode.score"_s)});
				}

				if (isMode(u"minicraft.settings.mode.score"_s) && input->getMappedKey(u"F3-SHIFT-T"_s)->isClicked()) {
					scoreTime = normSpeed * 5; // 5 seconds
				}

				float prevSpeed = gamespeed;
				if (input->getMappedKey(u"F3-S-0"_s)->isClicked()) {
					gamespeed = 1;
					Logging::WORLDNAMED->trace(u"Tick speed reset from {} into 1."_s, Array<Object*> {box(prevSpeed)});
				}
				if (input->getMappedKey(u"F3-S-equals"_s)->isClicked()) {
					if (gamespeed < 1) {
						gamespeed *= 2;
					} else if (normSpeed * gamespeed < 2000) {
						gamespeed++;
					}
					Logging::WORLDNAMED->trace(u"Tick speed increased from {} into {}."_s, Array<Object*> {box(prevSpeed), box(gamespeed)});
				}
				if (input->getMappedKey(u"F3-S-minus"_s)->isClicked()) {
					if (gamespeed > 1) {
						gamespeed--;
					} else if (normSpeed * gamespeed > 5) {
						gamespeed /= 2;
					}
					Logging::WORLDNAMED->trace(u"Tick speed decreased from {} into {}."_s, Array<Object*> {box(prevSpeed), box(gamespeed)});
				}

				if (input->getMappedKey(u"F3-h"_s)->isClicked()) {
					player->health--;
				}
				if (input->getMappedKey(u"F3-b"_s)->isClicked()) {
					player->hunger--;
				}

				if (input->getMappedKey(u"F3-M-0"_s)->isClicked()) {
					player->moveSpeed = 1;
				}
				if (input->getMappedKey(u"F3-M-equals"_s)->isClicked()) {
					player->moveSpeed++;
				}
				if (input->getMappedKey(u"F3-M-minus"_s)->isClicked() && player->moveSpeed > 1) {
					player->moveSpeed--;
				} // -= 0.5D;

				if (input->getMappedKey(u"F3-u"_s)->isClicked()) {
					levels[currentLevel]->setTile(player->x >> 4, player->y >> 4, Tiles::get(u"Stairs Up"_s));
				}
				if (input->getMappedKey(u"F3-d"_s)->isClicked()) {
					levels[currentLevel]->setTile(player->x >> 4, player->y >> 4, Tiles::get(u"Stairs Down"_s));
				}
			} // End debug only cond.
		} // End "menu-null" conditional
	} // End hasfocus conditional

	Host::tick(tickedLevel);
	Client::tick();
}

void Updater::setTime(int ticks) {
	if (ticks < Updater::Time::Morning->tickTime) {
		ticks = 0;
	} // Error correct
	if (ticks < Updater::Time::Day->tickTime) {
		time = 0;
	} else if (ticks < Updater::Time::Evening->tickTime) {
		// Morning
		time = 1;
	} else if (ticks < Updater::Time::Night->tickTime) {
		// Day
		time = 2;
	} else if (ticks < dayLength) {
		// Evening
		time = 3;
	} else {
		// Night
		// Back to morning
		time = 0;
		ticks = 0;
		pastDay1 = true;
	}
	tickCount = ticks;
}

void Updater::changeTimeOfDay(Updater::Time* t) {
	setTime(t->tickTime);
}

void Updater::changeTimeOfDay(int t) {
	Array<Updater::Time*> times = Updater::Time::values();
	if (t > 0 && t < times.length) {
		changeTimeOfDay(times[t]);
	} else {
		// It just references the other one.

		Logging::WORLD->info(box(u"Time "_s + t + u" does not exist."_s));
	}
}

Updater::Time* Updater::getTime() {
	Array<Updater::Time*> times = Updater::Time::values();
	return times[time];
}

void Updater::notifyAll(String msg) {
	notifyAll(msg, 0);
}

void Updater::notifyAll(String msg, int notetick) {
	msg = Localization::getLocalized(msg, Array<Object*>());
	Host::forEachPlayer([&]() {
		notifications->add(msg);
		Updater::notetick = notetick;
	});
}

Updater::Time* Updater::Time::Morning = nullptr;
Updater::Time* Updater::Time::Day = nullptr;
Updater::Time* Updater::Time::Evening = nullptr;
Updater::Time* Updater::Time::Night = nullptr;

Array<Updater::Time*> Updater::Time::values() {
	return {Morning, Day, Evening, Night};
}

Updater::Time* Updater::Time::valueOf(String name) {
	return enumValueOf(values(), name);
}

void Updater::Time::initClass() {
	static bool initialized = false;
	if (initialized)
		return;
	initialized = true;

	Morning = new Updater::Time(u"Morning"_s, 0, 0);
	Day = new Updater::Time(u"Day"_s, 1, dayLength / 4);
	Evening = new Updater::Time(u"Evening"_s, 2, dayLength / 2);
	Night = new Updater::Time(u"Night"_s, 3, dayLength / 4 * 3);
}

Updater::Time::Time(String enumName, int enumOrdinal, int ticks) : Enum(enumName, enumOrdinal) {
	tickTime = ticks;
}

} // namespace minicraft

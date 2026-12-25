#pragma once

#include "minicraft/gfx/Screen.h"
#include "minicraft/screen/Display.h"
#include "minicraft/screen/entry/SelectEntry.h"
#include "minicraft/util/Quest.h"
#include "platform/Platform.h"
#include "runtime/Runtime.h"

namespace minicraft {

class Action;
class InputHandler;
class Menu;
class MinicraftImage;
class Rectangle;

class QuestsDisplay : public Display {
public:
	class SeriesInformationDisplay;
	class CustomSelectEntry;
	class CustomScreen;

private:
	/**
	 * Unlocked but uncompleted.
	 */
	static HashSet<Quest*>* displayableQuests; // Temp set. Refreshed anytime.
	static HashSet<Quest::QuestSeries*>* series;
	Array<Array<SelectEntry*>> seriesEntries;
	int selectedEntry = 0;
	Array<Array<Quest::QuestSeries*>> entrySeries;
	int previousSelection = 0;
	static void loadQuestFile(String filename);
	static void loadSeries(String key, JSONObject* json);
	static Quest* loadQuest(String key, JSONObject* json);

public:
	static void refreshDisplayableQuests();

private:
	void reloadEntries();

public:
	QuestsDisplay();
	class SeriesInformationDisplay : public Display {
	public:
		class SeriesQuestViewerDisplay;

		explicit SeriesInformationDisplay(Quest::QuestSeries* series);
		class SeriesQuestViewerDisplay : public Display {
		public:
			class QuestInformationDisplay;

		private:
			static constexpr int entryPadding = 3;
			static constexpr int entryGap = 5; // 2x for y-axis only when between entries.
			Array<Menu*> menus;
			Array<Array<Quest*>> questsTree;
			Array<Array<Rectangle*>> treeDimensions;
			HashMap<Quest*, Quest*>* parents = nullptr;
			int rasterWidth = 0;
			int rasterHeight = 0;
			int rasterX = 0;
			int rasterY = 0;
			MinicraftImage* image = nullptr;
			Array<int> rasterPixels;
			Screen* simulatedRasterScreen = nullptr;
			int cursorX = 0;
			int cursorY = 0;
			int xScroll = 0;
			int yScroll = 0;
			bool inBrowsing = false; // Simple check;

		public:
			explicit SeriesQuestViewerDisplay(Quest::QuestSeries* series);
			void tick(InputHandler* input) override;

		private:
			void scrollIfNeeded();

		public:
			void render(Screen* screen) override;

		private:
			void renderRaster();

		public:
			void renderRasterPixel(int x, int y, int color);

			// Parts of Bresenham's line algorithm
			void plotLineLow(int x0, int y0, int x1, int y1, IntPredicate* yRange, int color);
			void plotLineHigh(int x0, int y0, int x1, int y1, IntPredicate* yRange, int color);
			void plotLine(int x0, int y0, int x1, int y1, IntPredicate* yRange, int color);
			class QuestInformationDisplay : public Display {
			public:
				explicit QuestInformationDisplay(Quest* quest);
			};
		};
	};

	static HashSet<Quest*>* getDisplayableQuests();
	static HashSet<Quest::QuestSeries*>* getSeries() { return series; }
	static void resetGameQuests();

private:
	static void resetGameQuests(bool update);

public:
	static void load(JSONObject* json);

	/**
	 * Saving and writing all data into the given JSONObject.
	 */
	static void save(JSONObject* json);
	void tick(InputHandler* input) override;

private:
	void updateEntries();

public:
	/** Runs the static initializers of this class once. */
	static void initClass();

	class CustomSelectEntry : public SelectEntry {
		QuestsDisplay* outer;
		bool isCompleted;
		bool isUnlocked;

	public:
		CustomSelectEntry(QuestsDisplay* outer, bool isCompleted, bool isUnlocked, String text, Action* onSelect, bool localize);
		int getColor(bool isSelected) override;
	};

	class CustomScreen : public Screen {
		QuestsDisplay::SeriesInformationDisplay::SeriesQuestViewerDisplay* outer;

	public:
		CustomScreen(QuestsDisplay::SeriesInformationDisplay::SeriesQuestViewerDisplay* outer, platform::Image* image);
		void render(int xp, int yp, int xt, int yt, int bits, MinicraftImage* sheet, int whiteTint, bool fullbright, int color) override;
		using Screen::render;
	};
};

} // namespace minicraft

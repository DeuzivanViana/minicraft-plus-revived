#pragma once

#include "dev/editor/MouseTool.h"
#include "dev/editor/Panel.h"
#include "dev/editor/Selection.h"
#include "dev/editor/WorldView.h"

namespace dev {

/** The interface of the mod: a toolbar and panels around the game. */
class Editor : public Object {
	ArrayList<Panel*>* panels = new ArrayList<Panel*>();
	Selection* selection = new Selection();
	MouseTool* mouseTool = new MouseTool();
	WorldView* view = new WorldView();
	bool resetLayout = false;

public:
	Editor();

	void placeGame(SDL_FRect& area) { view->place(area); }
	/** @param open Set to false when the user closes the editor. */
	void draw(SDL_Renderer* renderer, bool& open);

private:
	void drawMenuBar(bool& open);
	void drawToolbar();
	void drawStatusBar();
	void buildLayout(ImGuiID dockSpace);
};

} // namespace dev

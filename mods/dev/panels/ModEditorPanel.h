#pragma once

#include "dev/editor/Panel.h"
#include "dev/game/ModEditor.h"

namespace dev {

/** Edits the text files of mods, creates mods, and adds items, blocks and creatures to them. The game shows each change right after it is saved. */
class ModEditorPanel : public Panel {
	std::string mod, file;
	std::string text, savedText; // Of the open file
	std::string message;
	bool failed = false;
	char newId[33] = "", newName[41] = "", newFile[60] = "scripts/";

	// The form for new content
	char name[41] = "", title[41] = "", behind[41] = "", drop[41] = "";
	ModEditor::ItemForm item;
	ModEditor::TileForm tile;
	ModEditor::CreatureForm creature;
	int itemType = 0, itemTool = 0, tileTool = 0, creatureSize = 0;
	float color[3] = {.2f, .45f, .8f};

	template <class F> bool attempt(const char* done, F action);
	void open(const std::string& path);
	void save();
	void loadAgain();
	bool isChanged() { return text != savedText; }
	int readColor();
	void drawChoice();
	void drawFile();
	void drawItemForm();
	void drawTileForm();
	void drawCreatureForm();
	void drawCommonFields();

public:
	const char* getTitle() override { return "Mod editor"; }
	Place getPlace() override { return BOTTOM; }
	bool needsWorld() override { return false; }
	void draw(SDL_Renderer* renderer) override;
};

} // namespace dev

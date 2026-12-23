#pragma once

#include "minicraft/screen/entry/ListEntry.h"
#include "runtime/Runtime.h"

namespace minicraft {

class ChangeListener;
class InputHandler;

class ArrayEntry : public ListEntry {
	String label;
	Array<Object*> options;
	Array<bool> optionVis;
	int selection = 0;
	bool wrap = false;
	bool localize = false;
	ChangeListener* changeAction = nullptr;

public:
	ArrayEntry(String label, Array<Object*> options);
	ArrayEntry(String label, bool wrap, Array<Object*> options);
	ArrayEntry(String label, bool wrap, bool localize, Array<Object*> options);
	void setSelection(int idx);
	virtual void setValue(Object* value);

protected:
	String getLabel();
	virtual String getLocalizationOption(Object* option);

public:
	int getSelection();
	Object* getValue();
	bool valueIs(Object* value);

private:
	int getIndex(Object* value);

public:
	void setValueVisibility(Object* value, bool visible);
	bool getValueVisibility(Object* value);
	void tick(InputHandler* input) override;

private:
	void moveSelection(int dir);

public:
	int getWidth() override;
	String toString() override;
	void setChangeAction(ChangeListener* l);
};

} // namespace minicraft

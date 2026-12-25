#pragma once

#include "runtime/Runtime.h"
#include "script/Environment.h"

namespace minicraft {

class Item;

/** Values that more than one part of the API of scripts gives or reads. */
namespace api {

constexpr int MAX_NAME = 100;

/** The name of an item as players read it, without its number. */
std::string titleOf(Item* item);
/** A table that describes an item, or nil for null. The index starts at 1, or is 0 to leave it out. */
script::Value itemOf(Item* item, int index);
/** The name of an action or a key, for `InputHandler`. */
String readAction(const script::Arguments& arguments, size_t index);

} // namespace api
} // namespace minicraft

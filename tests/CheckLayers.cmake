# Checks that no layer uses one above it: runtime, then platform and script, then minicraft, then the mods. Only script knows Luau.
# Usage: cmake -DSOURCE=<repository> -P CheckLayers.cmake

function(refuse FOLDER PATTERN)
	file(GLOB_RECURSE FILES ${SOURCE}/${FOLDER}/*.h ${SOURCE}/${FOLDER}/*.cpp)
	if(NOT FILES)
		message(FATAL_ERROR "There are no files in ${FOLDER}")
	endif()
	foreach(FILE ${FILES})
		file(STRINGS ${FILE} LINES REGEX "^#include \"(${PATTERN})")
		foreach(LINE ${LINES})
			message(SEND_ERROR "${FILE}: ${LINE}")
		endforeach()
	endforeach()
endfunction()

refuse(src/runtime "platform/|script/|minicraft/|dev/|lua")
refuse(src/platform "script/|minicraft/|dev/|lua")
refuse(src/script "platform/|minicraft/|dev/")
refuse(src/minicraft "dev/|imgui|lua")

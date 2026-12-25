# Checks that no layer uses one above it: runtime, then platform, then minicraft, then the mods.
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

refuse(src/runtime "platform/|minicraft/|dev/")
refuse(src/platform "minicraft/|dev/")
refuse(src/minicraft "dev/|imgui")

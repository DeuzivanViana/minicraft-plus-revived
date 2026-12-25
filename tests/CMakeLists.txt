# The automated tests, in one executable. CTest runs each `TEST` on its own.

file(GLOB TEST_SOURCES CONFIGURE_DEPENDS *.cpp *.h)
# The part of the developer mode that writes files needs no window, so it can be tested too.
add_executable(minicraft-tests ${TEST_SOURCES} ${CMAKE_SOURCE_DIR}/mods/dev/game/ModEditor.cpp)
target_include_directories(minicraft-tests PRIVATE ${CMAKE_SOURCE_DIR}/mods)
target_link_libraries(minicraft-tests PRIVATE minicraft-core)
target_compile_definitions(minicraft-tests PRIVATE TEST_REFERENCE_FOLDER="${CMAKE_CURRENT_SOURCE_DIR}/reference"
	TEST_EXAMPLE_MOD="${CMAKE_SOURCE_DIR}/mods/example"
	TEST_INTERFACE_MOD="${CMAKE_SOURCE_DIR}/mods/interface")
add_custom_target(minicraft-test-data ALL # Each time, because changes of the data do not build anything else.
	COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/data ${CMAKE_CURRENT_BINARY_DIR}/data)

foreach(SOURCE ${TEST_SOURCES})
	file(STRINGS ${SOURCE} LINES REGEX "^TEST\\(")
	foreach(LINE ${LINES})
		string(REGEX REPLACE "^TEST\\(([a-z0-9_]+)\\).*" "\\1" NAME ${LINE})
		add_test(NAME ${NAME} COMMAND minicraft-tests ${NAME})
		if(NAME MATCHES "_is_short$") # It measures time, so other tests must not take the processor from it.
			set_tests_properties(${NAME} PROPERTIES RUN_SERIAL ON)
		endif()
	endforeach()
endforeach()

add_test(NAME layers_are_respected COMMAND ${CMAKE_COMMAND} -DSOURCE=${CMAKE_SOURCE_DIR} -P ${CMAKE_CURRENT_SOURCE_DIR}/CheckLayers.cmake)

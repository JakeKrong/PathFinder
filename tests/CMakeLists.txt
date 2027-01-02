# Tests: unit tests for engine and game.

add_executable(pathfinder_tests)

target_sources(pathfinder_tests
	PRIVATE
		geometry_tests.cpp
		ecs_tests.cpp
		sparse_set_tests.cpp
		query_tests.cpp
		command_buffer_tests.cpp
		system_list_tests.cpp
		event_queue_tests.cpp
)

target_link_libraries(pathfinder_tests PRIVATE
	engine
	game
	Catch2::Catch2WithMain
)

target_compile_options(pathfinder_tests PRIVATE
	$<$<CXX_COMPILER_ID:MSVC>:/W4 /permissive->
	$<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic>
)

# Register every TEST_CASE with CTest individually, so CI shows each test by name.
# PRE_TEST lists the tests when ctest runs instead of at build time, so a crashing test binary
# (or a missing sanitizer runtime) fails the test run rather than the build.
list(APPEND CMAKE_MODULE_PATH "${catch2_SOURCE_DIR}/extras")
include(Catch)
catch_discover_tests(pathfinder_tests DISCOVERY_MODE PRE_TEST)

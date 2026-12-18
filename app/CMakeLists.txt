# App: window, input mapping, rendering, audio, UI, debug view, main.
# Should be only that connects to SFML

add_executable(app)
set_target_properties(app PROPERTIES OUTPUT_NAME "PathFinder")

target_sources(app
	PRIVATE
		src/main.cpp
)

target_link_libraries(app PRIVATE
	game
	SFML::Graphics
	SFML::Window
	SFML::System
	SFML::Audio
)

target_compile_options(app PRIVATE
	$<$<CXX_COMPILER_ID:MSVC>:/W4 /permissive->
	$<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic>
)

# Asset staging, skipped until an assets folder exists.
if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets")
	add_custom_target(app_assets
		COMMAND ${CMAKE_COMMAND} -E copy_directory
			"${CMAKE_CURRENT_SOURCE_DIR}/assets"
			"$<TARGET_FILE_DIR:app>/assets"
		COMMENT "Staging assets"
	)
	add_dependencies(app app_assets)
endif()

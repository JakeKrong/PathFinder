# Game: components, pure gameplay rules, systems.
# Depends on engine only (No SFML)

add_library(game STATIC)

target_sources(game
	PRIVATE
		src/placeholder.cpp
)

target_include_directories(game PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# PUBLIC: game's headers will include engine's, so whoever links game needs engine too
target_link_libraries(game PUBLIC engine)

target_compile_options(game PRIVATE
	$<$<CXX_COMPILER_ID:MSVC>:/W4 /permissive->
	$<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic>
)

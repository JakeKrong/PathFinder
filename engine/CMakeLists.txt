# Engine: ECS, maths, geometry, pathfinding, thread pool. (Standard library only)

add_library(engine STATIC)

target_sources(engine
	PRIVATE
		src/Geometry.cpp
		src/ecs/CommandBuffer.cpp
		src/ecs/EntityManager.cpp
		src/ecs/Registry.cpp
		src/ecs/SystemList.cpp
)

# PUBLIC: anything linking engine gets these headers, included as "engine/..."
target_include_directories(engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(engine PUBLIC glm::glm)

target_compile_features(engine PUBLIC cxx_std_23)
target_compile_options(engine PRIVATE
	$<$<CXX_COMPILER_ID:MSVC>:/W4 /permissive->
	$<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic>
)

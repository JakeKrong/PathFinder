cmake_minimum_required (VERSION 3.25)
project("PathFinder" VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(cmake/Sanitizers.cmake)

#Fetch SFML
include (FetchContent)
FetchContent_Declare(
	sfml
	GIT_REPOSITORY https://github.com/SFML/SFML.git
	GIT_TAG 3.1.0
)

#Fetch GLM
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.3
)

#Fetch Catch2
FetchContent_Declare(
	Catch2
	GIT_REPOSITORY https://github.com/catchorg/catch2
	GIT_TAG v3.16.1
)

FetchContent_MakeAvailable(sfml Catch2 glm)

enable_testing()

# Include subdirectories
add_subdirectory("engine")
add_subdirectory("game")
add_subdirectory("app")
add_subdirectory("tests")
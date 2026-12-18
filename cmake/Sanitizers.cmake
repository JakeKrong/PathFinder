# AddressSanitizer switch turned on by the x64-debug-asan preset.

# To include from CMakeLists.txt after the hot-reload policy block and before
# FetchContent_MakeAvailable so that SFML and Catch2 are built with the same flags
# (MSVC refuses to link ASan and non-ASan standard-library containers together).

option(PATHFINDER_ENABLE_ASAN "Build everything with AddressSanitizer" OFF)

if (PATHFINDER_ENABLE_ASAN)
	if (MSVC)
		add_compile_options(/fsanitize=address)
		# ASan is incompatible with Edit and Continue (/ZI) and incremental linking
		set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>")
		add_link_options(/INCREMENTAL:NO)
	else()
		add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
		add_link_options(-fsanitize=address,undefined)
	endif()
endif()

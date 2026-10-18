cmake_minimum_required(VERSION 3.16)
project(tfx3view VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(TFX3VIEW_BUILD_3VIEW "Build 3View (SDL/GLES2)" ON)
option(TFX3VIEW_BUILD_TFXPLORER "Build TFXplorer (SDL/GLES2, EF2000)" ON)

if(UNIX AND NOT APPLE)
	find_package(SDL2 REQUIRED)
	# Nix may not export SDL2::SDL2; fall back to pkg-config variables.
	if(NOT TARGET SDL2::SDL2)
		find_package(PkgConfig REQUIRED)
		pkg_check_modules(SDL2 REQUIRED sdl2)
	endif()
	find_library(GLESV2_LIBRARY GLESv2 REQUIRED)
endif()

string(TIMESTAMP TFX3VIEW_BUILD_STAMP "%Y-%m-%d %H:%M")

function(tfx3view_defs target)
	target_compile_definitions(${target} PRIVATE
		$<$<PLATFORM_ID:Linux>:COMPILED_FOR_LINUX>
		$<$<PLATFORM_ID:Windows>:COMPILED_FOR_WINDOWS>
		COMPILED_TO_EXECUTABLE
		"TFX3VIEW_BUILD_STAMP=\"${TFX3VIEW_BUILD_STAMP}\""
	)
	if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|amd64|AMD64")
		target_compile_definitions(${target} PRIVATE COMPILED_FOR_X86_64)
	elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "i.86")
		target_compile_definitions(${target} PRIVATE COMPILED_FOR_X86)
	endif()
	target_include_directories(${target} PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}
		${CMAKE_CURRENT_SOURCE_DIR}/framework
		${CMAKE_CURRENT_SOURCE_DIR}/libTFX
		${CMAKE_CURRENT_SOURCE_DIR}/3View
	)
	if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
		target_compile_options(${target} PRIVATE
			-Wall -Wextra -Wno-unused-parameter -fexceptions
			-msse2
			-Wno-error
			# Legacy fixed-point / MSVC-style code intentionally narrows
			-Wno-narrowing
			-Wno-sign-compare
			-Wno-ignored-qualifiers
		)
	endif()
endfunction()

set(FRAMEWORK_PORTABLE
	framework/framework.cpp framework/Math.cpp framework/Memory.cpp
	framework/Text.cpp "framework/Text format.cpp" framework/Graphics.cpp
	"framework/output streams.cpp"
)
set(FRAMEWORK_LINUX
	framework/posix/StandardOutputStream.cpp
	framework/posix/MappedFile.cpp
)
set(LIBTFX_SOURCES
	libTFX/libTFX.cpp libTFX/FileSystem.cpp
	"libTFX/ADF Shape.cpp" "libTFX/ADF Supershape.cpp" "libTFX/ADF SupershapeList.cpp"
	"libTFX/ADF World.cpp" "libTFX/ADF Borders.cpp" "libTFX/ADF TargetList.cpp"
	"libTFX/ADF INI.cpp" "libTFX/ADF ASC.cpp" "libTFX/ADF TXT.cpp"
	libTFX/ShapeList.cpp
	"libTFX/EF2000 World.cpp" "libTFX/EF2000 SupershapeList.cpp" "libTFX/EF2000 TargetList.cpp"
	"libTFX/EF2000 DAT.cpp" "libTFX/EF2000v2 DAT.cpp" "libTFX/SEF2000 DAT.cpp" "libTFX/TAW DAT.cpp"
)

if(TFX3VIEW_BUILD_3VIEW AND UNIX AND NOT APPLE)
	add_executable(3view
		${FRAMEWORK_PORTABLE} ${FRAMEWORK_LINUX} ${LIBTFX_SOURCES}
		"3View/ThreeView GLES2Rasterizer.cpp"
		3View/main_sdl.cpp
	)
	tfx3view_defs(3view)
	if(TARGET SDL2::SDL2)
		target_link_libraries(3view PRIVATE SDL2::SDL2 ${GLESV2_LIBRARY} m dl pthread)
	else()
		target_include_directories(3view PRIVATE ${SDL2_INCLUDE_DIRS})
		target_link_libraries(3view PRIVATE ${SDL2_LIBRARIES} ${GLESV2_LIBRARY} m dl pthread)
	endif()
	install(TARGETS 3view RUNTIME DESTINATION bin)
endif()

if(TFX3VIEW_BUILD_TFXPLORER AND UNIX AND NOT APPLE)
	add_executable(tfxplorer
		${FRAMEWORK_PORTABLE} ${FRAMEWORK_LINUX} ${LIBTFX_SOURCES}
		"3View/ThreeView GLES2Rasterizer.cpp"
		TFXplorer/tfxplorer_portable.cpp
		TFXplorer/main_sdl.cpp
	)
	tfx3view_defs(tfxplorer)
	if(TARGET SDL2::SDL2)
		target_link_libraries(tfxplorer PRIVATE SDL2::SDL2 ${GLESV2_LIBRARY} m dl pthread)
	else()
		target_include_directories(tfxplorer PRIVATE ${SDL2_INCLUDE_DIRS})
		target_link_libraries(tfxplorer PRIVATE ${SDL2_LIBRARIES} ${GLESV2_LIBRARY} m dl pthread)
	endif()
	install(TARGETS tfxplorer RUNTIME DESTINATION bin)
endif()

message(STATUS "tfx3view system=${CMAKE_SYSTEM_NAME} proc=${CMAKE_SYSTEM_PROCESSOR}")

# ---------------------------------------------------------------------------
# tfxdat — DAT archive list / extract / dump (no SDL, no Rasterizer)
# ---------------------------------------------------------------------------
# Only the DAT stack + framework. Full LIBTFX_SOURCES pulls ADF Shape /
# executeBytecode which need a Rasterizer implementation (3view only).
set(TFXDAT_SOURCES
	${FRAMEWORK_PORTABLE} ${FRAMEWORK_LINUX}
	"libTFX/TAW DAT.cpp"
	"libTFX/EF2000 DAT.cpp"
	"libTFX/EF2000v2 DAT.cpp"
	"libTFX/SEF2000 DAT.cpp"
	tools/tfxdat.cpp
)
add_executable(tfxdat ${TFXDAT_SOURCES})
tfx3view_defs(tfxdat)
target_link_libraries(tfxdat PRIVATE m dl pthread)
install(TARGETS tfxdat RUNTIME DESTINATION bin)

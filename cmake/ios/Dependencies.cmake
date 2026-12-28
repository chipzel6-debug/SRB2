# iOS third-party dependencies.
#
# Everything is built statically from source so the resulting .app has no
# external dylibs to embed or sign:
#   - zlib 1.3.1 (bundled in libs/zlib)
#   - libpng 1.6.37 (bundled in libs/libpng-src)
#   - SDL2 2.32.10 (UIKit video/audio, MFi game controllers)
#   - SDL2_mixer 2.8.2 (Vorbis via STB, MP3 via minimp3, FLAC via drflac, WAVE)
#
# The SDL libraries are fetched by FetchContent into the build directory.
# Nothing here runs for non-iOS builds.

if(NOT SRB2_CONFIG_IOS)
	return()
endif()

message(STATUS "iOS: configuring bundled dependencies (zlib, libpng, SDL2, SDL2_mixer)")

include(FetchContent)

# ---------------------------------------------------------------------------
# zlib
# ---------------------------------------------------------------------------
# Build the copy of zlib 1.3.1 that is already bundled with SRB2 as a static
# library. Its upstream CMakeLists renames zconf.h in the source tree during an
# out-of-source configure and also creates an unused shared library, so compile
# the sources directly instead.
set(SRB2_ZLIB_DIR "${CMAKE_SOURCE_DIR}/libs/zlib")
add_library(SRB2_zlib STATIC
	"${SRB2_ZLIB_DIR}/adler32.c"
	"${SRB2_ZLIB_DIR}/compress.c"
	"${SRB2_ZLIB_DIR}/crc32.c"
	"${SRB2_ZLIB_DIR}/deflate.c"
	"${SRB2_ZLIB_DIR}/gzclose.c"
	"${SRB2_ZLIB_DIR}/gzlib.c"
	"${SRB2_ZLIB_DIR}/gzread.c"
	"${SRB2_ZLIB_DIR}/gzwrite.c"
	"${SRB2_ZLIB_DIR}/inflate.c"
	"${SRB2_ZLIB_DIR}/infback.c"
	"${SRB2_ZLIB_DIR}/inftrees.c"
	"${SRB2_ZLIB_DIR}/inffast.c"
	"${SRB2_ZLIB_DIR}/trees.c"
	"${SRB2_ZLIB_DIR}/uncompr.c"
	"${SRB2_ZLIB_DIR}/zutil.c"
)
target_include_directories(SRB2_zlib PUBLIC "${SRB2_ZLIB_DIR}")
# The bundled zconf.h only includes <unistd.h> (for open/read/write/close and
# off_t) when HAVE_UNISTD_H is set. zlib's own CMake configure sets this, so
# set it here as well. AppleClang rejects the implicit declarations otherwise.
target_compile_definitions(SRB2_zlib PUBLIC HAVE_UNISTD_H)
set_target_properties(SRB2_zlib PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(NOT TARGET ZLIB::ZLIB)
	add_library(ZLIB::ZLIB ALIAS SRB2_zlib)
endif()

# ---------------------------------------------------------------------------
# libpng
# ---------------------------------------------------------------------------
# libs/libpng-src is SRB2's bundled APNG-patched libpng 1.6.37. Its png.h
# includes projects/pngconf.h and projects/pnglibconf.h directly, and the
# upstream CMakeLists.txt does not match that layout. Build the static
# library here from the bundled sources instead of running the upstream
# CMake project.
add_library(SRB2_png STATIC
	"${CMAKE_SOURCE_DIR}/libs/libpng-src/png.c"
	"${CMAKE_SOURCE_DIR}/libs/libpng-src/pngerror.c"
	"${CMAKE_SOURCE_DIR}/libs/libpng-src/pngget.c"
	"${CMAKE_SOURCE_DIR}/libs/libpng-src/pngmem.c"
	"${CMAKE_SOURCE_DIR}/libs/libpng-src/pngpread.c"
	"${CMAKE_SOURCE_DIR}/libs/libpng-src/pngread.c"
	"${CMAKE_SOURCE_DIR}/libs/libpng-src/pngrio.c"
	"${CMAKE_SOURCE_DIR}/libs/libpng-src/pngrtran.c"
	"${CMAKE_SOURCE_DIR}/libs/libpng-src/pngrutil.c"
	"${CMAKE_SOURCE_DIR}/libs/libpng-src/pngset.c"
	"${CMAKE_SOURCE_DIR}/libs/libpng-src/pngtrans.c"
	"${CMAKE_SOURCE_DIR}/libs/libpng-src/pngwio.c"
	"${CMAKE_SOURCE_DIR}/libs/libpng-src/pngwrite.c"
	"${CMAKE_SOURCE_DIR}/libs/libpng-src/pngwtran.c"
	"${CMAKE_SOURCE_DIR}/libs/libpng-src/pngwutil.c"
	# ARM64 NEON implementations. pngpriv.h enables PNG_ARM_NEON_OPT on
	# arm64, and pngrtran.c/pngrutil.c call these functions.
	"${CMAKE_SOURCE_DIR}/libs/libpng-src/arm/arm_init.c"
	"${CMAKE_SOURCE_DIR}/libs/libpng-src/arm/filter_neon_intrinsics.c"
	"${CMAKE_SOURCE_DIR}/libs/libpng-src/arm/palette_neon_intrinsics.c"
)
target_include_directories(SRB2_png PUBLIC "${CMAKE_SOURCE_DIR}/libs/libpng-src")
# pngpriv.h includes <fp.h> for TARGET_OS_MAC, which the iOS SDK defines even
# though it has no <fp.h>. Provide a shim that includes <math.h>.
target_include_directories(SRB2_png PRIVATE "${CMAKE_SOURCE_DIR}/cmake/ios/compat")
set_target_properties(SRB2_png PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(SRB2_png PUBLIC ZLIB::ZLIB)
target_compile_definitions(SRB2_png PRIVATE HAVE_ZLIB)
if(NOT TARGET PNG::PNG)
	add_library(PNG::PNG ALIAS SRB2_png)
endif()

# ---------------------------------------------------------------------------
# SDL2 (static library + SDL2main for the UIKit entry point)
# ---------------------------------------------------------------------------
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL2_DISABLE_INSTALL ON CACHE BOOL "" FORCE)
set(SDL2_DISABLE_SDL2MAIN OFF CACHE BOOL "" FORCE)
# HIDAPI is not used on iOS. Disabling it also avoids the Bluetooth usage
# description requirement that HIDAPI's iOS backend brings.
set(SDL_HIDAPI OFF CACHE BOOL "" FORCE)
set(SDL_HIDAPI_LIBUSB OFF CACHE BOOL "" FORCE)

FetchContent_Declare(SDL2
	GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
	GIT_TAG 5d249570393f7a37e037abf22cd6012a4cc56a71 # release-2.32.10
	GIT_SHALLOW FALSE
)

# SDL2 2.32.10 uses UIApplication.statusBarOrientation to choose window and
# display orientation. That API is a no-op on iOS 27 and returns unknown, so a
# landscape window can get a portrait view frame and the game draws in the
# top-left corner. Patch the fetched SDL2 sources before they are configured.
# The patch is idempotent so restored build caches keep working.
FetchContent_GetProperties(SDL2)
if(NOT sdl2_POPULATED)
	if(POLICY CMP0169)
		cmake_policy(PUSH)
		cmake_policy(SET CMP0169 OLD)
	endif()
	FetchContent_Populate(SDL2)
	if(POLICY CMP0169)
		cmake_policy(POP)
	endif()
endif()

set(SRB2_SDL2_ORIENTATION_PATCH "${CMAKE_CURRENT_LIST_DIR}/patches/sdl2-uikit-orientation.patch")
execute_process(
	COMMAND git apply --reverse --check "${SRB2_SDL2_ORIENTATION_PATCH}"
	WORKING_DIRECTORY "${sdl2_SOURCE_DIR}"
	RESULT_VARIABLE SRB2_SDL2_PATCH_APPLIED
	OUTPUT_QUIET
	ERROR_QUIET
)
if(NOT SRB2_SDL2_PATCH_APPLIED EQUAL 0)
	execute_process(
		COMMAND git apply "${SRB2_SDL2_ORIENTATION_PATCH}"
		WORKING_DIRECTORY "${sdl2_SOURCE_DIR}"
		RESULT_VARIABLE SRB2_SDL2_PATCH_RESULT
	)
	if(NOT SRB2_SDL2_PATCH_RESULT EQUAL 0)
		message(FATAL_ERROR "Failed to apply ${SRB2_SDL2_ORIENTATION_PATCH} to SDL2")
	endif()
endif()

# FetchContent_MakeAvailable() does not add the source directory again after
# an explicit FetchContent_Populate(), so configure SDL2 directly.
add_subdirectory("${sdl2_SOURCE_DIR}" "${sdl2_BINARY_DIR}")

if(DEFINED sdl2_BINARY_DIR)
	set(SDL2_INCLUDE_DIR "${sdl2_BINARY_DIR}/include/SDL2" CACHE PATH "" FORCE)
endif()

# ---------------------------------------------------------------------------
# SDL2_mixer (static, no external codec libraries)
# ---------------------------------------------------------------------------
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_INSTALL OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_DEPS_SHARED OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_VENDORED ON CACHE BOOL "" FORCE)
set(SDL2MIXER_SAMPLES OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_CMD OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_MOD OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_MP3 ON CACHE BOOL "" FORCE)
set(SDL2MIXER_MP3_MINIMP3 ON CACHE BOOL "" FORCE)
set(SDL2MIXER_MP3_MPG123 OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_FLAC ON CACHE BOOL "" FORCE)
set(SDL2MIXER_FLAC_LIBFLAC OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_FLAC_DRFLAC ON CACHE BOOL "" FORCE)
set(SDL2MIXER_VORBIS "STB" CACHE STRING "" FORCE)
set(SDL2MIXER_OPUS OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_WAVPACK OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_WAVE ON CACHE BOOL "" FORCE)
set(SDL2MIXER_MIDI OFF CACHE BOOL "" FORCE)
set(SDL2MIXER_GME OFF CACHE BOOL "" FORCE)

FetchContent_Declare(SDL2_mixer
	GIT_REPOSITORY https://github.com/libsdl-org/SDL_mixer.git
	GIT_TAG b208916aed9250fe434360e6c6a95f0697bb7b01 # release-2.8.2
	GIT_SHALLOW FALSE
)

FetchContent_MakeAvailable(SDL2_mixer)

message(STATUS "iOS: dependencies configured")

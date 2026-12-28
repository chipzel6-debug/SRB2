cmake_minimum_required(VERSION 3.24)
project(simrepro LANGUAGES C OBJC)

if(NOT IOS)
	message(FATAL_ERROR "This test app builds for iOS only.")
endif()

if(NOT DEFINED SDL2_SRC OR NOT EXISTS "${SDL2_SRC}/CMakeLists.txt")
	message(FATAL_ERROR "Set SDL2_SRC to a patched SDL2 2.32.10 source tree.")
endif()

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL2_DISABLE_INSTALL ON CACHE BOOL "" FORCE)
set(SDL2_DISABLE_SDL2MAIN OFF CACHE BOOL "" FORCE)
set(SDL_HIDAPI OFF CACHE BOOL "" FORCE)
set(SDL_HIDAPI_LIBUSB OFF CACHE BOOL "" FORCE)

add_subdirectory("${SDL2_SRC}" "${CMAKE_CURRENT_BINARY_DIR}/sdl2" EXCLUDE_FROM_ALL)

add_executable(simrepro MACOSX_BUNDLE
	simrepro.m
	"${CMAKE_CURRENT_SOURCE_DIR}/../../../src/sdl/ios/i_ios_uikit.m"
)
target_include_directories(simrepro PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../../src/sdl/ios")
target_link_libraries(simrepro PRIVATE SDL2::SDL2main SDL2::SDL2)
target_link_libraries(simrepro PRIVATE
	"-framework UIKit"
	"-framework Foundation"
	"-framework CoreFoundation"
	"-framework CoreGraphics"
	"-framework QuartzCore"
	"-framework CoreVideo"
	"-framework CoreAudio"
	"-framework AudioToolbox"
	"-framework AVFoundation"
	"-framework CoreMotion"
	"-framework GameController"
	"-framework CoreHaptics"
	"-framework Metal"
	"-framework OpenGLES"
)

set_target_properties(simrepro PROPERTIES
	MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Info.plist.in"
	MACOSX_BUNDLE_BUNDLE_NAME "SimRepro"
	MACOSX_BUNDLE_GUI_IDENTIFIER "org.srb2.simrepro"
	MACOSX_BUNDLE_BUNDLE_VERSION "1.0"
	MACOSX_BUNDLE_SHORT_VERSION_STRING "1.0"
	XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "org.srb2.simrepro"
	XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2"
	XCODE_ATTRIBUTE_CODE_SIGN_STYLE "Automatic"
	XCODE_ATTRIBUTE_GENERATE_INFOPLIST_FILE "NO"
	XCODE_ATTRIBUTE_SUPPORTED_PLATFORMS "iphoneos iphonesimulator"
)

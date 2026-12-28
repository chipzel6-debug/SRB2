cmake_minimum_required(VERSION 3.24)
project(simrepro LANGUAGES C OBJC)

if(NOT IOS)
	message(FATAL_ERROR "This test app builds for iOS only.")
endif()

include(FetchContent)

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL2_DISABLE_INSTALL ON CACHE BOOL "" FORCE)
set(SDL2_DISABLE_SDL2MAIN OFF CACHE BOOL "" FORCE)
set(SDL_HIDAPI OFF CACHE BOOL "" FORCE)
set(SDL_HIDAPI_LIBUSB OFF CACHE BOOL "" FORCE)

set(SIM_SDL2_SRC "" CACHE PATH "Pre-fetched SDL2 source directory")
if(SIM_SDL2_SRC AND EXISTS "${SIM_SDL2_SRC}/CMakeLists.txt")
	add_subdirectory("${SIM_SDL2_SRC}" "${CMAKE_BINARY_DIR}/sdl2-build")
else()
	FetchContent_Declare(SDL2
		URL https://github.com/libsdl-org/SDL/archive/5d249570393f7a37e037abf22cd6012a4cc56a71.tar.gz # release-2.32.10
		URL_HASH SHA256=10f1194f8d2e4a73ca1c7c553b3189d0b68ab9ef3544e8d2a268e4429456b373
	)
	FetchContent_MakeAvailable(SDL2)
endif()

set(SRB2_IOS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../../src/sdl/ios")
add_executable(simrepro MACOSX_BUNDLE simrepro.m "${SRB2_IOS_DIR}/i_ios_uikit.m")
target_include_directories(simrepro PRIVATE "${SRB2_IOS_DIR}")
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

set_source_files_properties(
	"${CMAKE_CURRENT_SOURCE_DIR}/LaunchScreen.storyboard"
	TARGET_DIRECTORY simrepro
	PROPERTIES MACOSX_PACKAGE_LOCATION "Resources"
)
target_sources(simrepro PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/LaunchScreen.storyboard")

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

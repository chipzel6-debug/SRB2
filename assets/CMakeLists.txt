## Assets Target Configuration ##

# iOS app bundle: embed the game data files inside SonicRoboBlast2.app.
if(SRB2_CONFIG_IOS)
	if("${SRB2_CONFIG_ASSET_DIRECTORY}" STREQUAL "")
		message(WARNING "SRB2_CONFIG_ASSET_DIRECTORY is not set; the iOS app bundle will not contain game data and cannot start.")
		return()
	endif()

	get_filename_component(SRB2_ASSET_DIRECTORY_ABSOLUTE "${SRB2_CONFIG_ASSET_DIRECTORY}" ABSOLUTE)

	set(SRB2_IOS_ASSETS_REQUIRED
		"srb2.pk3"
		"zones.pk3"
		"characters.pk3"
		"music.pk3"
		"models.dat"
	)
	set(SRB2_IOS_ASSETS_OPTIONAL
		"patch.pk3"
	)
	set(SRB2_IOS_ASSETS_DOCS
		"README.txt"
		"README-SDL.txt"
		"LICENSE.txt"
		"LICENSE-3RD-PARTY.txt"
	)

	# Copy the game data into the .app bundle with a post-build step. Relying
	# on CMake's MACOSX_PACKAGE_LOCATION resource phase did not place these
	# files in the flat iOS bundle root, and a post-build copy works the same
	# way for every Xcode version.
	set(SRB2_IOS_ASSET_COPY_COMMANDS)

	foreach(asset IN LISTS SRB2_IOS_ASSETS_REQUIRED)
		if(NOT EXISTS "${SRB2_ASSET_DIRECTORY_ABSOLUTE}/${asset}")
			message(FATAL_ERROR "Required iOS asset '${asset}' was not found in '${SRB2_ASSET_DIRECTORY_ABSOLUTE}'. "
				"Extract the official SRB2 Full release zip there or set SRB2_CONFIG_ASSET_DIRECTORY to a valid directory.")
		endif()
		list(APPEND SRB2_IOS_ASSET_COPY_COMMANDS
			COMMAND ${CMAKE_COMMAND} -E copy_if_different
				"${SRB2_ASSET_DIRECTORY_ABSOLUTE}/${asset}"
				"$<TARGET_BUNDLE_DIR:SRB2SDL2>/${asset}")
	endforeach()

	foreach(asset IN LISTS SRB2_IOS_ASSETS_OPTIONAL SRB2_IOS_ASSETS_DOCS)
		if(EXISTS "${SRB2_ASSET_DIRECTORY_ABSOLUTE}/${asset}")
			list(APPEND SRB2_IOS_ASSET_COPY_COMMANDS
				COMMAND ${CMAKE_COMMAND} -E copy_if_different
					"${SRB2_ASSET_DIRECTORY_ABSOLUTE}/${asset}"
					"$<TARGET_BUNDLE_DIR:SRB2SDL2>/${asset}")
		endif()
	endforeach()

	# 3D models keep their subdirectory layout (models/PLAY, models/BOSS, ...).
	if(EXISTS "${SRB2_ASSET_DIRECTORY_ABSOLUTE}/models")
		list(APPEND SRB2_IOS_ASSET_COPY_COMMANDS
			COMMAND ${CMAKE_COMMAND} -E copy_directory
				"${SRB2_ASSET_DIRECTORY_ABSOLUTE}/models"
				"$<TARGET_BUNDLE_DIR:SRB2SDL2>/models")
	else()
		message(WARNING "No models directory found in '${SRB2_ASSET_DIRECTORY_ABSOLUTE}'; the iOS build will use sprites instead of 3D models.")
	endif()

	# add_custom_command(TARGET SRB2SDL2 ...) is not allowed here because the
	# SRB2SDL2 target is created in src/. A helper target that depends on
	# SRB2SDL2 runs after the app bundle has been built and copies the data.
	add_custom_target(SRB2_iOS_bundle_assets ALL
		${SRB2_IOS_ASSET_COPY_COMMANDS}
		DEPENDS SRB2SDL2
		COMMENT "Copying SRB2 game data into SonicRoboBlast2.app"
		VERBATIM)

	message(STATUS "iOS: embedding SRB2 assets from ${SRB2_ASSET_DIRECTORY_ABSOLUTE}")
	return()
endif()

if(${CMAKE_SYSTEM} MATCHES Linux)
	# Asset installation isn't part of the Linux target
	return()
endif()

if("${SRB2_CONFIG_ASSET_DIRECTORY}" STREQUAL "")
	message(WARNING "SRB2_CONFIG_ASSET_DIRECTORY is not set, so installation will not contain data files.")
	return()
endif()

get_filename_component(SRB2_ASSET_DIRECTORY_ABSOLUTE "${SRB2_CONFIG_ASSET_DIRECTORY}" ABSOLUTE)

set(SRB2_ASSETS_DOCS
	"README.txt"
	"README-SDL.txt"
	"LICENSE.txt"
	"LICENSE-3RD-PARTY.txt"
)
list(TRANSFORM SRB2_ASSETS_DOCS PREPEND "/")
list(TRANSFORM SRB2_ASSETS_DOCS PREPEND "${SRB2_ASSET_DIRECTORY_ABSOLUTE}")

####################
# POST-V2.2 NOTE: Do not forget to add patch.pk3 to the end of this list!
####################

set(SRB2_ASSETS_GAME
	"srb2.pk3"
	"characters.pk3"
	"zones.pk3"
	"patch.pk3"
	"music.pk3"
	"models.dat"
)
list(TRANSFORM SRB2_ASSETS_GAME PREPEND "/")
list(TRANSFORM SRB2_ASSETS_GAME PREPEND "${SRB2_ASSET_DIRECTORY_ABSOLUTE}")

set(SRB2_ASSETS ${SRB2_ASSETS_DOCS} ${SRB2_ASSETS_GAME})

# Installation

if(${CMAKE_SYSTEM} MATCHES Darwin)
	get_target_property(outname SRB2SDL2 OUTPUT_NAME)
	install(FILES ${SRB2_ASSETS} DESTINATION "${outname}.app/Contents/Resources")
	install(DIRECTORY "${SRB2_ASSET_DIRECTORY_ABSOLUTE}/models" DESTINATION "${outname}.app/Contents/Resources")
	install(FILES ${SRB2_ASSETS_DOCS} DESTINATION .)
else()
	install(FILES ${SRB2_ASSETS} DESTINATION .)
	install(DIRECTORY "${SRB2_ASSET_DIRECTORY_ABSOLUTE}/models" DESTINATION .)
endif()

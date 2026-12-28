#!/usr/bin/env bash
#
# Build the SRB2 iOS app and package it as an IPA.
#
# This script must run on macOS with Xcode and the iOS SDK installed. It
# downloads the official SRB2 asset package for the current version (unless
# --assets-dir is given), configures a CMake/Xcode device build, and packages
# Payload/SonicRoboBlast2.app into an .ipa file.
#
# Usage:
#   scripts/ios/build_ipa.sh [options]
#
# Options:
#   --signed              Build with code signing. Requires DEVELOPMENT_TEAM
#                         in the environment. Optional: CODE_SIGN_IDENTITY
#                         (default "Apple Development"),
#                         PROVISIONING_PROFILE_SPECIFIER,
#                         IOS_ALLOW_PROVISIONING_UPDATES=1.
#   --output PATH         Output .ipa path (default: dist/SRB2-<version>-iOS-<mode>.ipa)
#   --build-dir DIR       CMake build directory (default: build/ios-<mode>)
#   --assets-dir DIR      Directory that already contains srb2.pk3, zones.pk3,
#                         characters.pk3, music.pk3, models.dat and models/
#   --configuration NAME  Xcode configuration (default: Release)
#   --deployment-target V Minimum iOS version (default: 15.0)
#   --bundle-id ID        Bundle identifier (default: org.srb2.ios)
#   -h, --help            Show this help
#
# Without --signed the produced IPA is UNSIGNED. It cannot be installed on a
# stock iPhone/iPad until it is re-signed with a developer certificate, for
# example with AltStore, Sideloadly, or Xcode.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/../.." && pwd)"

SIGNED=0
OUTPUT=""
BUILD_DIR=""
ASSETS_DIR=""
CONFIGURATION="Release"
DEPLOYMENT_TARGET="15.0"
BUNDLE_ID="org.srb2.ios"
RELEASE_VERSION="2.2.15" # only used for the pinned checksum check below

usage() {
	awk 'NR > 1 && /^#/ { sub(/^# ?/, ""); print; next } NR > 1 { exit }' "${BASH_SOURCE[0]}"
}

die() {
	echo "error: $*" >&2
	exit 1
}

while [[ $# -gt 0 ]]; do
	case "$1" in
		--signed)
			SIGNED=1
			shift
			;;
		--output)
			[[ $# -ge 2 ]] || die "--output needs a path"
			OUTPUT="$2"
			shift 2
			;;
		--build-dir)
			[[ $# -ge 2 ]] || die "--build-dir needs a path"
			BUILD_DIR="$2"
			shift 2
			;;
		--assets-dir)
			[[ $# -ge 2 ]] || die "--assets-dir needs a path"
			ASSETS_DIR="$2"
			shift 2
			;;
		--configuration)
			[[ $# -ge 2 ]] || die "--configuration needs a value"
			CONFIGURATION="$2"
			shift 2
			;;
		--deployment-target)
			[[ $# -ge 2 ]] || die "--deployment-target needs a value"
			DEPLOYMENT_TARGET="$2"
			shift 2
			;;
		--bundle-id)
			[[ $# -ge 2 ]] || die "--bundle-id needs a value"
			BUNDLE_ID="$2"
			shift 2
			;;
		-h|--help)
			usage
			exit 0
			;;
		*)
			die "unknown option: $1 (use --help)"
			;;
	esac
done

[[ "$(uname -s)" == "Darwin" ]] || die "this script must run on macOS with Xcode (current system: $(uname -s))"

for tool in cmake xcodebuild xcrun curl unzip ditto zip plutil shasum; do
	command -v "${tool}" >/dev/null 2>&1 || die "required tool '${tool}' was not found"
done

CMAKE_VERSION="$(cmake --version | awk 'NR==1 {print $3}')"
CMAKE_MAJOR="${CMAKE_VERSION%%.*}"
CMAKE_REST="${CMAKE_VERSION#*.}"
CMAKE_MINOR="${CMAKE_REST%%.*}"
if [[ "${CMAKE_MAJOR}" -lt 3 ]] || { [[ "${CMAKE_MAJOR}" -eq 3 ]] && [[ "${CMAKE_MINOR}" -lt 24 ]]; }; then
	die "CMake 3.24 or newer is required (found ${CMAKE_VERSION})"
fi

SRB2_VERSION="$(sed -n 's/^#define SRB2VERSION "\([^"]*\)".*/\1/p' "${ROOT_DIR}/src/version.h" | sed -n '1p')"
[[ -n "${SRB2_VERSION}" ]] || die "could not read SRB2VERSION from src/version.h"

if [[ "${SRB2_VERSION}" == "${RELEASE_VERSION}" ]]; then
	VERSION_NODOTS="$(printf '%s' "${SRB2_VERSION}" | tr -d '.')"
	ASSET_URL="https://github.com/STJr/SRB2/releases/download/SRB2_release_${SRB2_VERSION}/SRB2-v${VERSION_NODOTS}-Full.zip"
	ASSET_SHA256="3eda3080ab87940fca5e4dcd22b8e041dc1d9e65bfe9177bff68383e9bd58a10"
else
	VERSION_NODOTS="$(printf '%s' "${SRB2_VERSION}" | tr -d '.')"
	ASSET_URL="https://github.com/STJr/SRB2/releases/download/SRB2_release_${SRB2_VERSION}/SRB2-v${VERSION_NODOTS}-Full.zip"
	ASSET_SHA256=""
fi

# --- Game assets -----------------------------------------------------------

if [[ -n "${ASSETS_DIR}" ]]; then
	ASSETS_DIR="$(cd "${ASSETS_DIR}" && pwd)" || die "assets directory not found: ${ASSETS_DIR}"
else
	ASSETS_CACHE="${ROOT_DIR}/build/ios-assets"
	ASSETS_DIR="${ASSETS_CACHE}/game"
	ZIP_PATH="${ASSETS_CACHE}/$(basename "${ASSET_URL}")"

	if [[ ! -f "${ASSETS_DIR}/srb2.pk3" ]]; then
		mkdir -p "${ASSETS_CACHE}"
		if [[ ! -f "${ZIP_PATH}" ]]; then
			echo "Downloading official SRB2 ${SRB2_VERSION} assets from ${ASSET_URL}"
			curl -L --fail --retry 3 -o "${ZIP_PATH}.part" "${ASSET_URL}"
			mv "${ZIP_PATH}.part" "${ZIP_PATH}"
		fi
		if [[ -n "${ASSET_SHA256}" ]]; then
			ACTUAL_SHA256="$(shasum -a 256 "${ZIP_PATH}" | awk '{print $1}')"
			[[ "${ACTUAL_SHA256}" == "${ASSET_SHA256}" ]] || die "checksum mismatch for $(basename "${ZIP_PATH}") (got ${ACTUAL_SHA256})"
		fi
		rm -rf "${ASSETS_DIR}"
		mkdir -p "${ASSETS_DIR}"
		echo "Extracting game assets..."
		unzip -q -o "${ZIP_PATH}" -d "${ASSETS_DIR}"
		if [[ ! -f "${ASSETS_DIR}/srb2.pk3" ]]; then
			FOUND_PK3="$(find "${ASSETS_DIR}" -name srb2.pk3 -type f 2>/dev/null | awk 'NR==1 {print}')"
			[[ -n "${FOUND_PK3}" ]] || die "srb2.pk3 was not found inside $(basename "${ZIP_PATH}")"
			ASSETS_DIR="$(dirname "${FOUND_PK3}")"
		fi
	fi
fi

for asset in srb2.pk3 zones.pk3 characters.pk3 music.pk3 models.dat; do
	[[ -f "${ASSETS_DIR}/${asset}" ]] || die "required asset '${asset}' is missing from ${ASSETS_DIR}"
done
echo "Using game assets from ${ASSETS_DIR}"

# --- Signing setup ---------------------------------------------------------

if [[ "${SIGNED}" -eq 1 ]]; then
	[[ -n "${DEVELOPMENT_TEAM:-}" ]] || die "--signed requires DEVELOPMENT_TEAM in the environment (Apple Developer Team ID)"
	CODE_SIGN_IDENTITY="${CODE_SIGN_IDENTITY:-Apple Development}"
	MODE="signed"
else
	MODE="unsigned"
fi

if [[ -z "${BUILD_DIR}" ]]; then
	BUILD_DIR="${ROOT_DIR}/build/ios-${MODE}"
fi
if [[ "${BUILD_DIR}" != /* ]]; then
	BUILD_DIR="${ROOT_DIR}/${BUILD_DIR}"
fi

if [[ -z "${OUTPUT}" ]]; then
	OUTPUT="${ROOT_DIR}/dist/SRB2-${SRB2_VERSION}-iOS-${MODE}.ipa"
elif [[ "${OUTPUT}" != /* ]]; then
	OUTPUT="${ROOT_DIR}/${OUTPUT}"
fi

# --- Configure -------------------------------------------------------------

CMAKE_ARGS=(
	-S "${ROOT_DIR}"
	-B "${BUILD_DIR}"
	-G Xcode
	-DCMAKE_SYSTEM_NAME=iOS
	-DCMAKE_OSX_SYSROOT=iphoneos
	-DCMAKE_OSX_ARCHITECTURES=arm64
	-DCMAKE_OSX_DEPLOYMENT_TARGET="${DEPLOYMENT_TARGET}"
	-DCMAKE_POLICY_VERSION_MINIMUM=3.5
	-DSRB2_CONFIG_IOS=ON
	-DSRB2_CONFIG_HWRENDER=OFF
	-DSRB2_CONFIG_EXECINFO=OFF
	-DSRB2_CONFIG_DEV_BUILD=OFF
	-DSRB2_CONFIG_ASSET_DIRECTORY="${ASSETS_DIR}"
	-DSRB2_IOS_BUNDLE_ID="${BUNDLE_ID}"
	-DSRB2_SDL2_EXE_NAME="SonicRoboBlast2"
)

if [[ "${SIGNED}" -eq 1 ]]; then
	CMAKE_ARGS+=(
		"-DCMAKE_XCODE_ATTRIBUTE_DEVELOPMENT_TEAM=${DEVELOPMENT_TEAM}"
		"-DCMAKE_XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY=${CODE_SIGN_IDENTITY}"
		"-DCMAKE_XCODE_ATTRIBUTE_CODE_SIGN_STYLE=Automatic"
		"-DCMAKE_XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED=YES"
		"-DCMAKE_XCODE_ATTRIBUTE_CODE_SIGNING_REQUIRED=YES"
	)
	if [[ -n "${PROVISIONING_PROFILE_SPECIFIER:-}" ]]; then
		CMAKE_ARGS+=("-DCMAKE_XCODE_ATTRIBUTE_PROVISIONING_PROFILE_SPECIFIER=${PROVISIONING_PROFILE_SPECIFIER}")
	fi
else
	CMAKE_ARGS+=(
		"-DCMAKE_XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED=NO"
		"-DCMAKE_XCODE_ATTRIBUTE_CODE_SIGNING_REQUIRED=NO"
		"-DCMAKE_XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY="
	)
fi

echo "Configuring SRB2 ${SRB2_VERSION} for iOS (${MODE}, ${CONFIGURATION}, iOS ${DEPLOYMENT_TARGET}+)..."
cmake "${CMAKE_ARGS[@]}"

# --- Build -----------------------------------------------------------------

BUILD_ARGS=(--build "${BUILD_DIR}" --config "${CONFIGURATION}")
if [[ "${SIGNED}" -eq 1 ]]; then
	if [[ "${IOS_ALLOW_PROVISIONING_UPDATES:-0}" == "1" ]]; then
		BUILD_ARGS+=(-- -allowProvisioningUpdates)
	fi
else
	BUILD_ARGS+=(-- CODE_SIGNING_ALLOWED=NO CODE_SIGNING_REQUIRED=NO)
fi

echo "Building..."
cmake "${BUILD_ARGS[@]}"

APP_PATH="$(find "${BUILD_DIR}" -type d -name "SonicRoboBlast2.app" -path "*-iphoneos/*" 2>/dev/null | awk 'NR==1 {print}')"
if [[ -z "${APP_PATH}" ]]; then
	# CMAKE_RUNTIME_OUTPUT_DIRECTORY can put the bundle in a different layout.
	APP_PATH="$(find "${BUILD_DIR}" -type d -name "SonicRoboBlast2.app" -not -path "*-iphonesimulator/*" 2>/dev/null | awk 'NR==1 {print}')"
fi
[[ -n "${APP_PATH}" && -d "${APP_PATH}" ]] || die "SonicRoboBlast2.app was not found in ${BUILD_DIR}"

for file in Info.plist srb2.pk3 zones.pk3 characters.pk3 music.pk3 models.dat; do
	if [[ ! -f "${APP_PATH}/${file}" ]]; then
		echo "Contents of ${APP_PATH}:" >&2
		ls -la "${APP_PATH}" >&2 || true
		die "'${file}' is missing from ${APP_PATH}; the game data was not embedded"
	fi
done
[[ -x "${APP_PATH}/SonicRoboBlast2" ]] || die "executable is missing from ${APP_PATH}"
for resource in Assets.car LaunchScreen.storyboardc; do
	if [[ ! -e "${APP_PATH}/${resource}" ]]; then
		echo "Contents of ${APP_PATH}:" >&2
		ls -la "${APP_PATH}" >&2 || true
		die "'${resource}' is missing from ${APP_PATH}; the app icon or launch screen was not compiled"
	fi
done
plutil -lint "${APP_PATH}/Info.plist" >/dev/null || die "Info.plist is not valid"
PLIST_BUNDLE_ID="$(plutil -extract CFBundleIdentifier raw -o - "${APP_PATH}/Info.plist")"
if [[ ! -d "${APP_PATH}/models/PLAY" ]]; then
	echo "warning: models/PLAY is missing from the app bundle; the game will use sprites instead of 3D models" >&2
fi

# --- Package ---------------------------------------------------------------

STAGE_DIR="${BUILD_DIR}/ipa-stage"
rm -rf "${STAGE_DIR}"
mkdir -p "${STAGE_DIR}/Payload"
ditto "${APP_PATH}" "${STAGE_DIR}/Payload/SonicRoboBlast2.app"

mkdir -p "$(dirname "${OUTPUT}")"
rm -f "${OUTPUT}"
( cd "${STAGE_DIR}" && zip -qry -X "${OUTPUT}" Payload )

echo
echo "Built: ${OUTPUT}"
echo "Bundle ID: ${PLIST_BUNDLE_ID}"
echo "Size: $(du -h "${OUTPUT}" | awk '{print $1}')"
if [[ "${SIGNED}" -eq 1 ]]; then
	echo "The IPA is code-signed with team ${DEVELOPMENT_TEAM}."
else
	echo "This IPA is UNSIGNED. Re-sign it with AltStore, Sideloadly, or Xcode before installing it on a device."
fi

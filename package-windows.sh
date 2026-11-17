#!/usr/bin/env bash
# Package the Windows x86 build (from ./build-win.sh) for release.

set -euo pipefail

VERSION="${1:-1.0.0}"
BUILD_DIR="${BUILD_DIR:-build-win}"
DIST_DIR="${DIST_DIR:-dist}"
PACKAGE_NAME="ctr-native-${VERSION}-windows-x86"
PACKAGE_DIR="${DIST_DIR}/${PACKAGE_NAME}"
BINARY_PATH="${BUILD_DIR}/ctr_native.exe"

if [[ ! -f "${BINARY_PATH}" ]]; then
    echo "ERROR: missing executable: ${BINARY_PATH}" >&2
    echo "Run ./build-win.sh first." >&2
    exit 1
fi

if ! command -v zip >/dev/null; then
    echo "ERROR: zip not found (sudo apt install zip)" >&2
    exit 1
fi

rm -rf "${PACKAGE_DIR}" "${DIST_DIR}/${PACKAGE_NAME}.zip"
mkdir -p "${PACKAGE_DIR}"

cp "${BINARY_PATH}" "${PACKAGE_DIR}/"
cp LICENSE "${PACKAGE_DIR}/"
cp THIRD_PARTY_NOTICES.md "${PACKAGE_DIR}/"

sed 's/$/\r/' >"${PACKAGE_DIR}/README.txt" <<TXT
CTR Native Windows x86 ${VERSION} build

Game assets are not included.

Simple setup:
- Put your own NTSC-U retail CTR disc image at:

assets\\
  ctr-u.bin

- Run:

ctr_native.exe

The disc image must be the common single-track raw PSX BIN layout:
MODE2/2352 sectors, with the data track starting at byte 0.
A cooked 2048-byte ISO does not preserve the XA/STR sector data needed for
audio and video playback.

Extracted asset override:

Extracted files are optional and mostly useful for development, modding, and
debugging. If present, they override files from ctr-u.bin.

assets\\
  BIGFILE.BIG
  SOUNDS\\KART.HWL
  TEST.STR
  XA\\
    ENG.XNF
    ENG\\EXTRA\\S00.XA ... S05.XA
    ENG\\GAME\\S00.XA ... S20.XA
    MUSIC\\S00.XA ... S01.XA

XA files must preserve CD-XA sector data. Use 2336-byte Mode2/Form2 sector data
or 2352-byte raw sectors. 2048-byte cooked XA extractions are not suitable.

Windows requirements:
- 64-bit Windows 10 or 11 (this is a 32-bit program; no extra install needed)
- A GPU and driver supporting OpenGL 3.3

If the game does not launch, include with your report:
- Windows version
- GPU/driver
- any error message shown
- output of running ctr_native.exe from a Command Prompt window
TXT

(
    cd "${DIST_DIR}"
    zip -qr "${PACKAGE_NAME}.zip" "${PACKAGE_NAME}"
    sha256sum "${PACKAGE_NAME}.zip" >"${PACKAGE_NAME}.zip.sha256"
)

echo "Wrote ${DIST_DIR}/${PACKAGE_NAME}.zip"
echo "Wrote ${DIST_DIR}/${PACKAGE_NAME}.zip.sha256"
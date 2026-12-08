#!/bin/bash
# Standalone full CMake regression for openFrameworks issue #8693.
# Run inside a Linux container with OF at /src and this harness at /harness.
set -euo pipefail
cd /src

# Always use this checkout's real dependency setup before compiling.
bash /harness/scripts/inside/setup-of.sh

for tool in cmake nm timeout xvfb-run; do
  command -v "$tool" >/dev/null || { echo "ERROR: missing test tool: $tool" >&2; exit 1; }
done

WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
cp -R /harness/scripts/tests/cmake-file-dialog "$WORK/app"
CONFIG=${FILE_DIALOG_CONFIG:-Release}
case "$CONFIG" in
  Debug) APP=of_file_dialog_regression_debug ;;
  Release) APP=of_file_dialog_regression ;;
  *) echo "ERROR: FILE_DIALOG_CONFIG must be Debug or Release" >&2; exit 1 ;;
esac
cmake -S "$WORK/app" -B "$WORK/build" -DOF_ROOT=/src -DCMAKE_BUILD_TYPE="$CONFIG"
cmake --build "$WORK/build" --parallel "${JOBS:-4}"

FAIL=0
nm -D --defined-only "$WORK/app/bin/$APP" > "$WORK/exports.txt"
if awk '$NF ~ /^png_/ { print; found=1 } END { exit !found }' "$WORK/exports.txt"; then
  echo "PNG_EXPORTS:FAIL (bundled libpng symbols are visible to system libraries)"
  FAIL=1
else
  echo "PNG_EXPORTS:PASS"
fi
cd "$WORK/app/bin"
RUNTIME_EXIT=0
timeout --signal=KILL "${FILE_DIALOG_TIMEOUT:-120}s" xvfb-run -a "./$APP" || RUNTIME_EXIT=$?
echo "FILE_DIALOG_RUNTIME_EXIT:$RUNTIME_EXIT"
[ "$RUNTIME_EXIT" = 0 ] || FAIL=1
echo "FILE_DIALOG_EXIT:$FAIL"
exit "$FAIL"

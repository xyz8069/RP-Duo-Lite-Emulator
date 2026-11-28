#!/bin/sh
set -eu

HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
if [ -n "${ANDROID_SDK_ROOT:-}" ]; then
  SDK_ROOT="$ANDROID_SDK_ROOT"
elif [ -n "${ANDROID_HOME:-}" ]; then
  SDK_ROOT="$ANDROID_HOME"
elif [ -n "${HOME:-}" ] && [ -d "$HOME/Library/Android/sdk" ]; then
  SDK_ROOT="$HOME/Library/Android/sdk"
else
  printf '%s\n' "Set ANDROID_SDK_ROOT to your Android SDK directory." >&2
  exit 1
fi
export ANDROID_HOME="$SDK_ROOT"
export ANDROID_SDK_ROOT="$SDK_ROOT"
export PATH="$SDK_ROOT/platform-tools:$SDK_ROOT/emulator:$PATH"
export ANDROID_EMULATOR_FEATURES="-Vulkan"
export RP_DUO_LITE_GAMEPAD=1

if [ "$#" -eq 0 ]; then
  set -- -avd RP_duo_lite
fi

GPU_MODE="${RP_DUO_LITE_GPU:-host}"
exec "$HERE/emulator" -gpu "$GPU_MODE" "$@"

#!/bin/sh
set -eu

root=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd)
plugin_dir=${HYPR_PLUGIN_DIR:-"$HOME/.local/lib/hyprland"}

make -C "$root/hyprglass" clean
make -C "$root/hyprglass" -j"${JOBS:-$(nproc)}"
install -Dm755 "$root/hyprglass/hyprglass.so" "$plugin_dir/hyprglass.so"

printf 'Installed %s\n' "$plugin_dir/hyprglass.so"
printf 'Load examples/hyprland-liquid-glass.lua from your Hyprland Lua config.\n'

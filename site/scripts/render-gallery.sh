#!/usr/bin/env bash
# Renders the site's gallery and editor screenshots with the plugin's own code
# (site/gallery/render_gallery.cpp) into site/public/gallery. macOS or Windows (Git Bash).
#
#   site/scripts/render-gallery.sh
#
# SKIA_ARCHIVE_DIR: a folder holding the pinned skia-pack archives, to build offline
# (for example Chart/build/_deps/skia-archives of an earlier plugin build).
set -euo pipefail
site="$(cd "$(dirname "$0")/.." && pwd)"
build="$site/gallery/build"
out="$site/public/gallery"
args=(-S "$site/gallery" -B "$build" -DCMAKE_BUILD_TYPE=Release)
if [[ "$(uname)" == "Darwin" ]]; then
  args+=(-DCMAKE_OSX_ARCHITECTURES="$(uname -m)")
fi
if [[ -n "${SKIA_ARCHIVE_DIR:-}" ]]; then
  args+=(-DSKIA_ARCHIVE_DIR="$SKIA_ARCHIVE_DIR")
fi
cmake "${args[@]}"
cmake --build "$build" --config Release --target render_gallery --parallel
exe="$build/render_gallery"
[[ -x "$exe" ]] || exe="$build/Release/render_gallery.exe"
rm -rf "$out"
"$exe" "$out"

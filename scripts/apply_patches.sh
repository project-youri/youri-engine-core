#!/usr/bin/env bash
# Usage: apply_patches.sh <sha>   Clones upstream at <sha> into ./engine and applies patches/*.patch on top.
set -euo pipefail
sha=$1
rm -rf engine
git clone "$(cat UPSTREAM_URL)" engine
git -C engine checkout "$sha"
git -C engine submodule update --init --depth 1 \
  src/External/json src/External/stb src/External/kissfft src/External/msdfgen \
  src/External/nanosvg src/External/glslang-WallpaperEngine src/External/SPIRV-Cross-WallpaperEngine
git -C engine config user.name  "engine-bot"
git -C engine config user.email "engine-bot@users.noreply.github.com"
shopt -s nullglob
for p in patches/*.patch; do
  echo "applying $p"
  git -C engine am --3way "$PWD/$p" || { git -C engine am --abort || true; echo "PATCH FAILED: $p" >&2; exit 1; }
done

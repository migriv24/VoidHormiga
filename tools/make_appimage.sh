#!/usr/bin/env bash
# tools/make_appimage.sh — Linux AppImages of Void Hormiga and the sibling apps
# that have a desktop of their own (2026-12-18).
#
#   tools/make_appimage.sh STAGE VERSION OUTDIR APPIMAGETOOL RUNTIME
#
# STAGE is the folder the release workflow packages as the linux-x64 archive
# (the build's bin/, less tests, plus the licences): the binaries, Void Core's
# shared library, vendor/fonts, okf/. Each AppImage is that folder under
# usr/lib/voidhormiga, with only its own binary kept, an AppRun that starts it
# BY ITS NAME (the binary reads which app it is from the name it was started
# as: phone/flavor.hpp), a .desktop entry and the app's icon (the same PNG the
# APK carries, android/res/<key>/).
#
# APPIMAGETOOL and RUNTIME are pinned files, checked by the workflow before
# this runs (release.yml), so an AppImage is built from known bytes and the
# build reaches nothing else on the network.
#
# An AppImage runs from a read-only image: Hormiga keeps nothing beside its
# binary (its caches and settings are under the person's home), and its update
# offer opens the release page instead of unpacking (ui/updates.cpp).
set -euo pipefail

stage=$1 version=$2 out=$3 tool=$4 runtime=$5
repo=$(cd "$(dirname "$0")/.." && pwd)
mkdir -p "$out"
out=$(cd "$out" && pwd)

# binary : icon key : application id : name : file name : what it is
apps=(
  "voidhormiga:full:org.voidhormiga.app:Void Hormiga:VoidHormiga:Community outreach: people, events, newsletters and websites"
  "voidhormiga-calendar:calendar:org.voidhormiga.calendar:Hormiga Calendar:HormigaCalendar:A calendar and tasks over a Hormiga database"
  "voidhormiga-pagina:pagina:org.voidhormiga.pagina:Hormiga Pagina:HormigaPagina:Documents that reference people, tasks and events"
  # phone-shaped on a desktop, but apps all the same (the author, 2026-12-18: every app on every platform)
  "voidhormiga-maps:maps:org.voidhormiga.maps:Hormiga Maps:HormigaMaps:Places, pins and drawings on a map"
  "voidhormiga-notes:notes:org.voidhormiga.notes:Hormiga Notes:HormigaNotes:Notes, daily notes and to-dos with links"
  "voidhormiga-plaza:plaza:org.voidhormiga.plaza:Hormiga Plaza:HormigaPlaza:Your databases, your people, and the tags you give"
)

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

for spec in "${apps[@]}"; do
  IFS=: read -r bin key id name file comment <<<"$spec"
  [ -x "$stage/$bin" ] || { echo "make_appimage: $stage/$bin is missing" >&2; exit 1; }
  icon="$repo/android/res/$key/mipmap-xxxhdpi/ic_launcher.png"
  [ -f "$icon" ] || { echo "make_appimage: no icon at $icon" >&2; exit 1; }

  dir="$work/$file.AppDir"
  lib="$dir/usr/lib/voidhormiga"
  mkdir -p "$lib"
  cp -a "$stage/." "$lib/"
  # the siblings are the same binary under other names: keep only this one
  for f in "$lib"/voidhormiga "$lib"/voidhormiga-*; do
    [ "$(basename "$f")" = "$bin" ] || rm -f "$f"
  done
  rm -f "$lib/READ-ME-FIRST.txt"

  cp "$icon" "$dir/$id.png"
  cat > "$dir/$id.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=$name
Comment=$comment
Exec=$bin %f
Icon=$id
Categories=Office;
Terminal=false
EOF
  cat > "$dir/AppRun" <<EOF
#!/bin/sh
# started by its own name: that name is which app it is
HERE="\$(dirname "\$(readlink -f "\$0")")"
exec "\$HERE/usr/lib/voidhormiga/$bin" "\$@"
EOF
  chmod +x "$dir/AppRun" "$lib/$bin"

  # APPIMAGE_EXTRACT_AND_RUN: a CI runner has no FUSE to mount the tool itself
  ARCH=x86_64 APPIMAGE_EXTRACT_AND_RUN=1 "$tool" --no-appstream --runtime-file "$runtime" \
    "$dir" "$out/$file-$version-x86_64.AppImage"
  # the version-free name a download page can link for good (download-page.md §4)
  cp "$out/$file-$version-x86_64.AppImage" "$out/$file-x86_64.AppImage"
done
ls -la "$out"

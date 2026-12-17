#!/bin/sh
# Sancar -- a puzzle game about atoms and molecules.
# Copyright (C) 2026 Sabri Ünal
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Takes the screenshots of the metainfo and the README again, into
# data/screenshots, as AGENTS.md tells: the level Methanol chosen to
# practice, not played through, with the light and dark styles and high
# contrast, on a desktop (1000 × 700) and on a phone (360 × 640), in
# English.
#
# Usage: tools/screenshots.sh gtk|qt|all
#
#   gtk   a release build of the GTK application, in _build-release, on a
#         display of Broadway, in the GNOME SDK; the window is given the
#         rounded corners and the shadow of GNOME with frame.py, which
#         needs Python with Pillow
#   qt    the Qt application of _build-qt, in the KDE SDK, shown by a KWin
#         of its own, without a screen, which draws its title bar and its
#         buttons as on the desktop of KDE, and grabbed with Spectacle:
#         both are needed outside the SDK
#
# Look at the screenshots before committing them.

set -e

GNOME_SDK=org.gnome.Sdk//51
KDE_SDK=org.kde.Sdk//6.11

# NAME SIZE STYLE HIGH-CONTRAST
SHOTS="desktop-light 1000x700 light false
desktop-dark 1000x700 dark false
desktop-high-contrast 1000x700 light true
mobile-light 360x640 light false
mobile-dark 360x640 dark false
mobile-high-contrast 360x640 light true"

# the level shown, Methanol, counted from 0
LEVEL=2

top=$(cd "$(dirname "$0")/.." && pwd)
cd "$top"

in_sdk ()
{
  sdk=$1
  shift
  flatpak run --user --devel --filesystem="$top" --command=sh "$sdk" -c "cd '$top' && $*"
}

# --- GTK ----------------------------------------------------------------

# in the GNOME SDK: one screenshot of the window, without its frame
gtk_shot ()
{
  name=$1 width=${2%x*} height=${2#*x} style=$3 high_contrast=$4
  config=$(mktemp -d)
  icons=$(mktemp -d)

  mkdir -p "$config/glib-2.0/settings" "$icons/icons/hicolor/scalable/apps" \
           "$icons/icons/hicolor/symbolic/apps"
  cat > "$config/glib-2.0/settings/keyfile" <<EOF
[io/github/sabriunal/Sancar]
window-width=$width
window-height=$height
style='$style'
high-contrast=$high_contrast
EOF
  cp data/icons/io.github.sabriunal.Sancar.svg "$icons/icons/hicolor/scalable/apps/"
  cp data/icons/io.github.sabriunal.Sancar-symbolic.svg "$icons/icons/hicolor/symbolic/apps/"

  XDG_DATA_DIRS="$icons:${XDG_DATA_DIRS:-/usr/share}" XDG_CONFIG_HOME="$config" \
  GSETTINGS_BACKEND=keyfile GSETTINGS_SCHEMA_DIR=_build-release/schemas LANGUAGE=en \
  SHOT_FILE="_build-release/shots/$name.png" SHOT_ACTION=win.LevelSelect SHOT_LEVEL=$LEVEL \
  SHOT_LAYOUT="icon:minimize,maximize,close" LD_PRELOAD="$top/_build-release/gtk-steps.so" \
    dbus-run-session -- sh tests/gtk/broadway-run.sh timeout 20 _build-release/src/gtk/sancar 2>&1 \
    | grep "gtk-steps" || true
  rm -rf "$config" "$icons"
}

gtk_shots ()
{
  in_sdk $GNOME_SDK "{ [ -d _build-release ] || meson setup _build-release --buildtype=release; } \
    && meson compile -C _build-release \
    && cc -shared -fPIC -o _build-release/gtk-steps.so tools/screenshots/gtk-steps.c \$(pkg-config --cflags --libs libadwaita-1) \
    && mkdir -p _build-release/schemas && glib-compile-schemas --targetdir=_build-release/schemas data \
    && mkdir -p _build-release/shots && tools/screenshots.sh gtk-in-sdk"
  echo "$SHOTS" | while read -r name size style high_contrast; do
    python3 -I tools/screenshots/frame.py "_build-release/shots/$name.png" "data/screenshots/gtk_$name.png"
    echo "data/screenshots/gtk_$name.png"
  done
}

# --- Qt -----------------------------------------------------------------

# in the KWin of the screenshots: one screenshot of the window, with the
# title bar of KWin and its shadow
qt_shot ()
{
  name=$1 size=$2 style=$3 high_contrast=$4
  out="$top/data/screenshots/qt_$name.png"
  steps="size:$size;wait:600;set:style=$style;set:highContrast=$high_contrast;wait:500;practice:$LEVEL;wait:900;key:Right;wait:200;key:Left;wait:8000;quit"

  # The application runs in the SDK, without the document portal: that
  # of this session of D-Bus would take the place of the one of the
  # desktop, and its folder would be gone when it ends.
  flatpak run --no-documents-portal --user --devel --filesystem="$top" --socket=wayland \
    --command=sh $KDE_SDK -c "cd '$top' && data=\$(mktemp -d) && config=\$(mktemp -d) && \
      XDG_DATA_HOME=\$data XDG_CONFIG_HOME=\$config GSETTINGS_BACKEND=keyfile \
      GSETTINGS_SCHEMA_DIR=_build-qt/schemas QT_QPA_PLATFORM=wayland LANGUAGE=en LANG=en_US.UTF-8 \
      QSTEPS='$steps' LD_PRELOAD='$top/_build-qt/qt-steps.so' timeout 40 _build-qt/src/qt/sancar-qt" \
    >/dev/null 2>&1 &
  sleep 7
  rm -f "$out"
  spectacle --background --nonotify --activewindow --output "$out" >/dev/null 2>&1
  wait
  if [ -f "$out" ]; then echo "data/screenshots/qt_$name.png"; else echo "no screenshot for qt_$name" >&2; fi
}

qt_shots ()
{
  for program in kwin_wayland spectacle; do
    command -v $program >/dev/null || { echo "screenshots.sh: $program is needed" >&2; exit 1; }
  done
  in_sdk $KDE_SDK "{ [ -d _build-qt ] || meson setup _build-qt -Dgtk=disabled -Dqt=enabled; } \
    && meson compile -C _build-qt \
    && c++ -std=c++17 -shared -fPIC -o _build-qt/qt-steps.so tools/screenshots/qt-steps.cpp \$(pkg-config --cflags --libs Qt6Quick Qt6Qml Qt6Gui Qt6Core) \
    && mkdir -p _build-qt/schemas && glib-compile-schemas --targetdir=_build-qt/schemas data"

  # a KWin of its own, with a bus of D-Bus and settings of its own, so
  # that the desktop is left as it is and its style is the default one
  config=$(mktemp -d)
  XDG_CONFIG_HOME="$config" dbus-run-session -- kwin_wayland --virtual --width 1400 --height 1000 \
    --socket sancar-screenshots --exit-with-session "$top/tools/screenshots.sh qt-in-kwin" 2>/dev/null
  rm -rf "$config"
}

case "$1" in
  gtk)
    gtk_shots
    ;;
  qt)
    qt_shots
    ;;
  all)
    gtk_shots
    qt_shots
    ;;
  gtk-in-sdk)
    echo "$SHOTS" | while read -r name size style high_contrast; do
      gtk_shot "$name" "$size" "$style" "$high_contrast"
    done
    ;;
  qt-in-kwin)
    export WAYLAND_DISPLAY=sancar-screenshots
    echo "$SHOTS" | while read -r name size style high_contrast; do
      qt_shot "$name" "$size" "$style" "$high_contrast"
    done
    ;;
  *)
    sed -n '/^# Usage/,/^# Look/s/^# \{0,1\}//p' "$0" >&2
    exit 2
    ;;
esac

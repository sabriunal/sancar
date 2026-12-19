#!/bin/sh
# Sancar -- a puzzle game about atoms and molecules.
# Copyright (C) 2026 Sabri Ünal
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Builds and tests the applications in the SDK of each, as AGENTS.md
# tells, with one short command, from the top folder of the sources.
#
# Usage: tools/dev.sh COMMAND
#
#   gtk             build the GTK application and run its tests, in
#                   _build, in the GNOME SDK
#   qt              build the Qt application and run its tests, in
#                   _build-qt, in the KDE SDK
#   all             both of them
#   web             build the game for the browser, in _web, and play it in
#                   Firefox without a screen; with a folder after it, put
#                   pictures of it there
#   sanitize        the tests of the GTK application with the address and
#                   undefined behaviour sanitizers, in _build-sanitize
#   po              make the template and the Turkish translation again
#                   from the sources, and tell what is left to translate
#   flatpak-gtk     build the Flatpak of the GTK application with its
#   flatpak-qt      tests, or that of the Qt one, without installing it;
#                   with --install after it, install it too
#   shell-gtk       a shell in the GNOME SDK or in the KDE SDK, in the
#   shell-qt        top folder of the sources
#
# Meson options of the first setup of a build folder can be given in
# MESON_ARGS; the folders are kept between runs.

set -e

GNOME_SDK=org.gnome.Sdk//51
KDE_SDK=org.kde.Sdk//6.11

top=$(cd "$(dirname "$0")/.." && pwd)
cd "$top"

# runs a shell command in an SDK, with the sources at the same path
in_sdk ()
{
  sdk=$1
  shift
  flatpak run --devel --filesystem="$top" --command=sh "$sdk" -c "cd '$top' && $*"
}

setup ()
{
  # setup DIR OPTIONS...: the folder is set up once, then reused
  dir=$1
  shift
  echo "[ -d $dir ] || meson setup $dir $* $MESON_ARGS"
}

flatpak_build ()
{
  if pgrep -x flatpak-builder >/dev/null; then
    echo "dev.sh: a Flatpak is being built already; try again after it" >&2
    exit 1
  fi
  install=
  [ "$2" = --install ] && install="--user --install"
  # build-dir is shared by both manifests
  flatpak run org.flatpak.Builder $install --force-clean build-dir "$1"
}

case "$1" in
  gtk)
    in_sdk $GNOME_SDK "$(setup _build) && meson compile -C _build && meson test -C _build --print-errorlogs"
    ;;
  qt)
    in_sdk $KDE_SDK "$(setup _build-qt -Dgtk=disabled -Dqt=enabled) && meson compile -C _build-qt && meson test -C _build-qt --print-errorlogs"
    ;;
  all)
    "$0" gtk
    "$0" qt
    ;;
  web)
    tools/build-web.py
    tests/web/play.py ${2:+--shots "$2"}
    ;;
  sanitize)
    in_sdk $GNOME_SDK "$(setup _build-sanitize -Db_sanitize=address,undefined -Db_lundef=false) && meson compile -C _build-sanitize && meson test -C _build-sanitize --print-errorlogs"
    ;;
  po)
    # the messages left are those not translated or fuzzy, which are
    # not used until they are checked
    in_sdk $GNOME_SDK "$(setup _build) && meson compile -C _build sancar-pot sancar-update-po >/dev/null 2>&1 && msgfmt --check --statistics -o /dev/null po/tr.po && { msgattrib --untranslated --no-obsolete --no-wrap po/tr.po; msgattrib --only-fuzzy --no-obsolete --no-wrap po/tr.po; } | grep -E '^(msgctxt|msgid)' | grep -v '^msgid \"\"$' || true"
    ;;
  flatpak-gtk)
    flatpak_build io.github.sabriunal.Sancar.yaml "$2"
    ;;
  flatpak-qt)
    flatpak_build io.github.sabriunal.Sancar-qt.yaml "$2"
    ;;
  shell-gtk)
    flatpak run --devel --filesystem="$top" --command=sh "$GNOME_SDK"
    ;;
  shell-qt)
    flatpak run --devel --filesystem="$top" --command=sh "$KDE_SDK"
    ;;
  *)
    sed -n '/^# Usage/,/^$/s/^# \{0,1\}//p' "$0" >&2
    exit 2
    ;;
esac

#!/bin/sh
# Sancar -- a puzzle game about atoms and molecules.
# Copyright (C) 2026 Sabri Ünal
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Builds the Flatpaks of both applications for a release, and makes the
# site from which they are installed: a Flatpak repository signed with a
# key of GPG, a .flatpakref for each application, which installs it
# from there and its runtime from Flathub, a .flatpakrepo, which adds
# the repository, and a page that tells how. The release workflow of
# GitHub (.github/workflows/release.yml) runs it, and publishes the site
# on GitHub Pages; it can be run here too, to look at what it makes.
#
# Usage: tools/flatpak-release.sh KEY-ID [URL]
#
#   KEY-ID  the key of GPG the repository is signed with, from the
#           keyring of GNUPGHOME, or of ~/.gnupg
#   URL     where the site is published (by default that of GitHub
#           Pages); a file:// URL lets it be tried here
#
# It writes the repository to repo/, the site to _site/ and a bundle of
# each application to _site/bundles/. The builds are in build-dir/, with
# the tests of the manifests. FLATPAK_BUILDER is the command of
# flatpak-builder, "flatpak run org.flatpak.Builder" by default, and
# BUILDER_ARGS are given to it, as --install-deps-from=flathub.

set -e

key=$1
url=${2:-https://sabriunal.github.io/sancar}
[ -n "$key" ] || { sed -n '/^# Usage/,/^# It writes/s/^# \{0,1\}//p' "$0" >&2; exit 2; }

APPS="io.github.sabriunal.Sancar io.github.sabriunal.Sancar-qt"
BRANCH=stable
FLATHUB=https://dl.flathub.org/repo/flathub.flatpakrepo
builder=${FLATPAK_BUILDER:-flatpak run org.flatpak.Builder}
homedir=${GNUPGHOME:+--gpg-homedir=$GNUPGHOME}

top=$(cd "$(dirname "$0")/.." && pwd)
cd "$top"

rm -rf repo _site
for app in $APPS; do
  # shellcheck disable=SC2086
  $builder $BUILDER_ARGS --default-branch=$BRANCH --force-clean --repo=repo build-dir "$app.yaml"
done

# The commits are signed here, not by flatpak-builder, so that the key is
# used outside of its sandbox: those of the applications, and of their
# translations and debugging symbols, which are runtimes.
for ref in $(cd repo/refs/heads && find app runtime -type f); do
  kind=$(echo "$ref" | cut -d/ -f1)
  id=$(echo "$ref" | cut -d/ -f2)
  arch=$(echo "$ref" | cut -d/ -f3)
  branch=$(echo "$ref" | cut -d/ -f4)
  runtime=
  [ "$kind" = runtime ] && runtime=--runtime
  flatpak build-sign $homedir $runtime --arch="$arch" --gpg-sign="$key" repo "$id" "$branch"
done
flatpak build-update-repo $homedir --gpg-sign="$key" --generate-static-deltas --prune \
  --title=Sancar --default-branch=$BRANCH repo

mkdir -p _site/bundles _site/images
cp -a repo _site/repo
# the icon and a screenshot of each application, for the page
cp data/icons/io.github.sabriunal.Sancar.svg \
   data/screenshots/gtk_desktop-light.png data/screenshots/gtk_desktop-dark.png \
   data/screenshots/qt_desktop-light.png data/screenshots/qt_desktop-dark.png _site/images/
gpg_key=$(gpg ${GNUPGHOME:+--homedir "$GNUPGHOME"} --export "$key" | base64 -w0)
for template in data/flatpak/*.in; do
  name=$(basename "$template" .in)
  sed -e "s|@URL@|$url|g" -e "s|@BRANCH@|$BRANCH|g" -e "s|@FLATHUB@|$FLATHUB|g" \
      -e "s|@GPGKEY@|$gpg_key|g" "$template" > "_site/$name"
done
for app in $APPS; do
  flatpak build-bundle $homedir --gpg-sign="$key" --runtime-repo=$FLATHUB \
    repo "_site/bundles/$app.flatpak" "$app" $BRANCH
done

ls _site _site/bundles

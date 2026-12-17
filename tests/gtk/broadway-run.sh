#!/bin/sh
# Runs a test that needs a display on one of its own, with the Broadway
# backend of GTK, so that it runs without a screen, as in the build of
# the Flatpak and on CI.

XDG_RUNTIME_DIR=$(mktemp -d)
export XDG_RUNTIME_DIR

display=$(( $$ % 500 + 100 ))
gtk4-broadwayd ":$display" >/dev/null 2>&1 &
daemon=$!
trap 'kill $daemon 2>/dev/null; rm -rf "$XDG_RUNTIME_DIR"' EXIT

# the daemon makes its socket for the display after the given one
i=0
while [ ! -S "$XDG_RUNTIME_DIR/broadway$((display + 1)).socket" ] && [ $i -lt 100 ]; do
  sleep 0.1
  i=$((i + 1))
done

GDK_BACKEND=broadway BROADWAY_DISPLAY=":$display" "$@"

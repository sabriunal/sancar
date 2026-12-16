# Sancar

**WARNING: Do not publish!**

> This is 100% (Claude Code) port of GNOME Atomix. Not intended to be published on any software store. 

![Sancar with the light style](Screenshots/desktop-light.png)

![Sancar with the dark style](Screenshots/desktop-dark.png)

<img src="Screenshots/mobile-light.png" alt="Sancar on a phone" width="300">

---

Sancar is an unofficial GTK 4 and libadwaita port of GNOME Atomix, a
puzzle game in which you build molecules out of single atoms. Once you push an atom in a
direction, it keeps moving until it hits a wall or another atom.

The game is named in honor of [Aziz Sancar](https://en.wikipedia.org/wiki/Aziz_Sancar),
the Turkish biochemist who shared the 2015 Nobel Prize in Chemistry for his
studies of DNA repair: a game about building molecules is dedicated to a
scientist who spent his life on them.

Application ID: `io.github.sabriunal.Sancar`

This port is not affiliated with the GNOME project and is maintained
separately from the upstream repository.

## Features

- Sharp SVG tiles on a board that grows with the window, and fullscreen
  mode (F11)
- Light, dark and high contrast themes: they follow the system style, or
  are chosen in Appearance in the main menu
- A game in progress is saved when the window closes and continues where
  it was left: the level, the moves made on it and the time spent
- Every level adds one point for each second left of its five minutes;
  the clock warns when the time is up, and a notification tells the time
  and the points when a level is finished
- The atoms of a finished molecule celebrate before the next level starts
- Any level can be chosen from the level list and played for practice;
  practice games earn no points. The list marks the levels finished at
  least once, with the best time of each
- Keyboard and mouse controls, undo and redo, pause and a scores dialog
- The statistics and the molecule to build are in a sidebar beside the
  board while a game is played. Before a game, a card tells the level,
  the molecule, the score and the time of the saved game, with the
  button to continue it; the buttons for the moves show only during a
  game
- Fits the screen of a phone: on a narrow window the sidebar becomes a
  panel shown with a button, the molecule stays beside or below the
  board, and the move buttons go to a bar at the bottom. An atom can be
  pushed with a swipe, on a touch screen or with the mouse
- A hint shows the next move in practice games (Ctrl+H), after the first
  five moves. Hints are few: from three on the first level to nine on the
  last, and never more than a fourth of the moves of the way found. They
  are searched in the background, the next hints follow the way found at
  once, and they may not be found for the hardest positions
- Follows the system setting to reduce animations
- The window opens with the size it had when it was closed

## Building

With Flatpak:

    flatpak run org.flatpak.Builder --user --install --force-clean build-dir io.github.sabriunal.Sancar.yaml
    flatpak run io.github.sabriunal.Sancar

With Meson (requires GTK ≥ 4.18, libadwaita ≥ 1.8,
librsvg ≥ 2.52, libgee and Vala; libgnome-games-support is bundled as a
subproject):

    meson setup _build
    meson compile -C _build
    meson test -C _build

## Theme

The tiles in `data/themes` are generated: the default theme, and its dark
and high contrast variants (`default-dark`, `default-hc` and
`default-hc-dark`), which have their own floor. To change them, edit
`tools/generate-theme.py` and run it:

    tools/generate-theme.py

The script also writes `data/themes/themes.gresource.xml`, which builds the
themes into the application, as the levels are. Levels and themes in
`~/.local/share/sancar/level` and `~/.local/share/sancar/themes` are used
too, and take the place of those of Sancar with the same name. The
directories GNOME Atomix used, `~/.atomix/level` and `~/.atomix/themes`,
are still read after them. The Flatpak keeps its own data directory, in
`~/.var/app/io.github.sabriunal.Sancar/data/sancar`.

## Source layout

| File | Contents |
| --- | --- |
| `src/main.c` | Starts the application |
| `src/atomix-application.c` | `AtomixApplication`: levels, themes, settings, scores and application actions |
| `src/atomix-window.c` | `AtomixWindow`: the window built from `data/ui/window.ui`, its actions, the level list and the statistics |
| `src/game.c` | `AtomixGame`: the game state, scoring and the saved game |
| `src/board-gtk.c`, `src/board-animation.c`, `src/board-selector.c` | `AtomixBoard`: drawing the level and its moves; sliding atoms and the celebration; the selector and the controls |
| `src/tile-picture.c` | Widgets that show theme images |
| `src/solver.c` | Searching a way to the molecule for the hints |
| `src/undo.c`, `src/goal-view.c`, `src/clock.c` | Move history, the molecule preview and the level clock |
| `src/level*.c`, `src/theme*.c`, `src/playfield.c`, `src/tile.c` | Loading levels and themes, and the board model |

## Credits

Based on GNOME Atomix by Jens Finke, Guilherme de S. Pastore, Robert Roth,
Jakub Steiner and many contributors and translators. Licensed under the GNU
General Public License, version 2 or later.

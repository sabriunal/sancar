# Developing Sancar

Sancar is a puzzle game in which molecules are built out of single atoms.
An atom that is pushed slides until it hits a wall or another atom. It is
a fork of GNOME Atomix 44.0, ported to GTK 4 and libadwaita, written in C.
This file is for the people and the coding agents that work on it.

- Application ID: `io.github.sabriunal.Sancar`
- Branch: `master`
- License: GPL-2.0-or-later

## Building and testing

With Flatpak, which runs the tests too:

```
flatpak run org.flatpak.Builder --user --install --force-clean build-dir io.github.sabriunal.Sancar.yaml
flatpak run io.github.sabriunal.Sancar
```

With Meson, in the GNOME SDK as GitHub does:

```
flatpak run --devel --filesystem="$PWD" --command=sh org.gnome.Sdk//51
meson setup _build
meson compile -C _build
meson test -C _build
```

Meson needs GTK ≥ 4.18, libadwaita ≥ 1.8, librsvg ≥ 2.52 and GLib ≥ 2.80.

A debug build, the default of Meson, tells the size of the window, its
ratio of width to height and the layout chosen for it under the title,
and on the standard error when it changes, to tune the breakpoints of
the layout in `data/ui/window.ui`. The code is in `SANCAR_DEBUG` blocks
of `src/atomix-window.c`. The Flatpak is built with
`--buildtype=release`, without it.

With `-Db_sanitize=address,undefined -Db_lundef=false` on `meson setup`,
the tests run with the address and undefined behaviour sanitizers, as the
second job on GitHub does (`.github/workflows/ci.yml`).

### The Qt prototype

A second application, `sancar-qt`, plays the same game with Qt Quick and
Kirigami, with the same settings, saved game and scores as the GTK one:
the main menu and its shortcuts, the level list, the styles and high
contrast, the best scores, the keyboard shortcuts and the About page.
It has an application ID of its own, `io.github.sabriunal.Sancar-qt`,
with its desktop file and metainfo in `qt/`, and is built as a Flatpak
with `io.github.sabriunal.Sancar-qt.yaml`. The Meson options `gtk` and
`qt` choose the applications to build; the GTK one is built by default,
the Qt one only on request. In the KDE SDK, which has no GTK:

```
flatpak run --devel --filesystem="$PWD" --command=sh org.kde.Sdk//6.11
meson setup _build-qt -Dgtk=disabled -Dqt=enabled
meson compile -C _build-qt
meson test -C _build-qt
```

It needs Qt ≥ 6.10 (Core, Gui, Widgets, Qml, Quick, QuickControls2 and
Svg), and from KDE Frameworks KI18n, KCoreAddons and KColorScheme
≥ 6.19; Kirigami and Kirigami Addons are needed to run it. Without GTK the tests of the core are
built, those of the GTK board and dialogs are not.

## Source layout

The code is in `src/`, in two parts:

- The core of the game, a library without a user interface: the play
  field and the rules of moving and scoring, the levels, the themes and
  the scores, and the game itself (`game.c`), which is played on a view
  (`game-view.h`). It is built with GLib, GObject and GIO only, not with
  GTK, cairo or librsvg, so that another user interface can use it; its
  tests are built the same way
- The GTK application: its window and dialogs, the board, the molecule
  and the clock that make the view (`play-area.c`, `board-*.c`), and the
  drawing of the themes (`theme-gtk.c`)

The Qt prototype is in `qt/`: `SancarGame` (`sancar-game.cpp`) holds the
game and is the view of it, through `SancarViewBridge`
(`view-bridge.c`), a GObject that passes the calls of the game to C++.
`tile-image-provider.cpp` draws the images of a theme with QtSvg, and
`qt/qml` has the pages, the board, the molecule and the dialogs in QML.
The style of the window is a Breeze colour scheme, set with
KColorScheme, or the user's own on the desktop of KDE.

The types keep the `Atomix` prefix of the original game (`AtomixGame`,
`AtomixWindow`, `AtomixBoard`, ...), and so do many of the file names.

| File | Contents |
| --- | --- |
| `src/main.c` | Starts the application |
| `src/atomix-application.c` | `AtomixApplication`: levels, themes, settings, scores and the application actions and their shortcuts |
| `src/atomix-window.c` | `AtomixWindow`: the window built from `data/ui/window.ui`, its actions and the statistics |
| `src/level-dialog.c`, `src/scores-dialog.c`, `src/about.c` | The level list (`data/ui/level-dialog.ui`), the best scores and the About dialog |
| `src/game.c`, `src/game-view.h` | `AtomixGame`: the game state, scoring, best times and the saved game, played on an `AtomixGameView` |
| `src/scores.c` | The scores of the games, in the file `~/.local/share/sancar/scores/atomix`, which libgnome-games-support wrote for the earlier versions |
| `src/rules.h` | The time limit of a level and the points for the seconds left |
| `src/play-area.c` | `AtomixPlayArea`: the view of the game in the window, made of the board, the molecule and the clock |
| `src/board-gtk.c`, `src/board-animation.c`, `src/board-selector.c` | `AtomixBoard`: drawing the level and its moves; sliding atoms and the celebration; the selector and the controls |
| `src/goal-view.c`, `src/clock.c`, `src/undo.c` | The molecule preview, the level clock and the move history |
| `src/theme-gtk.c` | Draws the images of a theme for GTK, with librsvg and cairo, into textures |
| `src/tile-picture.c`, `src/scale-bin.c`, `src/scaled-paintable.c` | Widgets that show theme images, scale the board with the window, and show a texture at a smaller size |
| `src/level*.c`, `src/goal.c`, `src/playfield.c`, `src/tile.c`, `src/xml-util.c` | Loading levels, the molecule to build, and the board model |
| `src/theme.c`, `src/theme-manager.c` | Loading themes: the size of their tiles, and which image files make a tile and with which opacity, without drawing them |

The UI files are in `data/ui`, the settings schema in
`data/io.github.sabriunal.Sancar.gschema.xml`.

## Tests

The tests are in `tests/`. They test the play field, the rules, the undo
history, the themes, the scores, all the levels, the game on a view
made for the tests, and the board, played with the keys on a display of
its own (GTK's Broadway backend, through `tests/broadway-run.sh`).

## Levels

The levels are in `data/level`, one file for each molecule, and are built
into the application. `data/level/sequence` gives their order.

## Themes

The tiles in `data/themes` are generated: the default theme, and its dark
and high contrast variants (`default-dark`, `default-hc` and
`default-hc-dark`), which have their own floor. Do not edit the SVG files
by hand: change `tools/generate-theme.py` and run it, then commit the
script and the files it wrote:

```
tools/generate-theme.py
```

The script also writes `data/themes/themes.gresource.xml`, which builds the
themes into the application, as the levels are. The theme renders the SVG
tiles with librsvg at four times their size, so they stay sharp on a
larger board.

## Levels and themes of your own

Levels and themes in `~/.local/share/sancar/level` and
`~/.local/share/sancar/themes` take the place of those of Sancar with the
same name. The Flatpak keeps its own data directory, so there they are in
`~/.var/app/io.github.sabriunal.Sancar/data/sancar/level` and
`~/.var/app/io.github.sabriunal.Sancar/data/sancar/themes`. A file that
cannot be read is left out, with a warning that tells what is wrong in it.

## Translations

Turkish is the only translation (`po/tr.po`). The translations of the
upstream project were removed out of respect for their translators.

The QML of the Qt application is translated with KI18n, from the same
catalogue: its `i18n` and `i18nc` calls are keywords of xgettext, which
reads the QML files as C and warns that it does not know their
extension. Where it can, the Qt application uses the texts of the GTK
one, and their translations with them.

After a change of the texts, the template and the translations are made
again from the sources listed in `po/POTFILES.in`:

```
meson compile -C _build sancar-pot sancar-update-po
```

The description in the metainfo is translated; its release notes, the
name of the application and that of its developer are marked
`translate="no"`; leave those marks as they are.

## Style

- The style of the code is written in `.editorconfig`: two spaces in C,
  four in Python, no tabs.
- C follows the GNU brace style.
- Commit messages have a short subject in the imperative, and a body that
  tells why the change is made.

## Releases

A release changes the version in `meson.build`, adds its changes to
`NEWS`, and adds a release to the metainfo with its main changes and a
link to `NEWS`.

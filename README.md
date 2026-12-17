# Sancar

> A fork of GNOME Atomix, ported to GTK 4 and libadwaita

![Sancar with the light style](Screenshots/desktop-light.png)

![Sancar with the dark style](Screenshots/desktop-dark.png)

![Sancar on a phone](Screenshots/mobile-light.png)

---

Sancar is a puzzle game in which you build molecules out of single atoms.
Once you push an atom in a direction, it keeps moving until it hits a wall
or another atom. It is a fork of GNOME Atomix, ported to GTK 4 and
libadwaita.

The game is named in honor of [Aziz Sancar](https://en.wikipedia.org/wiki/Aziz_Sancar),
the Turkish biochemist who shared the 2015 Nobel Prize in Chemistry for his
studies of DNA repair: a game about building molecules is dedicated to a
scientist who spent his life on them.

Sancar is not affiliated with the GNOME project and is maintained
separately from the upstream repository.

## Building

```
flatpak run org.flatpak.Builder --user --install --force-clean build-dir io.github.sabriunal.Sancar.yaml
flatpak run io.github.sabriunal.Sancar
```

Building the Flatpak runs the tests too.

## Development

The code is in `src/`, in two parts:

- A library without windows: the play field and the rules of moving
  and scoring, the levels and the themes, and the game itself
  (`game.c`), which is played on a view (`game-view.h`)
- The application: its window and dialogs, and the board, the molecule
  and the clock that make the view (`play-area.c`, `board-*.c`)

The tests are in `tests/`. They test the play field, the undo history,
the score, all the levels, the game on a view made for the tests, and the
board, played with the keys on a display of its own (GTK's Broadway
backend). To run them in the GNOME SDK, as GitHub does:

```
flatpak run --devel --filesystem="$PWD" --command=sh org.gnome.Sdk//51
meson setup _build
meson test -C _build
```

With `-Db_sanitize=address,undefined -Db_lundef=false` on `meson setup`,
they run with the address and undefined behaviour sanitizers, as the
second job on GitHub does.

The style of the code is written in `.editorconfig`.

### Translations

After a change of the texts, the template and the translations are made
again from the sources listed in `po/POTFILES.in`:

```
meson compile -C _build sancar-pot sancar-update-po
```

### Levels and themes of your own

Levels and themes in
`~/.var/app/io.github.sabriunal.Sancar/data/sancar/level` and
`~/.var/app/io.github.sabriunal.Sancar/data/sancar/themes` take the place
of the ones of Sancar with the same name. A file that cannot be read is
left out, with a warning that tells what is wrong in it.

### Releases

A release changes the version in `meson.build`, adds its changes to
`NEWS`, and adds a release to the metainfo with its main changes and a
link to `NEWS`.

## Credits

- Based on GNOME Atomix by _Jens Finke_, _Guilherme de S. Pastore_, _Robert Roth_, _Jakub Steiner_ and many contributors and translators. 
- Licensed under the GNU General Public License, version 2 or later.

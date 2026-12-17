# Sancar

_Sancar is a fork of GNOME Atomix, ported to GTK 4 and libadwaita.
It can be played with an interface made with Qt and Kirigami as well.
It is not an official GNOME application._

![Sancar with the light style](data/screenshots/gtk/desktop-light.png)

![Sancar made with Qt, with the light style](data/screenshots/qt/desktop-light.png)

---

Sancar is a puzzle game in which you build molecules out of single atoms.
Once you push an atom in a direction, it keeps moving until it hits a wall
or another atom.

The game can be played with two interfaces, built on the same core:

- **GTK**, made with GTK 4 and libadwaita for the GNOME desktop: the
  main application
- **Qt**, made with Qt Quick and Kirigami for the KDE desktop: a
  prototype that plays the same game, with the same levels, settings,
  saved game and scores

The game is named in honor of [Aziz Sancar](https://en.wikipedia.org/wiki/Aziz_Sancar),
the Turkish biochemist who shared the 2015 Nobel Prize in Chemistry for his
studies of DNA repair: a game about building molecules is dedicated to a
scientist who spent his life on them.

Sancar is not affiliated with the GNOME project and is maintained
separately from the upstream repository.

## Building

The GTK application:

```
flatpak run org.flatpak.Builder --user --install --force-clean build-dir io.github.sabriunal.Sancar.yaml
flatpak run io.github.sabriunal.Sancar
```

The Qt application:

```
flatpak run org.flatpak.Builder --user --install --force-clean build-dir io.github.sabriunal.Sancar-qt.yaml
flatpak run io.github.sabriunal.Sancar-qt
```

Building a Flatpak runs the tests too. The two can be installed side by
side.

## Development

How the code is laid out, and how to test it, change the themes, update
the translations and make a release, is written in
[AGENTS.md](AGENTS.md).

## Credits

- Based on GNOME Atomix by _Jens Finke_, _Guilherme de S. Pastore_, _Robert Roth_, _Jakub Steiner_ and many contributors and translators. 
- Licensed under the GNU General Public License, version 2 or later.

## Screenshots

### GTK

![Sancar with the light style](data/screenshots/gtk/desktop-light.png)

![Sancar with the dark style](data/screenshots/gtk/desktop-dark.png)

![Sancar with high contrast](data/screenshots/gtk/desktop-high-contrast.png)

![Sancar on a phone](data/screenshots/gtk/mobile-light.png)

![Sancar on a phone, with the dark style](data/screenshots/gtk/mobile-dark.png)

![Sancar on a phone, with high contrast](data/screenshots/gtk/mobile-high-contrast.png)

### Qt

The prototype made with Qt and Kirigami, which plays the same game.

![Sancar made with Qt, with the light style](data/screenshots/qt/desktop-light.png)

![Sancar made with Qt, with the dark style](data/screenshots/qt/desktop-dark.png)

![Sancar made with Qt, with high contrast](data/screenshots/qt/desktop-high-contrast.png)

![Sancar made with Qt, on a phone](data/screenshots/qt/mobile-light.png)

![Sancar made with Qt, on a phone, with the dark style](data/screenshots/qt/mobile-dark.png)

![Sancar made with Qt, on a phone, with high contrast](data/screenshots/qt/mobile-high-contrast.png)

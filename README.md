# Sancar

> This is 100% (Claude Code) port of GNOME Atomix.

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

This port is not affiliated with the GNOME project and is maintained
separately from the upstream repository.

## Building

```
flatpak run org.flatpak.Builder --user --install --force-clean build-dir io.github.sabriunal.Sancar.yaml
flatpak run io.github.sabriunal.Sancar
```

## Credits

- Based on GNOME Atomix by _Jens Finke_, _Guilherme de S. Pastore_, _Robert Roth_, _Jakub Steiner_ and many contributors and translators. 
- Licensed under the GNU General Public License, version 2 or later.

/* Sancar -- a puzzle game about atoms and molecules.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.
 */

/* Sancar with Qt and Kirigami: the same game as the GTK application,
 * played with the same core, shown with QML. */

#include "config.h"

#include "sancar-game.h"
#include "tile-image-provider.h"

#include <KAboutData>
#include <KLocalizedQmlContext>
#include <KLocalizedString>
#include <QApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

/* a string translated with gettext, which is UTF-8 */
static QString qs (const char *text)
{
  return QString::fromUtf8 (text);
}

/* the improvements made with Claude Code, as in the About dialog of the
 * GTK application */
static const char *const improvements[] = {
  N_("Made with the Claude Opus 5.5 model"),
  N_("Port to GTK 4 and libadwaita"),
  N_("A second interface made with Qt and Kirigami"),
  N_("A layout for phones, with atoms pushed by a swipe"),
  N_("Light, dark and high contrast styles"),
  N_("Sharp SVG tiles, and a board that grows with the window"),
  N_("Practice of any level"),
  N_("Saved games that can be continued"),
  N_("Statistics in a side panel"),
  N_("A new icon and logo"),
};

/* what the About page tells, as the About dialog of the GTK application:
 * where the game comes from, and that it has another interface */
static QString aboutText ()
{
  QString text = qs (_("Sancar is a fork of GNOME Atomix. This is its interface made with Qt and Kirigami; it can be played with an interface made with GTK 4 and libadwaita as well. It is not an official GNOME application."))
                 + QStringLiteral ("\n\n")
                 + qs (_("Named in honor of Aziz Sancar, who shared the 2015 Nobel Prize in Chemistry for his studies of DNA repair."))
                 + QStringLiteral ("\n\n")
                 + qs (_("Improvements with Claude Code"))
                 + QLatin1Char (':');

  for (const char *improvement : improvements)
    text += QStringLiteral ("\n• ") + qs (_(improvement));

  return text;
}

static KAboutData aboutData ()
{
  KAboutData about (QStringLiteral ("sancar-qt"), qs (_("Sancar")), QStringLiteral (VERSION),
                    qs (_("Slide atoms into place to build molecules")),
                    KAboutLicense::GPL_V2,
                    QStringLiteral ("© 1999–2005 Jens Finke, Guilherme de S. Pastore\n"
                                    "© 2026 Sabri Ünal"),
                    aboutText (),
                    QStringLiteral (PACKAGE_URL),
                    QStringLiteral (PACKAGE_URL "/issues"));
  QString translators = qs (_("translator-credits"));

  about.setLicense (KAboutLicense::GPL_V2, KAboutLicense::OrLaterVersions);
  about.setDesktopFileName (QStringLiteral (QT_APP_ID));
  about.setProgramLogo (QIcon::fromTheme (QStringLiteral (QT_APP_ID)));

  /* Translators: what a person did, in the About page of the Qt
   * application */
  about.addAuthor (QStringLiteral ("Sabri Ünal"), qs (_("Maintainer")));
  about.addAuthor (QStringLiteral ("Guilherme de S. Pastore"), qs (_("GNOME Atomix")),
                   QStringLiteral ("gpastore@gnome.org"));
  about.addAuthor (QStringLiteral ("Jens Finke"), qs (_("GNOME Atomix")),
                   QStringLiteral ("jens@triq.net"));
  about.addAuthor (QStringLiteral ("Robert Roth"), qs (_("GNOME Atomix")),
                   QStringLiteral ("robert.roth.off@gmail.com"));
  /* Translators: what a person did, in the About page of the Qt
   * application */
  about.addCredit (QStringLiteral ("Jakub Steiner"), qs (_("Artwork")),
                   QStringLiteral ("jimmac@ximian.com"));
  /* Translators: what a person did, in the About page of the Qt
   * application */
  about.addCredit (QStringLiteral ("Sabri Ünal"), qs (_("Port to GTK 4 and to Qt and Kirigami")));
  about.addCredit (QStringLiteral ("Claude Code (Claude Opus 5.5)"),
                   qs (_("Port to GTK 4 and to Qt and Kirigami")), QString (),
                   QStringLiteral ("https://claude.com/claude-code"));
  if (translators != QLatin1String ("translator-credits"))
    about.setTranslator (translators, QString ());

  return about;
}

int main (int argc, char *argv[])
{
  /* the core and the levels are translated with gettext, the QML with
   * KI18n, which reads the same catalogue */
  bindtextdomain (GETTEXT_PACKAGE, GNOMELOCALEDIR);
  bind_textdomain_codeset (GETTEXT_PACKAGE, "UTF-8");
  textdomain (GETTEXT_PACKAGE);

  /* The QML built into the program is compiled each time it starts, not
   * taken from the disk cache: the cache tells a changed file by its
   * time, which a reproducible build, as that of a Flatpak, keeps the
   * same, so that a new version would be shown with the QML of an old
   * one. The QML is small, and soon compiled. */
  if (!qEnvironmentVariableIsSet ("QML_DISABLE_DISK_CACHE"))
    qputenv ("QML_DISABLE_DISK_CACHE", "1");

  /* a QApplication, not a QGuiApplication: the style of the KDE desktop
   * draws the controls with a QStyle */
  QApplication app (argc, argv);
  KLocalizedString::setApplicationDomain (GETTEXT_PACKAGE);
  /* KI18n looks for the catalogue in the data directories; it is where
   * gettext finds it, which is not one of them outside of a Flatpak */
  KLocalizedString::addDomainLocaleDir (GETTEXT_PACKAGE, QStringLiteral (GNOMELOCALEDIR));
  KAboutData::setApplicationData (aboutData ());
  app.setWindowIcon (QIcon::fromTheme (QStringLiteral (QT_APP_ID)));

  /* the style of the KDE desktop, which Kirigami is made for */
  if (qEnvironmentVariableIsEmpty ("QT_QUICK_CONTROLS_STYLE"))
    QQuickStyle::setStyle (QStringLiteral ("org.kde.desktop"));

  SancarGame game;
  QQmlApplicationEngine engine;

  KLocalization::setupLocalizedContext (&engine);
  engine.addImageProvider (QStringLiteral ("tile"), new TileImageProvider (&game));
  qmlRegisterSingletonInstance ("io.github.sabriunal.Sancar", 1, 0, "Game", &game);
  qmlRegisterUncreatableType<SancarGame> ("io.github.sabriunal.Sancar", 1, 0, "SancarGame",
                                          QStringLiteral ("the game is Game"));
  qmlRegisterUncreatableType<AtomModel> ("io.github.sabriunal.Sancar", 1, 0, "AtomModel",
                                         QStringLiteral ("the atoms come with the game"));

  /* a game being played is continued next time */
  QObject::connect (&app, &QApplication::aboutToQuit, &game, &SancarGame::save);

  engine.load (QUrl (QStringLiteral ("qrc:/qml/Main.qml")));
  if (engine.rootObjects ().isEmpty ())
    return 1;

  return app.exec ();
}

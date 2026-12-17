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

/* what the About page tells, as the About dialog of the GTK application */
static KAboutData aboutData ()
{
  KAboutData about (QStringLiteral ("sancar-qt"), qs (_("Sancar")), QStringLiteral (VERSION),
                    qs (_("Slide atoms into place to build molecules")),
                    KAboutLicense::GPL_V2,
                    QStringLiteral ("© 1999–2005 Jens Finke, Guilherme de S. Pastore\n"
                                    "© 2026 Sabri Ünal"),
                    qs (_("Sancar is a fork of GNOME Atomix, ported to GTK 4 and libadwaita. It is not an official GNOME application."))
                    + QStringLiteral ("\n\n")
                    + qs (_("Named in honor of Aziz Sancar, who shared the 2015 Nobel Prize in Chemistry for his studies of DNA repair.")),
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
  about.addCredit (QStringLiteral ("Claude Code (Claude Opus 5.5)"),
                   qs (_("Made with the Claude Opus 5.5 model")), QString (),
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

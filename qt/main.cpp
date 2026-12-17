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

#include <KLocalizedQmlContext>
#include <KLocalizedString>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

int main (int argc, char *argv[])
{
  /* the core and the levels are translated with gettext, the QML with
   * KI18n, which reads the same catalogue */
  bindtextdomain (GETTEXT_PACKAGE, GNOMELOCALEDIR);
  bind_textdomain_codeset (GETTEXT_PACKAGE, "UTF-8");
  textdomain (GETTEXT_PACKAGE);

  QGuiApplication app (argc, argv);
  KLocalizedString::setApplicationDomain (GETTEXT_PACKAGE);
  app.setApplicationName (QStringLiteral ("sancar-qt"));
  app.setApplicationDisplayName (QString::fromUtf8 (_("Sancar")));
  app.setDesktopFileName (QStringLiteral (QT_APP_ID));
  app.setWindowIcon (QIcon::fromTheme (QStringLiteral (APP_ID)));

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
  QObject::connect (&app, &QGuiApplication::aboutToQuit, &game, &SancarGame::save);

  engine.load (QUrl (QStringLiteral ("qrc:/qml/Main.qml")));
  if (engine.rootObjects ().isEmpty ())
    return 1;

  return app.exec ();
}

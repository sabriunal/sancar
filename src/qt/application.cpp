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

#include "config.h"

#include "application.h"
#include "sancar-game.h"
#include "tile-image-provider.h"

#include <KLocalizedQmlContext>
#include <KLocalizedString>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

void sancarSetUpApplication ()
{
  KLocalizedString::setApplicationDomain (GETTEXT_PACKAGE);
  /* KI18n looks for the catalogue in the data directories; it is where
   * gettext finds it, which is not one of them outside of a Flatpak */
  KLocalizedString::addDomainLocaleDir (GETTEXT_PACKAGE, QStringLiteral (GNOMELOCALEDIR));

  /* the style of the KDE desktop, which Kirigami is made for */
  if (qEnvironmentVariableIsEmpty ("QT_QUICK_CONTROLS_STYLE"))
    QQuickStyle::setStyle (QStringLiteral ("org.kde.desktop"));
}

void sancarSetUpEngine (QQmlApplicationEngine *engine, SancarGame *game)
{
  KLocalization::setupLocalizedContext (engine);
  engine->addImageProvider (QStringLiteral ("tile"), new TileImageProvider (game));
  qmlRegisterSingletonInstance ("io.github.sabriunal.Sancar", 1, 0, "Game", game);
  qmlRegisterUncreatableType<SancarGame> ("io.github.sabriunal.Sancar", 1, 0, "SancarGame",
                                          QStringLiteral ("the game is Game"));
  qmlRegisterUncreatableType<AtomModel> ("io.github.sabriunal.Sancar", 1, 0, "AtomModel",
                                         QStringLiteral ("the atoms come with the game"));
}

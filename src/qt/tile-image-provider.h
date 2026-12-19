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

#pragma once

#include <QHash>
#include <QQuickImageProvider>

#include "core.h"

class SancarGame;

/* Draws the images of the themes for QML, as theme-gtk.c does for GTK:
 * SVG images with Qt SVG, PNG ones as Qt reads them. The id of an
 * image is the name of a theme and the images to draw, one over the
 * other, separated by commas: "default/floor,wall-horizontal". */
class TileImageProvider : public QQuickImageProvider
{
public:
  explicit TileImageProvider (SancarGame *game);

  QImage requestImage (const QString &id, QSize *size, const QSize &requestedSize) override;

private:
  QByteArray fileContents (Theme *theme, GQuark id);

  SancarGame *m_game;
  QHash<QString, QByteArray> m_files;  /* the contents of the image files read */
};

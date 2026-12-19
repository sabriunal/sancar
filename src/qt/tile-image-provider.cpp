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

#include "tile-image-provider.h"

#include "sancar-game.h"

#include <QPainter>
#include <QSvgRenderer>

/* the size images are drawn at when none is asked for: four times that
 * of a tile, as for GTK, so that they stay sharp on a larger board */
static const int RENDER_SCALE = 4;

TileImageProvider::TileImageProvider (SancarGame *game)
  : QQuickImageProvider (QQuickImageProvider::Image),
    m_game (game)
{
}

/* The contents of an image file. The URI may be one of GIO: the themes
 * built into the application are in its resources. */
/* the contents of the file of an image of the theme, empty if it cannot
 * be read */
QByteArray TileImageProvider::fileContents (Theme *theme, GQuark id)
{
  const gchar *uri = theme_get_image_uri (theme, id);
  QString key = QString::fromUtf8 (uri);
  auto found = m_files.constFind (key);

  if (found != m_files.constEnd ())
    return *found;

  g_autoptr (GError) error = nullptr;
  g_autoptr (GBytes) bytes = theme_load_image (theme, id, &error);
  QByteArray contents;

  if (bytes != nullptr)
    contents = QByteArray (static_cast<const char *> (g_bytes_get_data (bytes, nullptr)),
                           (qsizetype) g_bytes_get_size (bytes));
  else
    g_warning ("Couldn’t load image %s: %s", uri, error->message);

  /* an image that cannot be read is not tried again */
  m_files.insert (key, contents);
  return contents;
}

QImage TileImageProvider::requestImage (const QString &id, QSize *size, const QSize &requestedSize)
{
  int slash = id.indexOf (QLatin1Char ('/'));
  g_autoptr (Theme) theme = m_game->theme (id.left (slash));
  QSize imageSize = requestedSize;
  gint tileWidth = 0, tileHeight = 0;

  if (theme == nullptr)
    return QImage ();

  theme_get_tile_size (theme, &tileWidth, &tileHeight);
  if (imageSize.width () <= 0 || imageSize.height () <= 0)
    imageSize = QSize (tileWidth * RENDER_SCALE, tileHeight * RENDER_SCALE);

  QImage image (imageSize, QImage::Format_ARGB32_Premultiplied);
  image.fill (Qt::transparent);
  QPainter painter (&image);
  painter.setRenderHint (QPainter::Antialiasing);
  painter.setRenderHint (QPainter::SmoothPixmapTransform);

  const QStringList names = id.mid (slash + 1).split (QLatin1Char (','), Qt::SkipEmptyParts);
  for (const QString &name : names)
    {
      GQuark quark = g_quark_from_string (name.toUtf8 ().constData ());
      QByteArray contents;

      if (theme_get_image_uri (theme, quark) == nullptr)
        continue;

      contents = fileContents (theme, quark);
      if (contents.isEmpty ())
        continue;

      painter.setOpacity (theme_get_image_alpha (theme, quark) / 255.0);
      if (theme_image_is_svg (theme, quark))
        {
          /* without the filters and what else is not in SVG Tiny: the
           * themes of Sancar do not need it, and one made by anyone could
           * misuse it */
          QSvgRenderer renderer;

          renderer.setOptions (QtSvg::Tiny12FeaturesOnly);
          if (renderer.load (contents))
            renderer.render (&painter, QRectF (QPointF (0, 0), imageSize));
        }
      else
        /* only as PNG, not with the decoders of other images Qt has */
        painter.drawImage (QRectF (QPointF (0, 0), imageSize), QImage::fromData (contents, "PNG"));
    }
  painter.end ();

  if (size != nullptr)
    *size = imageSize;

  return image;
}

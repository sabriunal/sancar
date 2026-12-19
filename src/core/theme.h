/* Atomix -- a little puzzle game about atoms and molecules.
 * Copyright (C) 1999-2001 Jens Finke
 * Copyright (C) 2005 Guilherme de S. Pastore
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

#ifndef _ATOMIX_THEME_H_
#define _ATOMIX_THEME_H_

#include <glib-object.h>
#include "tile.h"

G_BEGIN_DECLS

#define THEME_TYPE (ATOMIX_TYPE_THEME)
#define ATOMIX_TYPE_THEME (theme_get_type ())
G_DECLARE_FINAL_TYPE (Theme, theme, ATOMIX, THEME, GObject)
#define THEME(o) ATOMIX_THEME (o)
#define IS_THEME(o) ATOMIX_IS_THEME (o)

/* This class can't be directly instantiated. Use
 * ThemeManager to get a Theme object.
 *
 * A theme tells which image files make the tiles, and with which
 * opacity; it does not draw them. Each user interface draws them in its
 * own way: the GTK one with theme-gtk.h. */

/* the images of a tile, in the order they are drawn: its underlays, its
 * own image and its overlays; an array of GQuark, the ids of the images */
GArray *theme_get_tile_layers (Theme * theme, Tile * tile);

/* the URI of the file of an image, and the opacity it is drawn with,
 * from 0 to 255; NULL and 0 if the theme has no such image */
const gchar *theme_get_image_uri (Theme * theme, GQuark id);
gint theme_get_image_alpha (Theme * theme, GQuark id);

/* Reads the file of an image, to be drawn: a regular file that is an SVG
 * image, or a PNG one that is not too large; NULL with an error if it is
 * neither. An SVG image is to be drawn without the files it may refer
 * to. */
GBytes *theme_load_image (Theme * theme, GQuark id, GError ** error);

/* if an image is SVG, and not PNG */
gboolean theme_image_is_svg (Theme * theme, GQuark id);

void theme_get_tile_size (Theme * theme, gint * width, gint * height);
gchar *theme_get_name (Theme * theme);

gboolean theme_apply_decoration (Theme * theme, Tile * tile);

G_END_DECLS

#endif /* _ATOMIX_THEME_H_ */

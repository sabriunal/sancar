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

#ifndef _ATOMIX_THEME_GTK_H_
#define _ATOMIX_THEME_GTK_H_

#include <gdk/gdk.h>
#include "theme.h"

/* The images of a theme, drawn for GTK: SVG images with librsvg, other
 * images with GDK, into textures. */

/* Tile images are rendered at this many times their logical size, so
 * that they stay sharp when the board is shown scaled up. */
#define THEME_RENDER_SCALE 4

G_BEGIN_DECLS

GdkTexture *theme_get_tile_texture (Theme * theme, Tile * tile);

GdkTexture *theme_get_selector_texture (Theme * theme);

void theme_get_selector_arrow_textures (Theme * theme, GdkTexture ** arrows);

G_END_DECLS

#endif /* _ATOMIX_THEME_GTK_H_ */

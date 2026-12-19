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

#include "theme-gtk.h"

#include <cairo.h>
#include <librsvg/rsvg.h>

/* The images of a theme are drawn once, at the size the tiles are
 * rendered and with their opacity, and kept with the theme: the id of
 * an image gives its surface, or NULL if it could not be drawn. The
 * textures of the tiles are kept too, so that tiles that look alike share
 * one: the ids of the images of a tile, one after the other, give its
 * texture. */

static void unref_surface (gpointer surface)
{
  if (surface != NULL)
    cairo_surface_destroy (surface);
}

static GHashTable *get_images (Theme *theme)
{
  GQuark quark = g_quark_from_static_string ("sancar-theme-gtk-images");
  GHashTable *images = g_object_get_qdata (G_OBJECT (theme), quark);

  if (images == NULL)
    {
      images = g_hash_table_new_full (NULL, NULL, NULL, unref_surface);
      g_object_set_qdata_full (G_OBJECT (theme), quark, images,
                               (GDestroyNotify) g_hash_table_unref);
    }

  return images;
}

static GHashTable *get_textures (Theme *theme)
{
  GQuark quark = g_quark_from_static_string ("sancar-theme-gtk-textures");
  GHashTable *textures = g_object_get_qdata (G_OBJECT (theme), quark);

  if (textures == NULL)
    {
      textures = g_hash_table_new_full (g_str_hash, g_str_equal, g_free, g_object_unref);
      g_object_set_qdata_full (G_OBJECT (theme), quark, textures,
                               (GDestroyNotify) g_hash_table_unref);
    }

  return textures;
}

/* Makes a texture from a cairo image surface; both keep their pixels
 * premultiplied, in the same order. */
static GdkTexture *texture_from_surface (cairo_surface_t *surface)
{
  g_autoptr (GBytes) bytes = NULL;
  gint height, stride;

  cairo_surface_flush (surface);

  height = cairo_image_surface_get_height (surface);
  stride = cairo_image_surface_get_stride (surface);
  bytes = g_bytes_new (cairo_image_surface_get_data (surface), (gsize) height * stride);

  return gdk_memory_texture_new (cairo_image_surface_get_width (surface), height,
                                 GDK_MEMORY_DEFAULT, bytes, stride);
}

static cairo_surface_t *create_surface (gint width, gint height)
{
  return cairo_image_surface_create (CAIRO_FORMAT_ARGB32, width, height);
}

/* Draws an SVG image at the size of the surface. It is read without the
 * place it comes from, so that librsvg loads no other file for it. */
static gboolean draw_svg (GBytes *bytes, cairo_surface_t *surface, GError **error)
{
  RsvgHandle *handle;
  RsvgRectangle viewport = { 0, 0, cairo_image_surface_get_width (surface),
                             cairo_image_surface_get_height (surface) };
  gsize length;
  const guint8 *data = g_bytes_get_data (bytes, &length);
  cairo_t *cr;
  gboolean drawn;

  handle = rsvg_handle_new_from_data (data, length, error);
  if (handle == NULL)
    return FALSE;

  cr = cairo_create (surface);
  drawn = rsvg_handle_render_document (handle, cr, &viewport, error);
  cairo_destroy (cr);
  g_object_unref (handle);

  return drawn;
}

/* draws an image that is not SVG, scaled to the size of the surface */
static gboolean draw_bitmap (GBytes *bytes, cairo_surface_t *surface, GError **error)
{
  g_autoptr (GdkTexture) texture = NULL;
  g_autofree guchar *data = NULL;
  cairo_surface_t *image;
  cairo_t *cr;
  gint width, height, stride;

  texture = gdk_texture_new_from_bytes (bytes, error);
  if (texture == NULL)
    return FALSE;

  /* textures download in the format of cairo image surfaces */
  width = gdk_texture_get_width (texture);
  height = gdk_texture_get_height (texture);
  stride = cairo_format_stride_for_width (CAIRO_FORMAT_ARGB32, width);
  data = g_malloc ((gsize) height * stride);
  gdk_texture_download (texture, data, stride);
  image = cairo_image_surface_create_for_data (data, CAIRO_FORMAT_ARGB32, width, height, stride);

  cr = cairo_create (surface);
  cairo_scale (cr, (gdouble) cairo_image_surface_get_width (surface) / width,
               (gdouble) cairo_image_surface_get_height (surface) / height);
  cairo_set_source_surface (cr, image, 0, 0);
  cairo_paint (cr);
  cairo_destroy (cr);
  cairo_surface_destroy (image);

  return TRUE;
}

/* Draws the image of the theme at the given size: SVG images are
 * rendered at that size, others are scaled. */
static cairo_surface_t *load_image (Theme *theme, GQuark id, gint width, gint height)
{
  g_autoptr (GBytes) bytes = NULL;
  g_autoptr (GError) error = NULL;
  cairo_surface_t *surface;
  gboolean drawn;

  bytes = theme_load_image (theme, id, &error);
  if (bytes == NULL)
    {
      g_warning ("Couldn’t load image %s: %s", theme_get_image_uri (theme, id), error->message);
      return NULL;
    }

  surface = create_surface (width, height);
  if (theme_image_is_svg (theme, id))
    drawn = draw_svg (bytes, surface, &error);
  else
    drawn = draw_bitmap (bytes, surface, &error);

  if (!drawn)
    {
      g_warning ("Couldn’t draw image %s: %s", theme_get_image_uri (theme, id),
                 error != NULL ? error->message : "unknown error");
      g_clear_pointer (&surface, cairo_surface_destroy);
    }

  return surface;
}

/* the image, drawn at the size the theme renders its tiles, and with
 * its opacity; NULL if it cannot be drawn */
static cairo_surface_t *get_image (Theme *theme, GQuark id)
{
  GHashTable *images = get_images (theme);
  cairo_surface_t *image;
  gint alpha, tw, th;

  if (g_hash_table_lookup_extended (images, GUINT_TO_POINTER (id), NULL, (gpointer *) &image))
    return image;

  alpha = theme_get_image_alpha (theme, id);
  theme_get_tile_size (theme, &tw, &th);

  image = NULL;
  if (theme_get_image_uri (theme, id) != NULL)
    image = load_image (theme, id, tw * THEME_RENDER_SCALE, th * THEME_RENDER_SCALE);

  if (image != NULL && alpha < 255)
    {
      cairo_surface_t *faded = create_surface (cairo_image_surface_get_width (image),
                                               cairo_image_surface_get_height (image));
      cairo_t *cr = cairo_create (faded);

      cairo_set_source_surface (cr, image, 0, 0);
      cairo_paint_with_alpha (cr, alpha / 255.0);
      cairo_destroy (cr);
      cairo_surface_destroy (image);
      image = faded;
    }

  /* an image that cannot be drawn is not tried again */
  g_hash_table_insert (images, GUINT_TO_POINTER (id), image);

  return image;
}

/* The image of a tile: its underlays, its own image and its overlays,
 * drawn one over the other. */
GdkTexture *theme_get_tile_texture (Theme *theme, Tile *tile)
{
  g_autoptr (GArray) layers = NULL;
  g_autoptr (GString) key = g_string_new (NULL);
  GHashTable *textures;
  cairo_surface_t *surface;
  GdkTexture *texture;
  cairo_t *cr;
  gint tw, th;
  guint i;

  g_return_val_if_fail (IS_THEME (theme), NULL);
  g_return_val_if_fail (IS_TILE (tile), NULL);

  textures = get_textures (theme);
  layers = theme_get_tile_layers (theme, tile);
  for (i = 0; i < layers->len; i++)
    if (get_image (theme, g_array_index (layers, GQuark, i)) != NULL)
      g_string_append_printf (key, "%u ", g_array_index (layers, GQuark, i));

  texture = g_hash_table_lookup (textures, key->str);
  if (texture != NULL)
    return g_object_ref (texture);

  theme_get_tile_size (theme, &tw, &th);
  surface = create_surface (tw * THEME_RENDER_SCALE, th * THEME_RENDER_SCALE);
  cr = cairo_create (surface);

  for (i = 0; i < layers->len; i++)
    {
      cairo_surface_t *image = get_image (theme, g_array_index (layers, GQuark, i));

      if (image == NULL)
        continue;

      cairo_set_source_surface (cr, image, 0, 0);
      cairo_paint (cr);
    }

  cairo_destroy (cr);
  texture = texture_from_surface (surface);
  cairo_surface_destroy (surface);
  g_hash_table_insert (textures, g_string_free (g_steal_pointer (&key), FALSE),
                       g_object_ref (texture));

  return texture;
}

/* the texture of one image of the theme; nothing is seen in it if the
 * theme does not have the image */
static GdkTexture *get_image_texture (Theme *theme, const gchar *name)
{
  g_autoptr (Tile) tile = tile_new (TILE_TYPE_NONE);

  tile_set_base_id (tile, g_quark_from_string (name));
  return theme_get_tile_texture (theme, tile);
}

GdkTexture *theme_get_selector_texture (Theme *theme)
{
  g_return_val_if_fail (IS_THEME (theme), NULL);

  return get_image_texture (theme, "cursor");
}

/* the arrows of the selector: top, right, bottom and left */
void theme_get_selector_arrow_textures (Theme *theme, GdkTexture **arrows)
{
  const gchar *names[4] = { "arrow-top", "arrow-right", "arrow-bottom", "arrow-left" };
  gint i;

  g_return_if_fail (IS_THEME (theme));

  for (i = 0; i < 4; i++)
    arrows[i] = get_image_texture (theme, names[i]);
}

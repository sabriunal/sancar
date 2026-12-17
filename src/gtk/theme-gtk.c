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
 * an image gives its surface, or NULL if it could not be drawn. */

static GQuark images_quark (void)
{
  return g_quark_from_static_string ("sancar-theme-gtk-images");
}

static GHashTable *get_images (Theme *theme)
{
  GHashTable *images = g_object_get_qdata (G_OBJECT (theme), images_quark ());

  if (images == NULL)
    {
      images = g_hash_table_new_full (NULL, NULL, NULL,
                                      (GDestroyNotify) cairo_surface_destroy);
      g_object_set_qdata_full (G_OBJECT (theme), images_quark (), images,
                               (GDestroyNotify) g_hash_table_unref);
    }

  return images;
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

/* draws an image that is not SVG, scaled to the size of the surface */
static gboolean draw_bitmap (GFile *file, cairo_surface_t *surface, GError **error)
{
  g_autoptr (GdkTexture) texture = NULL;
  g_autofree guchar *data = NULL;
  cairo_surface_t *image;
  cairo_t *cr;
  gint width, height, stride;

  texture = gdk_texture_new_from_file (file, error);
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

/* Draws the image with the given URI at the given size: SVG images are
 * rendered at that size, others are scaled. */
static cairo_surface_t *load_image_file (const gchar *uri, gint width, gint height)
{
  g_autoptr (GFile) file = NULL;
  g_autoptr (GError) error = NULL;
  cairo_surface_t *surface;

  file = g_file_new_for_uri (uri);
  surface = create_surface (width, height);

  if (g_str_has_suffix (uri, ".svg"))
    {
      RsvgHandle *handle = rsvg_handle_new_from_gfile_sync (file, RSVG_HANDLE_FLAGS_NONE, NULL, &error);
      RsvgRectangle viewport = { 0, 0, width, height };
      cairo_t *cr;
      gboolean drawn = FALSE;

      if (handle != NULL)
        {
          cr = cairo_create (surface);
          drawn = rsvg_handle_render_document (handle, cr, &viewport, &error);
          cairo_destroy (cr);
          g_object_unref (handle);
        }
      if (!drawn)
        g_clear_pointer (&surface, cairo_surface_destroy);
    }
  else if (!draw_bitmap (file, surface, &error))
    g_clear_pointer (&surface, cairo_surface_destroy);

  if (error != NULL)
    g_warning ("Couldn’t load image %s: %s", uri, error->message);

  return surface;
}

/* the image, drawn at the size the theme renders its tiles, and with
 * its opacity; NULL if it cannot be drawn */
static cairo_surface_t *get_image (Theme *theme, GQuark id)
{
  GHashTable *images = get_images (theme);
  cairo_surface_t *image;
  const gchar *uri;
  gint alpha, tw, th;

  if (g_hash_table_lookup_extended (images, GUINT_TO_POINTER (id), NULL, (gpointer *) &image))
    return image;

  uri = theme_get_image_uri (theme, id);
  alpha = theme_get_image_alpha (theme, id);
  theme_get_tile_size (theme, &tw, &th);

  image = NULL;
  if (uri != NULL && tw > 0 && th > 0)
    image = load_image_file (uri, tw * THEME_RENDER_SCALE, th * THEME_RENDER_SCALE);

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
  cairo_surface_t *surface;
  GdkTexture *texture;
  cairo_t *cr;
  gint tw, th;
  guint i;

  g_return_val_if_fail (IS_THEME (theme), NULL);
  g_return_val_if_fail (IS_TILE (tile), NULL);

  theme_get_tile_size (theme, &tw, &th);
  surface = create_surface (tw * THEME_RENDER_SCALE, th * THEME_RENDER_SCALE);
  cr = cairo_create (surface);

  layers = theme_get_tile_layers (theme, tile);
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

  return texture;
}

/* the texture of one image of the theme, or NULL */
static GdkTexture *get_image_texture (Theme *theme, const gchar *name)
{
  cairo_surface_t *image = get_image (theme, g_quark_from_string (name));

  return image != NULL ? texture_from_surface (image) : NULL;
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

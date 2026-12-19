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

#include <gio/gio.h>
#include "file-util.h"
#include "theme.h"
#include "theme-private.h"

#include <math.h>
#include <string.h>

/*=================================================================

  Declaration of internal functions

  ---------------------------------------------------------------*/

static void theme_finalize (GObject *object);
static void destroy_theme_image (gpointer data);

G_DEFINE_FINAL_TYPE (Theme, theme, G_TYPE_OBJECT)

/*=================================================================

  Theme creation, initialisation and clean up

  ---------------------------------------------------------------*/

static void theme_class_init (ThemeClass *klass)
{
  G_OBJECT_CLASS (klass)->finalize = theme_finalize;
}

static void theme_init (Theme *theme)
{
  g_datalist_init (&theme->images);
}

static void theme_finalize (GObject *object)
{
  Theme *theme = THEME (object);

  g_return_if_fail (theme != NULL);


  if (theme->name)
    g_free (theme->name);
  theme->name = NULL;

  if (theme->path)
    g_free (theme->path);
  theme->path = NULL;

  if (theme->images)
    g_datalist_clear (&theme->images);

  G_OBJECT_CLASS (theme_parent_class)->finalize (object);
}

Theme *theme_new (void)
{
  Theme *theme;
  theme = THEME (g_object_new (THEME_TYPE, NULL));
  return theme;
}

/*=================================================================

  Theme functions

  ---------------------------------------------------------------*/

gchar *theme_get_name (Theme *theme)
{
  g_return_val_if_fail (IS_THEME (theme), NULL);

  return theme->name;
}

static void destroy_theme_image (gpointer data)
{
  ThemeImage *ti;

  ti = (ThemeImage *) data;

  if (ti == NULL)
    return;

  if (ti->file)
    g_free (ti->file);

  if (ti->decorations)
    g_slist_free (ti->decorations);

  g_free (ti);
}

/*=================================================================

  The size of an image, read from its file

  ---------------------------------------------------------------*/

/* pixels in one unit of length of SVG */
static const struct
{
  const gchar *unit;
  gdouble pixels;
} svg_units[] =
  {
    { "", 1 },
    { "px", 1 },
    { "pt", 96.0 / 72 },
    { "pc", 16 },
    { "mm", 96 / 25.4 },
    { "cm", 96 / 2.54 },
    { "in", 96 },
  };

/* a length of SVG in pixels: FALSE if it is not given in an absolute
 * unit, for example as a percentage */
static gboolean parse_svg_length (const gchar *text, gdouble *pixels)
{
  gchar *end;
  gdouble value;
  gsize i;

  if (text == NULL)
    return FALSE;

  value = g_ascii_strtod (text, &end);
  /* not a number is not larger than 0 either */
  if (end == text || !(value > 0))
    return FALSE;

  g_strstrip (end);
  for (i = 0; i < G_N_ELEMENTS (svg_units); i++)
    if (g_strcmp0 (end, svg_units[i].unit) == 0)
      {
        *pixels = value * svg_units[i].pixels;
        return TRUE;
      }

  return FALSE;
}

typedef struct
{
  gdouble width;
  gdouble height;
  gboolean found;
} SvgSize;

/* reads the size from the attributes of the root element, and stops */
static void svg_size_start_element (GMarkupParseContext *context,
                                    const gchar         *element_name,
                                    const gchar        **attribute_names,
                                    const gchar        **attribute_values,
                                    gpointer             user_data,
                                    GError             **error)
{
  SvgSize *size = user_data;
  g_autofree gchar *width = NULL;
  g_autofree gchar *height = NULL;
  const gchar *view_box = NULL;
  gint i;

  for (i = 0; attribute_names[i] != NULL; i++)
    {
      if (g_strcmp0 (attribute_names[i], "width") == 0)
        width = g_strdup (attribute_values[i]);
      else if (g_strcmp0 (attribute_names[i], "height") == 0)
        height = g_strdup (attribute_values[i]);
      else if (g_strcmp0 (attribute_names[i], "viewBox") == 0)
        view_box = attribute_values[i];
    }

  if (parse_svg_length (width, &size->width) && parse_svg_length (height, &size->height))
    size->found = TRUE;
  else if (view_box != NULL)
    {
      g_auto (GStrv) values = g_strsplit_set (view_box, " ,\t\n", -1);
      gdouble numbers[4];
      gint n = 0;

      for (i = 0; values[i] != NULL && n < 4; i++)
        if (*values[i] != '\0')
          numbers[n++] = g_ascii_strtod (values[i], NULL);

      if (n == 4 && numbers[2] > 0 && numbers[3] > 0)
        {
          size->width = numbers[2];
          size->height = numbers[3];
          size->found = TRUE;
        }
    }

  /* only the root element is needed */
  g_set_error_literal (error, G_MARKUP_ERROR, G_MARKUP_ERROR_INVALID_CONTENT, "done");
}

static gboolean read_svg_size (const gchar *data, gsize length, gint *width, gint *height)
{
  static const GMarkupParser parser = { svg_size_start_element, NULL, NULL, NULL, NULL };
  SvgSize size = { 0, 0, FALSE };
  GMarkupParseContext *context;

  context = g_markup_parse_context_new (&parser, 0, &size, NULL);
  g_markup_parse_context_parse (context, data, length, NULL);
  g_markup_parse_context_free (context);

  /* before they are made whole numbers, which may not hold them */
  if (!size.found || !(size.width <= THEME_MAX_TILE_SIZE && size.height <= THEME_MAX_TILE_SIZE))
    return FALSE;

  *width = (gint) ceil (size.width);
  *height = (gint) ceil (size.height);
  return TRUE;
}

/* the width and height in the header of a PNG image */
static gboolean read_png_size (const guchar *data, gsize length, gint *width, gint *height)
{
  static const guchar signature[8] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n' };
  guint32 w, h;

  if (length < 24 || memcmp (data, signature, 8) != 0 || memcmp (data + 12, "IHDR", 4) != 0)
    return FALSE;

  memcpy (&w, data + 16, sizeof w);
  memcpy (&h, data + 20, sizeof h);
  *width = (gint) GUINT32_FROM_BE (w);
  *height = (gint) GUINT32_FROM_BE (h);
  return *width > 0 && *height > 0;
}

/* the largest file of an image, in bytes */
#define IMAGE_MAX_FILE_SIZE (4 * 1024 * 1024)

/* the largest side of a PNG image, in pixels: it is scaled to the size the
 * tiles are drawn at, which is not larger */
#define IMAGE_MAX_SIZE 1024

static gboolean is_svg (const gchar *uri)
{
  return g_str_has_suffix (uri, ".svg");
}

/* Reads the size of the tiles of a theme from the file of an SVG or PNG
 * image, without drawing it: the size an SVG image gives itself, or else
 * that of its view box, and the size of a PNG image in pixels. */
gboolean theme_read_image_size (const gchar *uri, gint *width, gint *height)
{
  g_autoptr (GFile) file = NULL;
  g_autoptr (GError) error = NULL;
  g_autofree gchar *data = NULL;
  gsize length;
  gboolean read;
  gint w = 0, h = 0;

  g_return_val_if_fail (uri != NULL, FALSE);

  file = g_file_new_for_uri (uri);
  if (!load_file (file, IMAGE_MAX_FILE_SIZE, &data, &length, &error))
    {
      g_warning ("Couldn’t read image %s: %s", uri, error->message);
      return FALSE;
    }

  if (is_svg (uri))
    read = read_svg_size (data, length, &w, &h);
  else
    read = read_png_size ((const guchar *) data, length, &w, &h);

  if (!read || w > THEME_MAX_TILE_SIZE || h > THEME_MAX_TILE_SIZE)
    {
      g_warning ("Couldn’t read the size of image %s: it must be SVG or PNG, of at most %d × %d pixels",
                 uri, THEME_MAX_TILE_SIZE, THEME_MAX_TILE_SIZE);
      return FALSE;
    }

  *width = w;
  *height = h;
  return TRUE;
}

gboolean theme_image_is_svg (Theme *theme, GQuark id)
{
  const gchar *uri = theme_get_image_uri (theme, id);

  return uri != NULL && is_svg (uri);
}

GBytes *theme_load_image (Theme *theme, GQuark id, GError **error)
{
  const gchar *uri = theme_get_image_uri (theme, id);
  g_autoptr (GFile) file = NULL;
  g_autofree gchar *data = NULL;
  gsize length;
  gint width, height;

  if (uri == NULL)
    {
      g_set_error_literal (error, G_IO_ERROR, G_IO_ERROR_NOT_FOUND, "the theme has no such image");
      return NULL;
    }

  file = g_file_new_for_uri (uri);
  if (!load_file (file, IMAGE_MAX_FILE_SIZE, &data, &length, error))
    return NULL;

  /* what is not PNG is not given to the decoders of other images, and a
   * large one is not decoded: a small file may hold it */
  if (!is_svg (uri) &&
      (!read_png_size ((const guchar *) data, length, &width, &height) ||
       width > IMAGE_MAX_SIZE || height > IMAGE_MAX_SIZE))
    {
      g_set_error (error, G_IO_ERROR, G_IO_ERROR_INVALID_DATA,
                   "it must be SVG, or PNG of at most %d × %d pixels", IMAGE_MAX_SIZE, IMAGE_MAX_SIZE);
      return NULL;
    }

  return g_bytes_new_take (g_steal_pointer (&data), length);
}

/*=================================================================

  The images of the tiles

  ---------------------------------------------------------------*/

gboolean theme_apply_decoration (Theme *theme, Tile *tile)
{
  static int counter = 0;
  ThemeImage *ti;
  gint n_decorations;
  GQuark decor_id;

  if (tile == NULL)
    return FALSE;

  g_return_val_if_fail (IS_THEME (theme), FALSE);
  g_return_val_if_fail (IS_TILE (tile), FALSE);

  /* a tile of a level may have an image the theme does not have */
  ti = g_datalist_id_get_data (&theme->images, tile_get_base_id (tile));
  if (ti == NULL || ti->decorations == NULL)
    return FALSE;

  n_decorations = g_slist_length (ti->decorations);
  decor_id = GPOINTER_TO_QUARK (g_slist_nth_data (ti->decorations,
                                        counter++ % n_decorations));
  tile_add_sub_id (tile, decor_id, TILE_SUB_OVERLAY);

  return TRUE;
}

static void append_layers (GArray *layers, GSList *ids)
{
  GSList *elem;

  for (elem = ids; elem != NULL; elem = elem->next)
    {
      GQuark id = GPOINTER_TO_QUARK (elem->data);

      g_array_append_val (layers, id);
    }
}

/* The images of a tile: its underlays, its own image and its overlays,
 * in the order they are drawn, one over the other. */
GArray *theme_get_tile_layers (Theme *theme, Tile *tile)
{
  GArray *layers;
  GQuark base;

  g_return_val_if_fail (IS_THEME (theme), NULL);
  g_return_val_if_fail (IS_TILE (tile), NULL);

  layers = g_array_new (FALSE, FALSE, sizeof (GQuark));
  append_layers (layers, tile_get_sub_ids (tile, TILE_SUB_UNDERLAY));
  base = tile_get_base_id (tile);
  g_array_append_val (layers, base);
  append_layers (layers, tile_get_sub_ids (tile, TILE_SUB_OVERLAY));

  return layers;
}

const gchar *theme_get_image_uri (Theme *theme, GQuark id)
{
  ThemeImage *ti;

  g_return_val_if_fail (IS_THEME (theme), NULL);

  ti = g_datalist_id_get_data (&theme->images, id);
  return ti != NULL ? ti->file : NULL;
}

gint theme_get_image_alpha (Theme *theme, GQuark id)
{
  ThemeImage *ti;

  g_return_val_if_fail (IS_THEME (theme), 0);

  ti = g_datalist_id_get_data (&theme->images, id);
  return ti != NULL ? ti->alpha : 0;
}

void theme_get_tile_size (Theme *theme, gint *width, gint *height)
{
  *width = *height = 0;

  g_return_if_fail (IS_THEME (theme));

  *width = theme->tile_width;
  *height = theme->tile_height;
}

GQuark theme_add_image (Theme *theme, const gchar *src, gint alpha)
{
  ThemeImage *ti;
  gchar *filename;
  gchar *suffix;

  g_return_val_if_fail (IS_THEME (theme), 0);
  g_return_val_if_fail (src != NULL, 0);
  g_return_val_if_fail (0 <= alpha && alpha <= 255, 0);

  ti = g_new0 (ThemeImage, 1);
  ti->file = g_strdup (src);
  ti->alpha = alpha;
  ti->decorations = NULL;

  filename = g_path_get_basename (src);
  suffix = g_strrstr (filename, ".");
  if (suffix != NULL)
    *suffix = '\0';

  ti->id = g_quark_from_string (filename);

  g_datalist_id_set_data_full (&theme->images,
                               ti->id, ti, destroy_theme_image);

  g_free (filename);

  return ti->id;
}

void theme_add_image_decoration (Theme *theme, GQuark base, GQuark decor)
{
  ThemeImage *ti;

  g_return_if_fail (IS_THEME (theme));

  ti = g_datalist_id_get_data (&theme->images, base);
  if (ti == NULL)
    return;

  ti->decorations = g_slist_append (ti->decorations, GQUARK_TO_POINTER (decor));
}

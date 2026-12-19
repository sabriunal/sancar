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

/* The themes, as the core of the game reads them, without drawing them:
 * the size of their tiles, their images and the images of a tile. */

#include <gio/gio.h>

#include <sys/stat.h>
#include <unistd.h>

#include "playfield.h"
#include "theme-manager.h"
#include "theme-private.h"

static ThemeManager *tm;

static void test_builtin_themes (void)
{
  const gchar *names[] = { "default", "default-dark", "default-hc", "default-hc-dark" };
  gsize i;

  for (i = 0; i < G_N_ELEMENTS (names); i++)
    {
      g_autoptr (Theme) theme = theme_manager_get_theme (tm, names[i]);
      gint width, height;

      g_assert_nonnull (theme);
      theme_get_tile_size (theme, &width, &height);
      g_assert_cmpint (width, ==, 32);
      g_assert_cmpint (height, ==, 32);
    }
}

static void test_images (void)
{
  g_autoptr (Theme) theme = theme_manager_get_theme (tm, "default");
  GQuark shadow = g_quark_from_string ("shadow-top");
  GQuark wall = g_quark_from_string ("wall-horizontal");

  g_assert_true (g_str_has_suffix (theme_get_image_uri (theme, shadow), "/shadow-top.svg"));
  g_assert_cmpint (theme_get_image_alpha (theme, shadow), ==, 77);
  g_assert_cmpint (theme_get_image_alpha (theme, wall), ==, 255);

  g_assert_null (theme_get_image_uri (theme, g_quark_from_string ("no-such-image")));
  g_assert_cmpint (theme_get_image_alpha (theme, g_quark_from_string ("no-such-image")), ==, 0);
}

/* the images of a tile are drawn from the bottom: its underlays, its
 * own image, then its overlays */
static void test_tile_layers (void)
{
  g_autoptr (Theme) theme = theme_manager_get_theme (tm, "default");
  g_autoptr (Tile) tile = tile_new (TILE_TYPE_WALL);
  g_autoptr (GArray) layers = NULL;
  GQuark floor = g_quark_from_string ("floor");
  GQuark wall = g_quark_from_string ("wall-horizontal");
  GQuark fence = g_quark_from_string ("decor-fence");

  tile_set_base_id (tile, wall);
  tile_add_sub_id (tile, fence, TILE_SUB_OVERLAY);
  tile_add_sub_id (tile, floor, TILE_SUB_UNDERLAY);

  layers = theme_get_tile_layers (theme, tile);
  g_assert_cmpuint (layers->len, ==, 3);
  g_assert_cmpuint (g_array_index (layers, GQuark, 0), ==, floor);
  g_assert_cmpuint (g_array_index (layers, GQuark, 1), ==, wall);
  g_assert_cmpuint (g_array_index (layers, GQuark, 2), ==, fence);
}

/* writes a file in the temporary directory of the test, and gives its URI */
static gchar *write_file (const gchar *name, const gchar *contents, gsize length)
{
  g_autofree gchar *path = g_build_filename (g_get_tmp_dir (), name, NULL);

  g_assert_true (g_file_set_contents (path, contents, length, NULL));
  return g_filename_to_uri (path, NULL, NULL);
}

static void assert_size (const gchar *name, const gchar *contents, gsize length,
                         gint width, gint height)
{
  g_autofree gchar *uri = write_file (name, contents, length);
  gint w = 0, h = 0;

  g_assert_true (theme_read_image_size (uri, &w, &h));
  g_assert_cmpint (w, ==, width);
  g_assert_cmpint (h, ==, height);
}

#define SVG(attributes) "<?xml version=\"1.0\"?>\n<svg xmlns=\"http://www.w3.org/2000/svg\" " attributes "><rect/></svg>"

static void test_image_size (void)
{
  /* the PNG signature and the start of its header: 48 by 24 pixels */
  static const gchar png[24] =
    {
      '\x89', 'P', 'N', 'G', '\r', '\n', '\x1a', '\n',
      0, 0, 0, 13, 'I', 'H', 'D', 'R',
      0, 0, 0, 48, 0, 0, 0, 24,
    };
  g_autofree gchar *unknown = NULL;
  gint w = 0, h = 0;

  assert_size ("pixels.svg", SVG ("width=\"32\" height=\"16px\" viewBox=\"0 0 8 4\""), -1, 32, 16);
  /* 8 mm are 30.2 pixels, which take 31 */
  assert_size ("units.svg", SVG ("width=\"8mm\" height=\"12pt\""), -1, 31, 16);
  assert_size ("view-box.svg", SVG ("viewBox=\"0 0 40 20\""), -1, 40, 20);
  /* a size relative to the place of the image tells nothing */
  assert_size ("percent.svg", SVG ("width=\"100%\" height=\"100%\" viewBox=\"0,0,12,34\""), -1, 12, 34);
  assert_size ("image.png", png, sizeof png, 48, 24);

  /* an image of another kind is not read */
  unknown = write_file ("image.jpg", "\xff\xd8\xff\xe0", 4);
  /* the core of the game logs without a domain of its own */
  g_test_expect_message (NULL, G_LOG_LEVEL_WARNING, "*must be SVG or PNG*");
  g_assert_false (theme_read_image_size (unknown, &w, &h));
  g_test_assert_expected_messages ();
}

/* an image that gives the tiles no size, or one that is not a size, is not
 * one to take it from: the sizes are multiplied when the tiles are drawn */
static void test_odd_image_size (void)
{
  static const gchar *svgs[] = {
    SVG ("width=\"nan\" height=\"nan\""),
    SVG ("width=\"inf\" height=\"inf\""),
    SVG ("width=\"1e9\" height=\"1e9\""),
    SVG ("width=\"-32\" height=\"-32\""),
    SVG ("width=\"129\" height=\"32\""),
    SVG ("width=\"2in\" height=\"32\""),
    SVG ("viewBox=\"0 0 nan nan\""),
    SVG ("viewBox=\"0 0 1e300 1e300\""),
  };
  static const gchar png[24] =
    {
      '\x89', 'P', 'N', 'G', '\r', '\n', '\x1a', '\n',
      0, 0, 0, 13, 'I', 'H', 'D', 'R',
      0x7f, 0, 0, 0, 0x7f, 0, 0, 0,
    };
  g_autofree gchar *large_png = write_file ("large.png", png, sizeof png);
  gint w = 5, h = 5;
  gsize i;

  assert_size ("largest.svg", SVG ("width=\"128\" height=\"128\""), -1, 128, 128);

  for (i = 0; i < G_N_ELEMENTS (svgs); i++)
    {
      g_autofree gchar *uri = write_file ("odd.svg", svgs[i], -1);

      g_test_expect_message (NULL, G_LOG_LEVEL_WARNING, "*of at most 128 × 128 pixels*");
      g_assert_false (theme_read_image_size (uri, &w, &h));
      g_test_assert_expected_messages ();
    }
  g_test_expect_message (NULL, G_LOG_LEVEL_WARNING, "*of at most 128 × 128 pixels*");
  g_assert_false (theme_read_image_size (large_png, &w, &h));
  g_test_assert_expected_messages ();

  g_assert_cmpint (w, ==, 5);
  g_assert_cmpint (h, ==, 5);
}

/* an image is only loaded if it is SVG or a PNG that is not too large,
 * from a regular file */
static void test_load_image (void)
{
  static const gchar small[24] = "\x89PNG\r\n\x1a\n\0\0\0\rIHDR\0\0\0\x30\0\0\0";
  static const gchar large[24] = "\x89PNG\r\n\x1a\n\0\0\0\rIHDR\0\0\x75\x30\0\0\x75";
  g_autoptr (Theme) theme = theme_new ();
  g_autofree gchar *svg = write_file ("a.svg", SVG ("width=\"32\" height=\"32\""), -1);
  g_autofree gchar *png = NULL;
  g_autofree gchar *png_large = write_file ("c.png", large, sizeof large);
  g_autofree gchar *jpeg = write_file ("d.png", "\xff\xd8\xff\xe0", 4);
  g_autofree gchar *fifo_path = g_build_filename (g_get_tmp_dir (), "e.svg", NULL);
  g_autofree gchar *fifo = g_filename_to_uri (fifo_path, NULL, NULL);
  g_autoptr (GBytes) svg_bytes = NULL;
  g_autoptr (GBytes) png_bytes = NULL;
  gchar png_data[24];
  const gchar *refused[] = { png_large, jpeg, fifo };
  gsize i;

  memcpy (png_data, small, sizeof small);
  png_data[23] = 48;
  png = write_file ("b.png", png_data, sizeof png_data);
  g_assert_cmpint (mkfifo (fifo_path, 0600), ==, 0);

  svg_bytes = theme_load_image (theme, theme_add_image (theme, svg, 255), NULL);
  g_assert_nonnull (svg_bytes);
  g_assert_true (theme_image_is_svg (theme, g_quark_from_string ("a")));
  png_bytes = theme_load_image (theme, theme_add_image (theme, png, 255), NULL);
  g_assert_nonnull (png_bytes);
  g_assert_false (theme_image_is_svg (theme, g_quark_from_string ("b")));

  for (i = 0; i < G_N_ELEMENTS (refused); i++)
    {
      g_autoptr (GError) error = NULL;

      g_assert_null (theme_load_image (theme, theme_add_image (theme, refused[i], 255), &error));
      g_assert_nonnull (error);
    }
  {
    g_autoptr (GError) error = NULL;

    g_assert_null (theme_load_image (theme, g_quark_from_string ("no-such-image"), &error));
    g_assert_error (error, G_IO_ERROR, G_IO_ERROR_NOT_FOUND);
  }
  unlink (fifo_path);
}

/* a theme of the user may use the images of another one, but no files
 * from outside the directory of the themes */
static void test_user_theme_images (void)
{
  static const struct
  {
    const gchar *src;
    gboolean accepted;
  } images[] = {
    { "floor.svg", TRUE },
    { "../other/floor.svg", TRUE },
    { "../../floor.svg", FALSE },
    { "/etc/passwd", FALSE },
    { "..", FALSE },
    { "", FALSE },
  };
  g_autofree gchar *themes = g_build_filename (g_get_user_data_dir (), "sancar", "themes", NULL);
  g_autofree gchar *own = g_build_filename (themes, "own", NULL);
  g_autofree gchar *other = g_build_filename (themes, "other", NULL);
  g_autofree gchar *file = g_build_filename (own, "theme", NULL);
  g_autofree gchar *floor_own = g_build_filename (own, "floor.svg", NULL);
  g_autofree gchar *floor_other = g_build_filename (other, "floor.svg", NULL);
  gsize i;

  g_assert_cmpint (g_mkdir_with_parents (own, 0700), ==, 0);
  g_assert_cmpint (g_mkdir_with_parents (other, 0700), ==, 0);
  g_assert_true (g_file_set_contents (floor_own, SVG ("width=\"20\" height=\"20\""), -1, NULL));
  g_assert_true (g_file_set_contents (floor_other, SVG ("width=\"20\" height=\"20\""), -1, NULL));

  for (i = 0; i < G_N_ELEMENTS (images); i++)
    {
      g_autofree gchar *contents = g_strdup_printf ("<theme name=\"own\"><icon src=\"%s\"/></theme>",
                                                    images[i].src);
      g_autoptr (ThemeManager) user_tm = theme_manager_new ();
      g_autoptr (Theme) theme = NULL;

      g_assert_true (g_file_set_contents (file, contents, -1, NULL));
      if (!images[i].accepted)
        g_test_expect_message (NULL, G_LOG_LEVEL_WARNING,
                               "The theme in * is left out: line 1: the src *");
      theme_manager_init_themes (user_tm);
      g_test_assert_expected_messages ();
      theme = theme_manager_get_theme (user_tm, "own");
      g_assert_true ((theme != NULL) == images[i].accepted);
    }

  unlink (file);
}

/* the walls of a level are decorated: a level may have none, and tiles
 * whose image the theme does not have */
static void test_decorations (void)
{
  g_autoptr (Theme) theme = theme_manager_get_theme (tm, "default");
  g_autoptr (PlayField) pf = playfield_new ();
  g_autoptr (PlayField) without_walls = NULL;
  g_autoptr (PlayField) unknown_floor = NULL;
  g_autoptr (Tile) wall = tile_new (TILE_TYPE_WALL);
  g_autoptr (Tile) floor = tile_new (TILE_TYPE_FLOOR);
  g_autoptr (Tile) unknown = tile_new (TILE_TYPE_FLOOR);
  guint row, col;

  playfield_set_matrix_size (pf, 15, 15);
  without_walls = playfield_generate_environment (pf, theme);
  g_assert_cmpuint (playfield_get_n_rows (without_walls), ==, 15);

  tile_set_base_id (unknown, g_quark_from_string ("no-such-image"));
  g_assert_false (theme_apply_decoration (theme, unknown));
  /* without an image at all */
  g_assert_false (theme_apply_decoration (theme, floor));

  for (row = 0; row < 15; row++)
    for (col = 0; col < 15; col++)
      playfield_set_tile (pf, row, col, row % 14 == 0 || col % 14 == 0 ? wall : unknown);
  unknown_floor = playfield_generate_environment (pf, theme);
  g_assert_cmpuint (playfield_get_n_rows (unknown_floor), ==, 15);
}

int main (int argc, char *argv[])
{
  int result;

  /* the themes of the user are not read */
  g_test_init (&argc, &argv, G_TEST_OPTION_ISOLATE_DIRS, NULL);

  tm = theme_manager_new ();
  theme_manager_init_themes (tm);

  g_test_add_func ("/theme/builtin-themes", test_builtin_themes);
  g_test_add_func ("/theme/images", test_images);
  g_test_add_func ("/theme/tile-layers", test_tile_layers);
  g_test_add_func ("/theme/image-size", test_image_size);
  g_test_add_func ("/theme/odd-image-size", test_odd_image_size);
  g_test_add_func ("/theme/load-image", test_load_image);
  g_test_add_func ("/theme/user-theme-images", test_user_theme_images);
  g_test_add_func ("/theme/decorations", test_decorations);

  result = g_test_run ();
  g_object_unref (tm);

  return result;
}

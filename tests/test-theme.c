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

  result = g_test_run ();
  g_object_unref (tm);

  return result;
}

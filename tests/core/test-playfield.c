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

#include <string.h>

#include "playfield.h"

/* a play field of the size given, with walls where the map has '#' and
 * atoms where it has a letter; '.' is empty */
static PlayField *field_from_map (const gchar * const *map)
{
  PlayField *pf = playfield_new ();
  guint n_rows = g_strv_length ((gchar **) map);
  guint n_cols = strlen (map[0]);
  guint row, col;

  playfield_set_matrix_size (pf, n_rows, n_cols);
  for (row = 0; row < n_rows; row++)
    for (col = 0; col < n_cols; col++)
      {
        g_autoptr (Tile) tile = NULL;

        if (map[row][col] == '#')
          tile = tile_new (TILE_TYPE_WALL);
        else if (g_ascii_isalpha (map[row][col]))
          {
            gchar name[2] = { map[row][col], 0 };

            tile = tile_new (TILE_TYPE_ATOM);
            tile_set_base_id (tile, g_quark_from_string (name));
          }

        if (tile != NULL)
          playfield_set_tile (pf, row, col, tile);
      }

  return pf;
}

static TileType type_at (PlayField *pf, guint row, guint col)
{
  g_autoptr (Tile) tile = playfield_get_tile (pf, row, col);

  return tile != NULL ? tile_get_tile_type (tile) : TILE_TYPE_NONE;
}

static void test_set_get (void)
{
  g_autoptr (PlayField) pf = playfield_new ();
  g_autoptr (Tile) atom = tile_new (TILE_TYPE_ATOM);

  playfield_set_matrix_size (pf, 7, 10);
  g_assert_cmpuint (playfield_get_n_rows (pf), ==, 7);
  g_assert_cmpuint (playfield_get_n_cols (pf), ==, 10);
  g_assert_cmpint (type_at (pf, 3, 4), ==, TILE_TYPE_NONE);

  playfield_set_tile (pf, 3, 4, atom);
  g_assert_cmpint (type_at (pf, 3, 4), ==, TILE_TYPE_ATOM);

  playfield_set_tile (pf, 3, 4, NULL);
  g_assert_cmpint (type_at (pf, 3, 4), ==, TILE_TYPE_NONE);
}

static void test_copy (void)
{
  const gchar *map[] = { "H.", ".#", NULL };
  g_autoptr (PlayField) pf = field_from_map (map);
  g_autoptr (PlayField) copy = playfield_copy (pf);
  g_autoptr (Tile) wall = tile_new (TILE_TYPE_WALL);

  g_assert_cmpint (type_at (copy, 0, 0), ==, TILE_TYPE_ATOM);
  g_assert_cmpint (type_at (copy, 1, 1), ==, TILE_TYPE_WALL);

  /* the copy does not change with the original */
  playfield_set_tile (pf, 0, 1, wall);
  g_assert_cmpint (type_at (copy, 0, 1), ==, TILE_TYPE_NONE);
}

static void test_swap (void)
{
  const gchar *map[] = { "H..", "...", "...", "...", NULL };
  g_autoptr (PlayField) pf = field_from_map (map);

  playfield_swap_tiles (pf, 0, 0, 0, 2);
  g_assert_cmpint (type_at (pf, 0, 0), ==, TILE_TYPE_NONE);
  g_assert_cmpint (type_at (pf, 0, 2), ==, TILE_TYPE_ATOM);

  /* a field with more rows than columns: the last rows can be reached */
  playfield_swap_tiles (pf, 0, 2, 3, 2);
  g_assert_cmpint (type_at (pf, 0, 2), ==, TILE_TYPE_NONE);
  g_assert_cmpint (type_at (pf, 3, 2), ==, TILE_TYPE_ATOM);
}

static void test_slide (void)
{
  const gchar *map[] = {
    "#######",
    "#.....#",
    "#.H..O#",
    "#.....#",
    "#..#..#",
    "#######",
    NULL
  };
  g_autoptr (PlayField) pf = field_from_map (map);
  guint row, col;

  /* to the right, the atom stops before the other atom */
  g_assert_true (playfield_find_slide (pf, 2, 2, 0, 1, &row, &col));
  g_assert_cmpuint (row, ==, 2);
  g_assert_cmpuint (col, ==, 4);

  /* to the left and up, before the walls */
  g_assert_true (playfield_find_slide (pf, 2, 2, 0, -1, &row, &col));
  g_assert_cmpuint (col, ==, 1);
  g_assert_true (playfield_find_slide (pf, 2, 2, -1, 0, &row, &col));
  g_assert_cmpuint (row, ==, 1);
  g_assert_cmpuint (col, ==, 2);

  /* down, to the bottom wall */
  g_assert_true (playfield_find_slide (pf, 2, 2, 1, 0, &row, &col));
  g_assert_cmpuint (row, ==, 4);

  /* an atom next to a wall cannot move into it */
  g_assert_false (playfield_find_slide (pf, 2, 5, 0, 1, &row, &col));
  g_assert_cmpuint (row, ==, 2);
  g_assert_cmpuint (col, ==, 5);
}

static void test_slide_edge (void)
{
  /* without walls, the edge of the field stops the atom */
  const gchar *map[] = { "H..", NULL };
  g_autoptr (PlayField) pf = field_from_map (map);
  guint row, col;

  g_assert_false (playfield_find_slide (pf, 0, 0, 0, -1, &row, &col));
  g_assert_false (playfield_find_slide (pf, 0, 0, -1, 0, &row, &col));
  g_assert_true (playfield_find_slide (pf, 0, 0, 0, 1, &row, &col));
  g_assert_cmpuint (col, ==, 2);
}

static void test_can_move (void)
{
  const gchar *map[] = { "H.#", "O..", NULL };
  g_autoptr (PlayField) pf = field_from_map (map);

  g_assert_true (playfield_can_move (pf, 0, 0, 0, 1));
  /* not onto a wall or an atom */
  g_assert_false (playfield_can_move (pf, 0, 0, 0, 2));
  g_assert_false (playfield_can_move (pf, 0, 0, 1, 0));
  /* only atoms move */
  g_assert_false (playfield_can_move (pf, 0, 1, 1, 1));
  g_assert_false (playfield_can_move (pf, 0, 2, 1, 2));
  /* not outside the field */
  g_assert_false (playfield_can_move (pf, 0, 0, 0, 3));
  g_assert_false (playfield_can_move (pf, 5, 0, 0, 1));
}

static void test_add_walls (void)
{
  const gchar *env_map[] = { "###", "#.#", "###", NULL };
  const gchar *sce_map[] = { "...", ".H.", "...", NULL };
  g_autoptr (PlayField) env = field_from_map (env_map);
  g_autoptr (PlayField) sce = field_from_map (sce_map);
  guint row, col;

  g_assert_true (playfield_find_slide (sce, 1, 1, 0, 1, &row, &col));

  playfield_add_walls (sce, env);
  g_assert_cmpint (type_at (sce, 0, 0), ==, TILE_TYPE_WALL);
  g_assert_cmpint (type_at (sce, 1, 1), ==, TILE_TYPE_ATOM);
  g_assert_false (playfield_find_slide (sce, 1, 1, 0, 1, &row, &col));
}

/* a play field given another size keeps the tiles it still has room for
 * at their place */
static void test_resize (void)
{
  const gchar *map[] = { "H.O", ".#.", "N.C", NULL };
  g_autoptr (PlayField) pf = field_from_map (map);
  g_autoptr (Tile) left_out = playfield_get_tile (pf, 2, 2);

  playfield_set_matrix_size (pf, 2, 5);
  g_assert_cmpuint (playfield_get_n_rows (pf), ==, 2);
  g_assert_cmpuint (playfield_get_n_cols (pf), ==, 5);
  g_assert_cmpint (type_at (pf, 0, 0), ==, TILE_TYPE_ATOM);
  g_assert_cmpint (type_at (pf, 0, 2), ==, TILE_TYPE_ATOM);
  g_assert_cmpint (type_at (pf, 1, 1), ==, TILE_TYPE_WALL);
  g_assert_cmpint (type_at (pf, 1, 0), ==, TILE_TYPE_NONE);
  g_assert_cmpint (type_at (pf, 1, 4), ==, TILE_TYPE_NONE);
  /* only the test has the tile that was left out */
  g_assert_cmpuint (G_OBJECT (left_out)->ref_count, ==, 1);

  playfield_set_matrix_size (pf, 1, 1);
  g_assert_cmpint (type_at (pf, 0, 0), ==, TILE_TYPE_ATOM);
}

int main (int argc, char *argv[])
{
  g_test_init (&argc, &argv, NULL);

  g_test_add_func ("/playfield/set-get", test_set_get);
  g_test_add_func ("/playfield/copy", test_copy);
  g_test_add_func ("/playfield/resize", test_resize);
  g_test_add_func ("/playfield/swap", test_swap);
  g_test_add_func ("/playfield/slide", test_slide);
  g_test_add_func ("/playfield/slide-edge", test_slide_edge);
  g_test_add_func ("/playfield/can-move", test_can_move);
  g_test_add_func ("/playfield/add-walls", test_add_walls);

  return g_test_run ();
}

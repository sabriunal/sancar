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

#include "goal.h"
#include "level-manager.h"
#include "playfield.h"

#define N_LEVELS 19

static LevelManager *lm;

/* the atoms of the play field, as a list of their tiles */
static GPtrArray *get_atoms (PlayField *pf)
{
  GPtrArray *atoms = g_ptr_array_new_with_free_func (g_object_unref);
  guint row, col;

  for (row = 0; row < playfield_get_n_rows (pf); row++)
    for (col = 0; col < playfield_get_n_cols (pf); col++)
      {
        Tile *tile = playfield_get_tile (pf, row, col);

        if (tile != NULL && tile_get_tile_type (tile) == TILE_TYPE_ATOM)
          g_ptr_array_add (atoms, tile);
        else if (tile != NULL)
          g_object_unref (tile);
      }

  return atoms;
}

/* the scenario with the walls of the environment, as the board plays it */
static PlayField *get_playing_field (Level *level)
{
  g_autoptr (PlayField) env = level_get_environment (level);
  g_autoptr (PlayField) sce = level_get_scenario (level);
  PlayField *pf = playfield_copy (sce);

  playfield_add_walls (pf, env);

  return pf;
}

static void test_sequence (void)
{
  guint i;

  g_assert_cmpuint (level_manager_get_n_levels (lm), ==, N_LEVELS);

  for (i = 0; i < N_LEVELS; i++)
    {
      g_autoptr (Level) level = level_manager_get_level (lm, i);

      g_assert_nonnull (level);
      g_assert_cmpint (level_manager_get_level_index (lm, level), ==, i);
      g_assert_true (level_manager_is_last_level (lm, level) == (i == N_LEVELS - 1));
    }
}

/* every level has a name, a formula, and as many atoms of each kind on
 * the board as in its molecule */
static void test_contents (gconstpointer data)
{
  g_autoptr (Level) level = level_manager_get_level (lm, GPOINTER_TO_UINT (data));
  g_autoptr (PlayField) sce = level_get_scenario (level);
  g_autoptr (PlayField) goal = level_get_goal (level);
  g_autoptr (PlayField) env = level_get_environment (level);
  g_autoptr (GPtrArray) atoms = get_atoms (sce);
  g_autoptr (GPtrArray) goal_atoms = get_atoms (goal);
  guint i, j;

  g_assert_nonnull (level_get_name (level));
  g_assert_cmpstr (level_get_name (level), !=, "");
  g_assert_nonnull (level_get_formula (level));
  g_assert_cmpstr (level_get_formula (level), !=, "");
  g_assert_cmpuint (playfield_get_n_rows (sce), ==, playfield_get_n_rows (env));
  g_assert_cmpuint (playfield_get_n_cols (sce), ==, playfield_get_n_cols (env));

  g_assert_cmpuint (atoms->len, >, 1);
  g_assert_cmpuint (atoms->len, ==, goal_atoms->len);

  /* each atom of the molecule takes one atom of the board */
  for (i = 0; i < goal_atoms->len; i++)
    {
      gboolean found = FALSE;

      for (j = 0; j < atoms->len && !found; j++)
        if (tile_is_equal (g_ptr_array_index (goal_atoms, i), g_ptr_array_index (atoms, j)))
          {
            g_ptr_array_remove_index (atoms, j);
            found = TRUE;
          }

      g_assert_true (found);
    }
}

/* the molecule is recognized when its atoms are in place, and only then */
static void test_goal (gconstpointer data)
{
  g_autoptr (Level) level = level_manager_get_level (lm, GPOINTER_TO_UINT (data));
  g_autoptr (PlayField) goal_pf = level_get_goal (level);
  g_autoptr (PlayField) env = level_get_environment (level);
  g_autoptr (Goal) goal = goal_new (goal_pf);
  g_autoptr (PlayField) pf = playfield_new ();
  guint goal_rows = playfield_get_n_rows (goal_pf);
  guint goal_cols = playfield_get_n_cols (goal_pf);
  guint row, col, anchor_row = 0, anchor_col = 0;

  g_assert_cmpuint (goal_rows, <=, playfield_get_n_rows (env));
  g_assert_cmpuint (goal_cols, <=, playfield_get_n_cols (env));

  /* the molecule built at the top left of a field of the level's size */
  playfield_set_matrix_size (pf, playfield_get_n_rows (env), playfield_get_n_cols (env));
  for (row = 0; row < goal_rows; row++)
    for (col = 0; col < goal_cols; col++)
      {
        g_autoptr (Tile) tile = playfield_get_tile (goal_pf, row, col);

        if (tile != NULL && tile_get_tile_type (tile) == TILE_TYPE_ATOM)
          {
            playfield_set_tile (pf, row, col, tile);
            anchor_row = row;
            anchor_col = col;
          }
      }

  g_assert_true (goal_reached (goal, pf, anchor_row, anchor_col));

  /* one atom out of place breaks the molecule */
  playfield_swap_tiles (pf, anchor_row, anchor_col,
                        playfield_get_n_rows (pf) - 1, playfield_get_n_cols (pf) - 1);
  if (anchor_row != playfield_get_n_rows (pf) - 1 || anchor_col != playfield_get_n_cols (pf) - 1)
    g_assert_false (goal_reached (goal, pf, playfield_get_n_rows (pf) - 1,
                                  playfield_get_n_cols (pf) - 1));
}

/* moves made on a level and saved as the game saves them can be made
 * again on the level started anew, and give the same board */
static void test_replay (gconstpointer data)
{
  static const gint steps[4][2] = { { 0, 1 }, { 1, 0 }, { 0, -1 }, { -1, 0 } };
  g_autoptr (Level) level = level_manager_get_level (lm, GPOINTER_TO_UINT (data));
  g_autoptr (PlayField) played = get_playing_field (level);
  g_autoptr (PlayField) replayed = get_playing_field (level);
  g_autoptr (GVariant) saved = NULL;
  GVariantBuilder builder;
  GVariantIter iter;
  guint n_moves = 0, row, col, i;
  guint src_row, src_col, dest_row, dest_col;

  /* push every atom once in turn, in each direction it can go */
  g_variant_builder_init (&builder, G_VARIANT_TYPE ("a(uuuu)"));
  for (i = 0; i < 4; i++)
    for (row = 0; row < playfield_get_n_rows (played); row++)
      for (col = 0; col < playfield_get_n_cols (played); col++)
        {
          g_autoptr (Tile) tile = playfield_get_tile (played, row, col);

          if (tile == NULL || tile_get_tile_type (tile) != TILE_TYPE_ATOM)
            continue;
          if (!playfield_find_slide (played, row, col, steps[i][0], steps[i][1],
                                     &dest_row, &dest_col))
            continue;

          g_assert_true (playfield_can_move (played, row, col, dest_row, dest_col));
          playfield_swap_tiles (played, row, col, dest_row, dest_col);
          g_variant_builder_add (&builder, "(uuuu)", row, col, dest_row, dest_col);
          n_moves++;
        }
  saved = g_variant_ref_sink (g_variant_builder_end (&builder));
  g_assert_cmpuint (n_moves, >, 0);

  g_variant_iter_init (&iter, saved);
  while (g_variant_iter_next (&iter, "(uuuu)", &src_row, &src_col, &dest_row, &dest_col))
    {
      g_assert_true (playfield_can_move (replayed, src_row, src_col, dest_row, dest_col));
      playfield_swap_tiles (replayed, src_row, src_col, dest_row, dest_col);
    }

  for (row = 0; row < playfield_get_n_rows (played); row++)
    for (col = 0; col < playfield_get_n_cols (played); col++)
      {
        g_autoptr (Tile) a = playfield_get_tile (played, row, col);
        g_autoptr (Tile) b = playfield_get_tile (replayed, row, col);

        g_assert_true ((a == NULL) == (b == NULL));
        if (a != NULL)
          g_assert_true (tile_is_equal (a, b));
      }
}

int main (int argc, char *argv[])
{
  guint i;
  int result;

  /* the levels of the user are not read */
  g_test_init (&argc, &argv, G_TEST_OPTION_ISOLATE_DIRS, NULL);

  lm = level_manager_new ();
  level_manager_init_levels (lm);

  g_test_add_func ("/levels/sequence", test_sequence);
  for (i = 0; i < N_LEVELS; i++)
    {
      g_autofree gchar *contents = g_strdup_printf ("/levels/%02u/contents", i + 1);
      g_autofree gchar *goal = g_strdup_printf ("/levels/%02u/goal", i + 1);
      g_autofree gchar *replay = g_strdup_printf ("/levels/%02u/replay", i + 1);

      g_test_add_data_func (contents, GUINT_TO_POINTER (i), test_contents);
      g_test_add_data_func (goal, GUINT_TO_POINTER (i), test_goal);
      g_test_add_data_func (replay, GUINT_TO_POINTER (i), test_replay);
    }

  result = g_test_run ();
  g_object_unref (lm);

  return result;
}

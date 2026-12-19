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
#include <sys/stat.h>
#include <unistd.h>

#include <gio/gio.h>

#include "goal.h"
#include "level-manager.h"
#include "level-private.h"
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

/* a small level, which the tests below break in one place each */
static const gchar valid_level[] =
  "<level _name=\"Test\" formula=\"H\">"
  "<environment n_rows=\"2\" n_columns=\"3\">"
  "<position row=\"0\" col=\"0\"><tile type=\"TILE_TYPE_WALL\" base=\"wall\"/></position>"
  "</environment>"
  "<scenario n_rows=\"2\" n_columns=\"3\">"
  "<position row=\"1\" col=\"2\"><tile type=\"TILE_TYPE_ATOM\" base=\"atom-h\">"
  "<underlay>bond-left</underlay></tile></position>"
  "</scenario>"
  "<goal n_rows=\"1\" n_columns=\"1\">"
  "<position row=\"0\" col=\"0\"><tile type=\"TILE_TYPE_ATOM\" base=\"atom-h\"/></position>"
  "</goal>"
  "</level>";

static void test_parse_valid (void)
{
  g_autoptr (GError) error = NULL;
  g_autoptr (Level) level = level_new_from_data (valid_level, strlen (valid_level), &error);
  g_autoptr (PlayField) sce = NULL;
  g_autoptr (Tile) atom = NULL;
  GSList *underlays;

  g_assert_no_error (error);
  g_assert_nonnull (level);
  g_assert_cmpstr (level_get_name (level), ==, "Test");

  sce = level_get_scenario (level);
  atom = playfield_get_tile (sce, 1, 2);
  g_assert_cmpint (tile_get_tile_type (atom), ==, TILE_TYPE_ATOM);
  g_assert_cmpuint (tile_get_base_id (atom), ==, g_quark_from_string ("atom-h"));
  underlays = tile_get_sub_ids (atom, TILE_SUB_UNDERLAY);
  g_assert_cmpuint (g_slist_length (underlays), ==, 1);
  g_assert_cmpuint (GPOINTER_TO_UINT (underlays->data), ==, g_quark_from_string ("bond-left"));
}

typedef struct
{
  const gchar *name;
  const gchar *find;            /* the first of it in the valid level */
  const gchar *replace;         /* is replaced by this */
} Breakage;

static const Breakage breakages[] = {
  { "no-row", "row=\"1\" ", "" },
  { "row-outside", "row=\"1\" col=\"2\"", "row=\"2\" col=\"2\"" },
  { "col-outside", "row=\"1\" col=\"2\"", "row=\"1\" col=\"3\"" },
  { "rows-not-number", "n_rows=\"2\"", "n_rows=\"two\"" },
  { "rows-negative", "n_rows=\"2\"", "n_rows=\"-2\"" },
  { "rows-zero", "n_rows=\"2\"", "n_rows=\"0\"" },
  { "rows-huge", "n_rows=\"2\"", "n_rows=\"4294967297\"" },
  { "no-type", "type=\"TILE_TYPE_WALL\" ", "" },
  { "short-type", "TILE_TYPE_WALL", "WALL" },
  { "unknown-type", "TILE_TYPE_WALL", "TILE_TYPE_SHADOW" },
  { "no-name", "_name=\"Test\" ", "" },
  { "no-goal", "<goal n_rows=\"1\" n_columns=\"1\">"
               "<position row=\"0\" col=\"0\"><tile type=\"TILE_TYPE_ATOM\" base=\"atom-h\"/></position>"
               "</goal>", "" },
  { "goal-without-atoms", "<position row=\"0\" col=\"0\"><tile type=\"TILE_TYPE_ATOM\" base=\"atom-h\"/></position>"
                          "</goal>", "</goal>" },
  { "larger-than-floor", "n_rows=\"2\"", "n_rows=\"16\"" },
  { "two-environments", "</environment>", "</environment><environment n_rows=\"2\" n_columns=\"3\"/>" },
  { "scenario-larger", "<scenario n_rows=\"2\"", "<scenario n_rows=\"3\"" },
  { "tile-outside-position", "<position row=\"0\" col=\"0\"><tile type=\"TILE_TYPE_WALL\" base=\"wall\"/></position>",
                             "<tile type=\"TILE_TYPE_WALL\" base=\"wall\"/>" },
  { "position-outside-field", "<environment", "<position row=\"0\" col=\"0\"/><environment" },
  { "not-closed", "</level>", "" },
  { "cut-in-underlay", "-left</underlay></tile></position></scenario>", "" },
};

/* a broken level is not read, and nothing of it is lost */
static void test_parse_broken (gconstpointer data)
{
  const Breakage *breakage = data;
  g_autoptr (GString) contents = g_string_new (valid_level);
  g_autoptr (GError) error = NULL;
  g_autoptr (Level) level = NULL;
  const gchar *found = strstr (contents->str, breakage->find);
  gsize at;

  g_assert_nonnull (found);
  at = found - contents->str;
  g_string_replace (contents, breakage->find, breakage->replace, 1);
  /* the file ends there */
  if (g_str_equal (breakage->name, "cut-in-underlay"))
    g_string_truncate (contents, at);

  level = level_new_from_data (contents->str, contents->len, &error);
  g_assert_null (level);
  g_assert_error (error, G_MARKUP_ERROR, error->code);
  g_test_message ("%s", error->message);
}

/* The formula is shown as markup: only its subscripts and superscripts are
 * kept as such, so that a level cannot have an image loaded, or put a link
 * in the window. */
static void test_formula (void)
{
  static const struct
  {
    const gchar *formula;       /* NULL for none */
    const gchar *shown;
  } formulas[] = {
    { "H<sub>2</sub>O", "H<sub>2</sub>O" },
    { "SO<sub>4</sub><sup>2-</sup>", "SO<sub>4</sub><sup>2-</sup>" },
    { "A &amp; B", "A &amp; B" },
    { NULL, "" },
    { "H<img src=\"http://example.com/a.png\"/>", "H&lt;img src=&quot;http://example.com/a.png&quot;/&gt;" },
    { "H<img src=\"http://example.com/a.png\">", "H&lt;img src=&quot;http://example.com/a.png&quot;&gt;" },
    { "<a href=\"file:///\">H</a>", "&lt;a href=&quot;file:///&quot;&gt;H&lt;/a&gt;" },
    { "<sub style=\"x\">2</sub>", "&lt;sub style=&quot;x&quot;&gt;2&lt;/sub&gt;" },
    { "</formula><b>2</b><formula>", "&lt;/formula&gt;&lt;b&gt;2&lt;/b&gt;&lt;formula&gt;" },
    { "H<sub>2", "H&lt;sub&gt;2" },
    { "A & B", "A &amp; B" },
  };
  gsize i;

  for (i = 0; i < G_N_ELEMENTS (formulas); i++)
    {
      g_autoptr (GString) contents = g_string_new (valid_level);
      g_autoptr (GError) error = NULL;
      g_autoptr (Level) level = NULL;
      g_autofree gchar *attribute = NULL;

      attribute = formulas[i].formula != NULL
        ? g_markup_printf_escaped ("formula=\"%s\"", formulas[i].formula) : g_strdup ("");
      g_assert_cmpuint (g_string_replace (contents, "formula=\"H\"", attribute, 1), ==, 1);
      level = level_new_from_data (contents->str, contents->len, &error);
      g_assert_no_error (error);
      g_assert_cmpstr (level_get_formula (level), ==, formulas[i].shown);
    }
}

/* what is not a file that can be read whole does not hold the game: a FIFO
 * nothing is written to, a device that never ends, and a huge file */
static void test_odd_user_files (void)
{
  g_autofree gchar *dir = g_build_filename (g_get_user_data_dir (), "sancar", "level", NULL);
  g_autofree gchar *fifo = g_build_filename (dir, "fifo.xml", NULL);
  g_autofree gchar *device = g_build_filename (dir, "device.xml", NULL);
  g_autofree gchar *huge = g_build_filename (dir, "huge.xml", NULL);
  g_autofree gchar *contents = g_strnfill (2 * 1024 * 1024, ' ');
  g_autoptr (LevelManager) user_lm = level_manager_new ();
  g_autoptr (Level) level = NULL;
  gint i;

  g_assert_cmpint (g_mkdir_with_parents (dir, 0700), ==, 0);
  g_assert_cmpint (mkfifo (fifo, 0600), ==, 0);
  g_assert_cmpint (symlink ("/dev/zero", device), ==, 0);
  g_assert_true (g_file_set_contents (huge, contents, -1, NULL));

  /* in the order of the directory, which may be any */
  for (i = 0; i < 3; i++)
    g_test_expect_message (NULL, G_LOG_LEVEL_WARNING, "Couldn’t read the level *: it is *");
  level_manager_init_levels (user_lm);
  g_test_assert_expected_messages ();

  level = level_manager_get_level (user_lm, 0);
  g_assert_nonnull (level);

  unlink (fifo);
  unlink (device);
  unlink (huge);
}

/* a broken level of the user is left out, and the level of Sancar with its
 * name is played */
static void test_broken_user_level (void)
{
  g_autoptr (GBytes) water = g_resources_lookup_data ("/io/github/sabriunal/Sancar/level/water.atomix.xml",
                                                      G_RESOURCE_LOOKUP_FLAGS_NONE, NULL);
  g_autoptr (GString) broken = g_string_new_len (g_bytes_get_data (water, NULL), g_bytes_get_size (water));
  g_autofree gchar *dir = g_build_filename (g_get_user_data_dir (), "sancar", "level", NULL);
  g_autofree gchar *path = g_build_filename (dir, "water.atomix.xml", NULL);
  g_autoptr (LevelManager) user_lm = level_manager_new ();
  g_autoptr (Level) level = NULL;
  g_autoptr (PlayField) env = NULL;

  g_assert_cmpuint (g_string_replace (broken, "row=\"1\" ", "", 1), ==, 1);
  g_assert_cmpint (g_mkdir_with_parents (dir, 0700), ==, 0);
  g_assert_true (g_file_set_contents (path, broken->str, broken->len, NULL));

  g_test_expect_message (NULL, G_LOG_LEVEL_WARNING, "The level * is left out: line *: <position> has no row");
  level_manager_init_levels (user_lm);
  g_test_assert_expected_messages ();

  level = level_manager_get_level (user_lm, 0);
  g_assert_nonnull (level);
  g_assert_cmpstr (level_get_name (level), ==, "Water");
  env = level_get_environment (level);
  g_assert_cmpuint (playfield_get_n_rows (env), >, 0);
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
  g_test_add_func ("/levels/parse/valid", test_parse_valid);
  for (i = 0; i < G_N_ELEMENTS (breakages); i++)
    {
      g_autofree gchar *path = g_strdup_printf ("/levels/parse/%s", breakages[i].name);

      g_test_add_data_func (path, &breakages[i], test_parse_broken);
    }
  g_test_add_func ("/levels/formula", test_formula);
  g_test_add_func ("/levels/odd-user-files", test_odd_user_files);
  g_test_add_func ("/levels/broken-user-level", test_broken_user_level);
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

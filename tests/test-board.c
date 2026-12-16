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

#include "config.h"

#include "board-gtk.h"
#include "board-private.h"
#include "level-manager.h"
#include "theme-manager.h"

/* the board is shown in a window, on a display of its own (see
 * broadway-run.sh), and played with the keys */

static LevelManager *lm;
static ThemeManager *tm;

typedef struct
{
  GtkWidget *window;
  GtkOverlay *overlay;
  GtkFixed *canvas;
  AtomixBoard *board;
  Level *level;
  PlayField *env;
  PlayField *sce;
  Goal *goal;
  guint n_moves_changed;
  guint n_built;
  guint n_finished;
} Fixture;

static void on_moves_changed (AtomixBoard *board, Fixture *f)
{
  f->n_moves_changed++;
}

static void on_molecule_built (AtomixBoard *board, Fixture *f)
{
  f->n_built++;
}

static void on_level_finished (AtomixBoard *board, Fixture *f)
{
  f->n_finished++;
}

static gboolean on_timeout (gpointer data)
{
  *(gboolean *) data = TRUE;
  return G_SOURCE_REMOVE;
}

/* lets the main loop run until the board is not busy any more, and the
 * condition, if any, holds */
static void wait_for (Fixture *f, guint *counter, guint value)
{
  gboolean timed_out = FALSE;
  guint id = g_timeout_add_seconds (10, on_timeout, &timed_out);

  while (!timed_out && (atomix_board_is_busy (f->board) ||
                        (counter != NULL && *counter < value)))
    g_main_context_iteration (NULL, TRUE);

  g_assert_false (timed_out);
  g_source_remove (id);
}

static void start_level (Fixture *f, PlayField *sce)
{
  atomix_board_show_logo (f->board, FALSE);
  atomix_board_init_level (f->board, f->env, sce, f->goal);
  atomix_board_set_playable (f->board, TRUE);
  wait_for (f, NULL, 0);
}

static void fixture_set_up (Fixture *f, gconstpointer data)
{
  g_autoptr (PlayField) goal_pf = NULL;
  g_autoptr (Theme) theme = NULL;
  GtkWidget *overlay = gtk_overlay_new ();

  /* as in the window: the logo is shown on an overlay over the canvas */
  f->window = gtk_window_new ();
  f->canvas = GTK_FIXED (gtk_fixed_new ());
  gtk_overlay_set_child (GTK_OVERLAY (overlay), GTK_WIDGET (f->canvas));
  gtk_window_set_child (GTK_WINDOW (f->window), overlay);
  f->overlay = GTK_OVERLAY (overlay);
  gtk_window_set_default_size (GTK_WINDOW (f->window), 800, 800);
  gtk_window_present (GTK_WINDOW (f->window));

  theme = theme_manager_get_theme (tm, "default");
  f->board = atomix_board_new (theme, f->canvas, GTK_OVERLAY (overlay));
  g_signal_connect (f->board, "moves-changed", G_CALLBACK (on_moves_changed), f);
  g_signal_connect (f->board, "molecule-built", G_CALLBACK (on_molecule_built), f);
  g_signal_connect (f->board, "level-finished", G_CALLBACK (on_level_finished), f);

  /* the first level, Water */
  f->level = level_manager_get_level (lm, 0);
  f->env = level_get_environment (f->level);
  f->sce = level_get_scenario (f->level);
  goal_pf = level_get_goal (f->level);
  f->goal = goal_new (goal_pf);
}

static void fixture_tear_down (Fixture *f, gconstpointer data)
{
  /* a test may have let the board go already */
  if (f->board != NULL)
    atomix_board_clear (f->board);
  g_clear_object (&f->board);
  g_clear_object (&f->goal);
  g_clear_object (&f->sce);
  g_clear_object (&f->env);
  g_clear_object (&f->level);
  gtk_window_destroy (GTK_WINDOW (f->window));
}

static TileType type_at (PlayField *pf, guint row, guint col)
{
  g_autoptr (Tile) tile = playfield_get_tile (pf, row, col);

  return tile != NULL ? tile_get_tile_type (tile) : TILE_TYPE_NONE;
}

static guint count_atoms (PlayField *pf)
{
  guint row, col, n = 0;

  for (row = 0; row < playfield_get_n_rows (pf); row++)
    for (col = 0; col < playfield_get_n_cols (pf); col++)
      if (type_at (pf, row, col) == TILE_TYPE_ATOM)
        n++;

  return n;
}

static gboolean same_atoms (PlayField *a, PlayField *b)
{
  guint row, col;

  for (row = 0; row < playfield_get_n_rows (a); row++)
    for (col = 0; col < playfield_get_n_cols (a); col++)
      if ((type_at (a, row, col) == TILE_TYPE_ATOM) != (type_at (b, row, col) == TILE_TYPE_ATOM))
        return FALSE;

  return TRUE;
}

static const struct
{
  guint keyval;
  gint row_step;
  gint col_step;
} directions[] = {
  { GDK_KEY_Right, 0, 1 },
  { GDK_KEY_Down, 1, 0 },
  { GDK_KEY_Left, 0, -1 },
  { GDK_KEY_Up, -1, 0 },
};

/* chooses the atom under the cursor with the keyboard, and pushes it in
 * the first direction it can go; returns where it went */
static void push_atom (Fixture *f, guint *src_row, guint *src_col,
                       guint *dest_row, guint *dest_col)
{
  guint i, moves = f->n_moves_changed;

  *src_row = f->board->selector.row;
  *src_col = f->board->selector.col;
  g_assert_cmpint (type_at (f->board->sce, *src_row, *src_col), ==, TILE_TYPE_ATOM);

  g_assert_true (atomix_board_handle_key (f->board, GDK_KEY_Return));
  g_assert_true (f->board->selector.selected);

  for (i = 0; i < G_N_ELEMENTS (directions); i++)
    if (playfield_find_slide (f->board->sce, *src_row, *src_col,
                              directions[i].row_step, directions[i].col_step,
                              dest_row, dest_col))
      break;
  g_assert_cmpuint (i, <, G_N_ELEMENTS (directions));

  g_assert_true (atomix_board_handle_key (f->board, directions[i].keyval));
  wait_for (f, NULL, 0);
  g_assert_cmpuint (f->n_moves_changed, >, moves);
}

static void test_init (Fixture *f, gconstpointer data)
{
  start_level (f, f->sce);

  /* an atom widget for each atom, and the walls stop the atoms */
  g_assert_cmpuint (g_slist_length (f->board->moveables), ==, count_atoms (f->sce));
  g_assert_cmpuint (count_atoms (f->board->sce), ==, count_atoms (f->sce));
  g_assert_cmpint (type_at (f->board->sce, 1, 1), ==, TILE_TYPE_WALL);
  g_assert_false (atomix_board_can_undo (f->board));
  g_assert_false (atomix_board_can_redo (f->board));
}

static void test_keyboard_move (Fixture *f, gconstpointer data)
{
  guint src_row, src_col, dest_row, dest_col;

  start_level (f, f->sce);

  /* Tab goes to an atom */
  g_assert_true (atomix_board_handle_key (f->board, GDK_KEY_Tab));
  push_atom (f, &src_row, &src_col, &dest_row, &dest_col);

  g_assert_cmpint (type_at (f->board->sce, src_row, src_col), ==, TILE_TYPE_NONE);
  g_assert_cmpint (type_at (f->board->sce, dest_row, dest_col), ==, TILE_TYPE_ATOM);
  g_assert_true (atomix_board_can_undo (f->board));

  /* undone, the atom is back; made again, it is at the end again */
  g_assert_true (atomix_board_undo_move (f->board));
  wait_for (f, NULL, 0);
  g_assert_cmpint (type_at (f->board->sce, src_row, src_col), ==, TILE_TYPE_ATOM);
  g_assert_cmpint (type_at (f->board->sce, dest_row, dest_col), ==, TILE_TYPE_NONE);
  g_assert_false (atomix_board_can_undo (f->board));
  g_assert_true (atomix_board_can_redo (f->board));

  g_assert_true (atomix_board_redo_move (f->board));
  wait_for (f, NULL, 0);
  g_assert_cmpint (type_at (f->board->sce, dest_row, dest_col), ==, TILE_TYPE_ATOM);
  g_assert_false (atomix_board_can_redo (f->board));
}

static void test_escape_releases (Fixture *f, gconstpointer data)
{
  start_level (f, f->sce);

  g_assert_true (atomix_board_handle_key (f->board, GDK_KEY_Tab));
  g_assert_true (atomix_board_handle_key (f->board, GDK_KEY_Return));
  g_assert_true (f->board->selector.selected);
  g_assert_true (atomix_board_handle_key (f->board, GDK_KEY_Escape));
  g_assert_false (f->board->selector.selected);

  /* without a chosen atom, Escape is the window's */
  g_assert_false (atomix_board_handle_key (f->board, GDK_KEY_Escape));
  /* and so are the keys that are not the game's */
  g_assert_false (atomix_board_handle_key (f->board, GDK_KEY_a));
}

/* the moves saved are made again on the level started anew */
static void test_save_restore (Fixture *f, gconstpointer data)
{
  g_autoptr (GVariant) moves = NULL;
  g_autoptr (PlayField) played = NULL;
  guint i, src_row, src_col, dest_row, dest_col;

  start_level (f, f->sce);
  for (i = 0; i < 3; i++)
    {
      g_assert_true (atomix_board_handle_key (f->board, GDK_KEY_Tab));
      if (f->board->selector.selected)
        g_assert_true (atomix_board_handle_key (f->board, GDK_KEY_Escape));
      push_atom (f, &src_row, &src_col, &dest_row, &dest_col);
      g_assert_true (atomix_board_handle_key (f->board, GDK_KEY_Escape));
    }

  moves = g_variant_ref_sink (atomix_board_save_moves (f->board));
  g_assert_cmpuint (g_variant_n_children (moves), ==, 3);
  played = playfield_copy (f->board->sce);

  start_level (f, f->sce);
  g_assert_false (atomix_board_can_undo (f->board));
  g_assert_true (atomix_board_restore_moves (f->board, moves));
  g_assert_true (same_atoms (played, f->board->sce));
  g_assert_true (atomix_board_can_undo (f->board));
}

static void test_restore_impossible (Fixture *f, gconstpointer data)
{
  g_autoptr (GVariant) moves = NULL;

  start_level (f, f->sce);

  /* a move from a tile without an atom cannot be made */
  moves = g_variant_ref_sink (g_variant_new_parsed ("[(uint32 0, uint32 0, uint32 0, uint32 1)]"));
  g_assert_false (atomix_board_restore_moves (f->board, moves));
  g_assert_true (same_atoms (f->sce, f->board->sce));
  g_assert_false (atomix_board_can_undo (f->board));
}

/* the cells inside the walls, reached from the first atom */
static gboolean *find_inside (Fixture *f)
{
  guint n_rows = playfield_get_n_rows (f->env), n_cols = playfield_get_n_cols (f->env);
  gboolean *inside = g_new0 (gboolean, n_rows * n_cols);
  GQueue queue = G_QUEUE_INIT;
  guint row, col, i;

  for (row = 0; row < n_rows && g_queue_is_empty (&queue); row++)
    for (col = 0; col < n_cols && g_queue_is_empty (&queue); col++)
      if (type_at (f->sce, row, col) == TILE_TYPE_ATOM)
        g_queue_push_tail (&queue, GUINT_TO_POINTER (row * n_cols + col));

  while (!g_queue_is_empty (&queue))
    {
      guint cell = GPOINTER_TO_UINT (g_queue_pop_head (&queue));

      if (inside[cell])
        continue;
      inside[cell] = TRUE;

      for (i = 0; i < G_N_ELEMENTS (directions); i++)
        {
          gint r = cell / n_cols + directions[i].row_step;
          gint c = cell % n_cols + directions[i].col_step;

          if (r >= 0 && c >= 0 && (guint) r < n_rows && (guint) c < n_cols &&
              type_at (f->env, r, c) != TILE_TYPE_WALL && !inside[r * n_cols + c])
            g_queue_push_tail (&queue, GUINT_TO_POINTER (r * n_cols + c));
        }
    }

  return inside;
}

/* Builds a scenario with the molecule one push from built: all its atoms
 * in place but one, which is a tile away from its place and stops there
 * at the atom next to it. Returns the direction of the push. */
static guint almost_built (Fixture *f, PlayField *sce, guint *row, guint *col)
{
  g_autoptr (PlayField) goal_pf = level_get_goal (f->level);
  g_autofree gboolean *inside = find_inside (f);
  guint n_rows = playfield_get_n_rows (f->env), n_cols = playfield_get_n_cols (f->env);
  guint goal_rows = playfield_get_n_rows (goal_pf), goal_cols = playfield_get_n_cols (goal_pf);
  guint r0, c0, gr, gc, i;

  for (r0 = 0; r0 + goal_rows <= n_rows; r0++)
    for (c0 = 0; c0 + goal_cols <= n_cols; c0++)
      for (gr = 0; gr < goal_rows; gr++)
        for (gc = 0; gc < goal_cols; gc++)
          for (i = 0; i < G_N_ELEMENTS (directions); i++)
            {
              gint dr = directions[i].row_step, dc = directions[i].col_step;
              gint start_r = r0 + gr - dr, start_c = c0 + gc - dc;
              guint r, c;
              gboolean fits = TRUE;

              /* an atom of the molecule, with a neighbour in the direction */
              if (type_at (goal_pf, gr, gc) != TILE_TYPE_ATOM ||
                  (gint) gr + dr < 0 || (gint) gc + dc < 0 ||
                  gr + dr >= goal_rows || gc + dc >= goal_cols ||
                  type_at (goal_pf, gr + dr, gc + dc) != TILE_TYPE_ATOM)
                continue;

              /* the molecule inside the walls, and the start too, free */
              for (r = 0; r < goal_rows && fits; r++)
                for (c = 0; c < goal_cols && fits; c++)
                  if (type_at (goal_pf, r, c) == TILE_TYPE_ATOM && !inside[(r0 + r) * n_cols + c0 + c])
                    fits = FALSE;
              if (!fits || start_r < 0 || start_c < 0 ||
                  (guint) start_r >= n_rows || (guint) start_c >= n_cols ||
                  !inside[start_r * n_cols + start_c] ||
                  ((guint) start_r - r0 < goal_rows && (guint) start_c - c0 < goal_cols &&
                   type_at (goal_pf, start_r - r0, start_c - c0) == TILE_TYPE_ATOM))
                continue;

              playfield_set_matrix_size (sce, n_rows, n_cols);
              for (r = 0; r < goal_rows; r++)
                for (c = 0; c < goal_cols; c++)
                  {
                    g_autoptr (Tile) tile = playfield_get_tile (goal_pf, r, c);

                    if (tile == NULL || tile_get_tile_type (tile) != TILE_TYPE_ATOM)
                      continue;
                    if (r == gr && c == gc)
                      playfield_set_tile (sce, start_r, start_c, tile);
                    else
                      playfield_set_tile (sce, r0 + r, c0 + c, tile);
                  }

              *row = start_r;
              *col = start_c;
              return i;
            }

  g_assert_not_reached ();
}

static void test_molecule_built (Fixture *f, gconstpointer data)
{
  g_autoptr (PlayField) sce = playfield_new ();
  guint row, col, direction;

  direction = almost_built (f, sce, &row, &col);
  start_level (f, sce);

  board_selector_move_to (f->board, row, col);
  g_assert_true (atomix_board_handle_key (f->board, GDK_KEY_Return));
  g_assert_true (atomix_board_handle_key (f->board, directions[direction].keyval));

  /* the molecule is recognized, celebrated, and the level ends */
  wait_for (f, &f->n_finished, 1);
  g_assert_cmpuint (f->n_built, ==, 1);
  g_assert_cmpuint (f->n_finished, ==, 1);
}

static void test_not_playable (Fixture *f, gconstpointer data)
{
  GtkEventController *keys = f->board->key_controller;
  gboolean handled = FALSE;

  start_level (f, f->sce);
  atomix_board_set_playable (f->board, FALSE);
  f->n_moves_changed = 0;

  /* the keys of the board do nothing while it is not playable */
  g_signal_emit_by_name (keys, "key-pressed", GDK_KEY_Tab, 0, 0, &handled);
  g_assert_false (handled);
  g_assert_cmpuint (f->n_moves_changed, ==, 0);
}

/* the logo is on the overlay while there is a board */
static void test_logo_on_overlay (Fixture *f, gconstpointer data)
{
  g_assert_true (gtk_widget_get_parent (f->board->logo) == GTK_WIDGET (f->overlay));

  atomix_board_clear (f->board);
  g_clear_object (&f->board);
  g_assert_true (gtk_widget_get_first_child (GTK_WIDGET (f->overlay)) == GTK_WIDGET (f->canvas));
  g_assert_true (gtk_widget_get_last_child (GTK_WIDGET (f->overlay)) == GTK_WIDGET (f->canvas));
}

/* a canvas that is not the child of the overlay is refused */
static void test_canvas_outside_overlay (void)
{
  g_autoptr (Theme) theme = theme_manager_get_theme (tm, "default");
  GtkWidget *overlay = g_object_ref_sink (gtk_overlay_new ());
  GtkWidget *canvas = g_object_ref_sink (gtk_fixed_new ());
  AtomixBoard *board;

  g_test_expect_message (NULL, G_LOG_LEVEL_CRITICAL, "*gtk_overlay_get_child*");
  board = atomix_board_new (theme, GTK_FIXED (canvas), GTK_OVERLAY (overlay));
  g_test_assert_expected_messages ();
  g_assert_null (board);

  g_object_unref (canvas);
  g_object_unref (overlay);
}

int main (int argc, char *argv[])
{
  int result;

  /* the levels and themes of the user are not read */
  gtk_test_init (&argc, &argv, G_TEST_OPTION_ISOLATE_DIRS, NULL);

  /* the atoms arrive at once */
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", FALSE, NULL);

  lm = level_manager_new ();
  level_manager_init_levels (lm);
  tm = theme_manager_new ();
  theme_manager_init_themes (tm);

#define ADD(path, func) \
  g_test_add (path, Fixture, NULL, fixture_set_up, func, fixture_tear_down)

  ADD ("/board/init", test_init);
  ADD ("/board/keyboard-move", test_keyboard_move);
  ADD ("/board/escape-releases", test_escape_releases);
  ADD ("/board/save-restore", test_save_restore);
  ADD ("/board/restore-impossible", test_restore_impossible);
  ADD ("/board/molecule-built", test_molecule_built);
  ADD ("/board/not-playable", test_not_playable);
  ADD ("/board/logo-on-overlay", test_logo_on_overlay);
  g_test_add_func ("/board/canvas-outside-overlay", test_canvas_outside_overlay);

  result = g_test_run ();
  g_object_unref (tm);
  g_object_unref (lm);

  return result;
}

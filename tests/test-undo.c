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

#include "undo.h"

static void test_undo_redo (void)
{
  g_autoptr (UndoHistory) history = undo_history_new ();
  g_autofree UndoMove *undone = NULL;
  g_autofree UndoMove *redone = NULL;
  int a, b;

  g_assert_false (undo_history_can_undo (history));
  g_assert_false (undo_history_can_redo (history));
  g_assert_null (undo_history_undo (history));

  undo_history_push (history, &a, 1, 1, 1, 5);
  undo_history_push (history, &b, 2, 2, 6, 2);
  g_assert_true (undo_history_can_undo (history));
  g_assert_false (undo_history_can_redo (history));

  /* the last move is undone first */
  undone = undo_history_undo (history);
  g_assert_nonnull (undone);
  g_assert_true (undone->item == &b);
  g_assert_cmpint (undone->dest_row, ==, 6);
  g_assert_true (undo_history_can_redo (history));

  redone = undo_history_redo (history);
  g_assert_nonnull (redone);
  g_assert_true (redone->item == &b);
  g_assert_false (undo_history_can_redo (history));
}

static void test_push_clears_redo (void)
{
  g_autoptr (UndoHistory) history = undo_history_new ();
  int a;

  undo_history_push (history, &a, 1, 1, 1, 5);
  g_free (undo_history_undo (history));
  g_assert_true (undo_history_can_redo (history));

  /* a new move makes the undone ones impossible to make again */
  undo_history_push (history, &a, 1, 1, 4, 1);
  g_assert_false (undo_history_can_redo (history));
}

static void test_moves_in_order (void)
{
  g_autoptr (UndoHistory) history = undo_history_new ();
  GList *moves;
  int a;

  undo_history_push (history, &a, 0, 0, 0, 1);
  undo_history_push (history, &a, 0, 1, 2, 1);
  undo_history_push (history, &a, 2, 1, 2, 3);
  g_free (undo_history_undo (history));

  /* the moves made, the first one first, without the undone one */
  moves = undo_history_get_moves (history);
  g_assert_cmpuint (g_list_length (moves), ==, 2);
  g_assert_cmpint (((UndoMove *) moves->data)->dest_col, ==, 1);
  g_assert_cmpint (((UndoMove *) moves->next->data)->dest_row, ==, 2);
  g_list_free (moves);

  undo_history_clear (history);
  g_assert_false (undo_history_can_undo (history));
  g_assert_false (undo_history_can_redo (history));
}

int main (int argc, char *argv[])
{
  g_test_init (&argc, &argv, NULL);

  g_test_add_func ("/undo/undo-redo", test_undo_redo);
  g_test_add_func ("/undo/push-clears-redo", test_push_clears_redo);
  g_test_add_func ("/undo/moves-in-order", test_moves_in_order);

  return g_test_run ();
}

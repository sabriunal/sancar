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

#include "game-view.h"

G_DEFINE_INTERFACE (AtomixGameView, atomix_game_view, G_TYPE_OBJECT)

static void atomix_game_view_default_init (AtomixGameViewInterface *iface)
{
  const gchar *signals[] = { "moves-changed", "molecule-built", "level-done",
                             "time-limit-reached" };
  guint i;

  for (i = 0; i < G_N_ELEMENTS (signals); i++)
    g_signal_new (signals[i], G_TYPE_FROM_INTERFACE (iface), G_SIGNAL_RUN_LAST,
                  0, NULL, NULL, NULL, G_TYPE_NONE, 0);
}

void atomix_game_view_start_level (AtomixGameView *view, PlayField *env, PlayField *sce,
                                   Goal *goal, gint time_limit)
{
  g_return_if_fail (ATOMIX_IS_GAME_VIEW (view));

  ATOMIX_GAME_VIEW_GET_IFACE (view)->start_level (view, env, sce, goal, time_limit);
}

void atomix_game_view_clear_level (AtomixGameView *view)
{
  g_return_if_fail (ATOMIX_IS_GAME_VIEW (view));

  ATOMIX_GAME_VIEW_GET_IFACE (view)->clear_level (view);
}

void atomix_game_view_show_logo (AtomixGameView *view, gboolean visible)
{
  g_return_if_fail (ATOMIX_IS_GAME_VIEW (view));

  ATOMIX_GAME_VIEW_GET_IFACE (view)->show_logo (view, visible);
}

void atomix_game_view_set_playable (AtomixGameView *view, gboolean playable)
{
  g_return_if_fail (ATOMIX_IS_GAME_VIEW (view));

  ATOMIX_GAME_VIEW_GET_IFACE (view)->set_playable (view, playable);
}

void atomix_game_view_pause (AtomixGameView *view)
{
  g_return_if_fail (ATOMIX_IS_GAME_VIEW (view));

  ATOMIX_GAME_VIEW_GET_IFACE (view)->pause (view);
}

void atomix_game_view_resume (AtomixGameView *view)
{
  g_return_if_fail (ATOMIX_IS_GAME_VIEW (view));

  ATOMIX_GAME_VIEW_GET_IFACE (view)->resume (view);
}

gint atomix_game_view_get_elapsed (AtomixGameView *view)
{
  g_return_val_if_fail (ATOMIX_IS_GAME_VIEW (view), 0);

  return ATOMIX_GAME_VIEW_GET_IFACE (view)->get_elapsed (view);
}

void atomix_game_view_add_time (AtomixGameView *view, gint seconds)
{
  g_return_if_fail (ATOMIX_IS_GAME_VIEW (view));

  ATOMIX_GAME_VIEW_GET_IFACE (view)->add_time (view, seconds);
}

gboolean atomix_game_view_can_undo (AtomixGameView *view)
{
  g_return_val_if_fail (ATOMIX_IS_GAME_VIEW (view), FALSE);

  return ATOMIX_GAME_VIEW_GET_IFACE (view)->can_undo (view);
}

gboolean atomix_game_view_can_redo (AtomixGameView *view)
{
  g_return_val_if_fail (ATOMIX_IS_GAME_VIEW (view), FALSE);

  return ATOMIX_GAME_VIEW_GET_IFACE (view)->can_redo (view);
}

void atomix_game_view_undo (AtomixGameView *view)
{
  g_return_if_fail (ATOMIX_IS_GAME_VIEW (view));

  ATOMIX_GAME_VIEW_GET_IFACE (view)->undo (view);
}

void atomix_game_view_redo (AtomixGameView *view)
{
  g_return_if_fail (ATOMIX_IS_GAME_VIEW (view));

  ATOMIX_GAME_VIEW_GET_IFACE (view)->redo (view);
}

GVariant *atomix_game_view_save_moves (AtomixGameView *view)
{
  g_return_val_if_fail (ATOMIX_IS_GAME_VIEW (view), NULL);

  return ATOMIX_GAME_VIEW_GET_IFACE (view)->save_moves (view);
}

gboolean atomix_game_view_restore_moves (AtomixGameView *view, GVariant *moves)
{
  g_return_val_if_fail (ATOMIX_IS_GAME_VIEW (view), FALSE);

  return ATOMIX_GAME_VIEW_GET_IFACE (view)->restore_moves (view, moves);
}

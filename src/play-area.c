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

#include <glib/gi18n.h>

#include "board-gtk.h"
#include "goal-view.h"
#include "play-area.h"

struct _AtomixPlayArea
{
  GObject parent_instance;

  AtomixBoard *board;
  GoalView *goal_view;
  Clock *clock;
};

static void atomix_play_area_game_view_init (AtomixGameViewInterface *iface);

G_DEFINE_FINAL_TYPE_WITH_CODE (AtomixPlayArea, atomix_play_area, G_TYPE_OBJECT,
                               G_IMPLEMENT_INTERFACE (ATOMIX_TYPE_GAME_VIEW,
                                                      atomix_play_area_game_view_init))

/* ===============================================================

             The game view

-------------------------------------------------------------- */

static void start_level (AtomixGameView *view, PlayField *env, PlayField *sce,
                         Goal *goal, gint time_limit)
{
  AtomixPlayArea *self = ATOMIX_PLAY_AREA (view);

  atomix_board_show_logo (self->board, FALSE);
  atomix_board_init_level (self->board, env, sce, goal);
  goal_view_render (self->goal_view, goal);

  clock_set_limit (self->clock, time_limit);
  gtk_widget_set_tooltip_text (GTK_WIDGET (self->clock),
                               time_limit > 0 ? _("Finish the level within five minutes to earn points")
                                              : NULL);
  clock_reset (self->clock);
  clock_start (self->clock);
}

static void clear_level (AtomixGameView *view)
{
  AtomixPlayArea *self = ATOMIX_PLAY_AREA (view);

  atomix_board_clear (self->board);
  goal_view_clear (self->goal_view);
  clock_stop (self->clock);
}

static void show_logo (AtomixGameView *view, gboolean visible)
{
  atomix_board_show_logo (ATOMIX_PLAY_AREA (view)->board, visible);
}

static void set_playable (AtomixGameView *view, gboolean playable)
{
  atomix_board_set_playable (ATOMIX_PLAY_AREA (view)->board, playable);
}

static void pause_level (AtomixGameView *view)
{
  AtomixPlayArea *self = ATOMIX_PLAY_AREA (view);

  clock_stop (self->clock);
  atomix_board_hide (self->board);
}

static void resume_level (AtomixGameView *view)
{
  AtomixPlayArea *self = ATOMIX_PLAY_AREA (view);

  clock_resume (self->clock);
  atomix_board_show (self->board);
}

static gint get_elapsed (AtomixGameView *view)
{
  return clock_get_elapsed (ATOMIX_PLAY_AREA (view)->clock);
}

static void add_time (AtomixGameView *view, gint seconds)
{
  clock_add_time (ATOMIX_PLAY_AREA (view)->clock, seconds);
}

static gboolean can_undo (AtomixGameView *view)
{
  return atomix_board_can_undo (ATOMIX_PLAY_AREA (view)->board);
}

static gboolean can_redo (AtomixGameView *view)
{
  return atomix_board_can_redo (ATOMIX_PLAY_AREA (view)->board);
}

static void undo (AtomixGameView *view)
{
  atomix_board_undo_move (ATOMIX_PLAY_AREA (view)->board);
}

static void redo (AtomixGameView *view)
{
  atomix_board_redo_move (ATOMIX_PLAY_AREA (view)->board);
}

static GVariant *save_moves (AtomixGameView *view)
{
  return atomix_board_save_moves (ATOMIX_PLAY_AREA (view)->board);
}

static gboolean restore_moves (AtomixGameView *view, GVariant *moves)
{
  return atomix_board_restore_moves (ATOMIX_PLAY_AREA (view)->board, moves);
}

static void atomix_play_area_game_view_init (AtomixGameViewInterface *iface)
{
  iface->start_level = start_level;
  iface->clear_level = clear_level;
  iface->show_logo = show_logo;
  iface->set_playable = set_playable;
  iface->pause = pause_level;
  iface->resume = resume_level;
  iface->get_elapsed = get_elapsed;
  iface->add_time = add_time;
  iface->can_undo = can_undo;
  iface->can_redo = can_redo;
  iface->undo = undo;
  iface->redo = redo;
  iface->save_moves = save_moves;
  iface->restore_moves = restore_moves;
}

/* ===============================================================

             Board and clock events

-------------------------------------------------------------- */

static void on_moves_changed (AtomixBoard *board, AtomixPlayArea *self)
{
  g_signal_emit_by_name (self, "moves-changed");
}

/* the time stops when the molecule is built, while its atoms are
 * celebrated */
static void on_molecule_built (AtomixBoard *board, AtomixPlayArea *self)
{
  clock_stop (self->clock);
  g_signal_emit_by_name (self, "molecule-built");
}

static void on_level_finished (AtomixBoard *board, AtomixPlayArea *self)
{
  g_signal_emit_by_name (self, "level-done");
}

static void on_limit_reached (Clock *clock, AtomixPlayArea *self)
{
  g_signal_emit_by_name (self, "time-limit-reached");
}

/* ===============================================================

             Object

-------------------------------------------------------------- */

void atomix_play_area_set_theme (AtomixPlayArea *self, Theme *theme)
{
  g_return_if_fail (ATOMIX_IS_PLAY_AREA (self));

  atomix_board_set_theme (self->board, theme);
  goal_view_set_theme (self->goal_view, theme);
}

static void atomix_play_area_dispose (GObject *object)
{
  AtomixPlayArea *self = ATOMIX_PLAY_AREA (object);

  if (self->clock != NULL)
    {
      clock_stop (self->clock);
      g_signal_handlers_disconnect_by_data (self->clock, self);
    }

  g_clear_object (&self->board);
  g_clear_pointer (&self->goal_view, goal_view_free);
  g_clear_object (&self->clock);

  G_OBJECT_CLASS (atomix_play_area_parent_class)->dispose (object);
}

static void atomix_play_area_class_init (AtomixPlayAreaClass *klass)
{
  G_OBJECT_CLASS (klass)->dispose = atomix_play_area_dispose;
}

static void atomix_play_area_init (AtomixPlayArea *self)
{
}

AtomixPlayArea *atomix_play_area_new (Theme *theme, GtkFixed *board_canvas,
                                      GtkOverlay *board_overlay,
                                      GtkFixed *goal_fixed, Clock *clock)
{
  AtomixPlayArea *self;

  g_return_val_if_fail (IS_THEME (theme), NULL);
  g_return_val_if_fail (GTK_IS_FIXED (board_canvas), NULL);
  g_return_val_if_fail (GTK_IS_FIXED (goal_fixed), NULL);

  self = g_object_new (ATOMIX_TYPE_PLAY_AREA, NULL);
  self->clock = g_object_ref (clock);

  self->board = atomix_board_new (theme, board_canvas, board_overlay);
  g_signal_connect_object (self->board, "moves-changed", G_CALLBACK (on_moves_changed), self, 0);
  g_signal_connect_object (self->board, "molecule-built", G_CALLBACK (on_molecule_built), self, 0);
  g_signal_connect_object (self->board, "level-finished", G_CALLBACK (on_level_finished), self, 0);

  self->goal_view = goal_view_new (theme, goal_fixed);

  g_signal_connect (self->clock, "limit-reached", G_CALLBACK (on_limit_reached), self);
  clock_reset (self->clock);

  return self;
}

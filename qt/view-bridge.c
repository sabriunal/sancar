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

#include "view-bridge.h"

struct _SancarViewBridge
{
  GObject parent_instance;

  const SancarViewFuncs *funcs;
  gpointer data;
};

static void sancar_view_bridge_game_view_init (AtomixGameViewInterface *iface);

G_DEFINE_FINAL_TYPE_WITH_CODE (SancarViewBridge, sancar_view_bridge, G_TYPE_OBJECT,
                               G_IMPLEMENT_INTERFACE (ATOMIX_TYPE_GAME_VIEW,
                                                      sancar_view_bridge_game_view_init))

#define FUNCS(view) (SANCAR_VIEW_BRIDGE (view)->funcs)
#define DATA(view) (SANCAR_VIEW_BRIDGE (view)->data)

static void start_level (AtomixGameView *view, PlayField *env, PlayField *sce,
                         Goal *goal, gint time_limit)
{
  FUNCS (view)->start_level (DATA (view), env, sce, goal, time_limit);
}

static void clear_level (AtomixGameView *view)
{
  FUNCS (view)->clear_level (DATA (view));
}

static void show_logo (AtomixGameView *view, gboolean visible)
{
  FUNCS (view)->show_logo (DATA (view), visible);
}

static void set_playable (AtomixGameView *view, gboolean playable)
{
  FUNCS (view)->set_playable (DATA (view), playable);
}

static void pause_level (AtomixGameView *view)
{
  FUNCS (view)->pause (DATA (view));
}

static void resume_level (AtomixGameView *view)
{
  FUNCS (view)->resume (DATA (view));
}

static gint get_elapsed (AtomixGameView *view)
{
  return FUNCS (view)->get_elapsed (DATA (view));
}

static void add_time (AtomixGameView *view, gint seconds)
{
  FUNCS (view)->add_time (DATA (view), seconds);
}

static gboolean can_undo (AtomixGameView *view)
{
  return FUNCS (view)->can_undo (DATA (view));
}

static gboolean can_redo (AtomixGameView *view)
{
  return FUNCS (view)->can_redo (DATA (view));
}

static void undo (AtomixGameView *view)
{
  FUNCS (view)->undo (DATA (view));
}

static void redo (AtomixGameView *view)
{
  FUNCS (view)->redo (DATA (view));
}

static GVariant *save_moves (AtomixGameView *view)
{
  return FUNCS (view)->save_moves (DATA (view));
}

static gboolean restore_moves (AtomixGameView *view, GVariant *moves)
{
  return FUNCS (view)->restore_moves (DATA (view), moves);
}

static void sancar_view_bridge_game_view_init (AtomixGameViewInterface *iface)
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

static void sancar_view_bridge_class_init (SancarViewBridgeClass *klass)
{
}

static void sancar_view_bridge_init (SancarViewBridge *self)
{
}

SancarViewBridge *sancar_view_bridge_new (const SancarViewFuncs *funcs, gpointer data)
{
  SancarViewBridge *self;

  g_return_val_if_fail (funcs != NULL, NULL);

  self = g_object_new (SANCAR_TYPE_VIEW_BRIDGE, NULL);
  self->funcs = funcs;
  self->data = data;

  return self;
}

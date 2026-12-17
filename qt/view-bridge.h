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

#ifndef _SANCAR_VIEW_BRIDGE_H_
#define _SANCAR_VIEW_BRIDGE_H_

#include "game-view.h"

G_BEGIN_DECLS

/* The view of the game for the Qt application: an AtomixGameView that
 * hands each call to functions of the application, written in C++. Its
 * signals are emitted with g_signal_emit_by_name(). */

typedef struct
{
  void (*start_level) (gpointer data, PlayField *env, PlayField *sce, Goal *goal, gint time_limit);
  void (*clear_level) (gpointer data);
  void (*show_logo) (gpointer data, gboolean visible);
  void (*set_playable) (gpointer data, gboolean playable);
  void (*pause) (gpointer data);
  void (*resume) (gpointer data);
  gint (*get_elapsed) (gpointer data);
  void (*add_time) (gpointer data, gint seconds);
  gboolean (*can_undo) (gpointer data);
  gboolean (*can_redo) (gpointer data);
  void (*undo) (gpointer data);
  void (*redo) (gpointer data);
  GVariant *(*save_moves) (gpointer data);
  gboolean (*restore_moves) (gpointer data, GVariant *moves);
} SancarViewFuncs;

#define SANCAR_TYPE_VIEW_BRIDGE (sancar_view_bridge_get_type ())
G_DECLARE_FINAL_TYPE (SancarViewBridge, sancar_view_bridge, SANCAR, VIEW_BRIDGE, GObject)

/* the functions are called with data, which must outlive the view */
SancarViewBridge *sancar_view_bridge_new (const SancarViewFuncs * funcs, gpointer data);

G_END_DECLS

#endif /* _SANCAR_VIEW_BRIDGE_H_ */

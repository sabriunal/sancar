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

#ifndef _ATOMIX_GAME_VIEW_H_
#define _ATOMIX_GAME_VIEW_H_

#include <glib-object.h>
#include "goal.h"
#include "playfield.h"

G_BEGIN_DECLS

/* What a game needs to be played on: a board that shows the level and
 * lets the player move its atoms, the molecule to build, and a clock.
 * The game steers it, and hears from it with its signals:
 *
 * - moves-changed: a move was made, undone or made again
 * - molecule-built: the atoms form the molecule; the clock has stopped
 * - level-done: the molecule has been shown built, the level can end
 * - time-limit-reached: the clock has passed the limit of the level */
#define ATOMIX_TYPE_GAME_VIEW (atomix_game_view_get_type ())
G_DECLARE_INTERFACE (AtomixGameView, atomix_game_view, ATOMIX, GAME_VIEW, GObject)

struct _AtomixGameViewInterface
{
  GTypeInterface parent_iface;

  /* starts a level: with a time limit in seconds, or none if 0 */
  void (*start_level) (AtomixGameView *view, PlayField *env, PlayField *sce,
                       Goal *goal, gint time_limit);
  void (*clear_level) (AtomixGameView *view);
  void (*show_logo) (AtomixGameView *view, gboolean visible);
  void (*set_playable) (AtomixGameView *view, gboolean playable);
  void (*pause) (AtomixGameView *view);
  void (*resume) (AtomixGameView *view);
  gint (*get_elapsed) (AtomixGameView *view);
  void (*add_time) (AtomixGameView *view, gint seconds);
  gboolean (*can_undo) (AtomixGameView *view);
  gboolean (*can_redo) (AtomixGameView *view);
  void (*undo) (AtomixGameView *view);
  void (*redo) (AtomixGameView *view);
  /* the moves made on the level, as an array of (source row, source
   * column, destination row, destination column); a new reference,
   * which may be floating */
  GVariant *(*save_moves) (AtomixGameView *view);
  gboolean (*restore_moves) (AtomixGameView *view, GVariant *moves);
};

void atomix_game_view_start_level (AtomixGameView * view, PlayField * env, PlayField * sce,
                                   Goal * goal, gint time_limit);
void atomix_game_view_clear_level (AtomixGameView * view);
void atomix_game_view_show_logo (AtomixGameView * view, gboolean visible);
void atomix_game_view_set_playable (AtomixGameView * view, gboolean playable);
void atomix_game_view_pause (AtomixGameView * view);
void atomix_game_view_resume (AtomixGameView * view);
gint atomix_game_view_get_elapsed (AtomixGameView * view);
void atomix_game_view_add_time (AtomixGameView * view, gint seconds);
gboolean atomix_game_view_can_undo (AtomixGameView * view);
gboolean atomix_game_view_can_redo (AtomixGameView * view);
void atomix_game_view_undo (AtomixGameView * view);
void atomix_game_view_redo (AtomixGameView * view);
GVariant *atomix_game_view_save_moves (AtomixGameView * view);
gboolean atomix_game_view_restore_moves (AtomixGameView * view, GVariant * moves);

G_END_DECLS

#endif /* _ATOMIX_GAME_VIEW_H_ */

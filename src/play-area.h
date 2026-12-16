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

#ifndef _ATOMIX_PLAY_AREA_H_
#define _ATOMIX_PLAY_AREA_H_

#include <gtk/gtk.h>
#include "clock.h"
#include "game-view.h"
#include "theme.h"

G_BEGIN_DECLS

/* the board, the molecule to build and the clock of the window, on
 * which a game is played */
#define ATOMIX_TYPE_PLAY_AREA (atomix_play_area_get_type ())
G_DECLARE_FINAL_TYPE (AtomixPlayArea, atomix_play_area, ATOMIX, PLAY_AREA, GObject)

AtomixPlayArea *atomix_play_area_new (Theme * theme, GtkFixed * board_canvas,
                                      GtkOverlay * board_overlay,
                                      GtkFixed * goal_fixed, Clock * clock);

void atomix_play_area_set_theme (AtomixPlayArea * area, Theme * theme);

G_END_DECLS

#endif /* _ATOMIX_PLAY_AREA_H_ */

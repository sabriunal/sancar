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

#ifndef _ATOMIX_SCORES_DIALOG_H_
#define _ATOMIX_SCORES_DIALOG_H_

#include <adwaita.h>
#include "scores.h"

G_BEGIN_DECLS

/* The best scores. With a new score that is one of them, the player can
 * give it a name, which is written as it is typed. */
#define ATOMIX_TYPE_SCORES_DIALOG (atomix_scores_dialog_get_type ())
G_DECLARE_FINAL_TYPE (AtomixScoresDialog, atomix_scores_dialog, ATOMIX, SCORES_DIALOG, AdwDialog)

AdwDialog *atomix_scores_dialog_new (AtomixScores * scores, AtomixScore * new_score);

G_END_DECLS

#endif /* _ATOMIX_SCORES_DIALOG_H_ */

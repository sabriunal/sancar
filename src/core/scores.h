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

#ifndef _ATOMIX_SCORES_H_
#define _ATOMIX_SCORES_H_

#include <gio/gio.h>

G_BEGIN_DECLS

/* The scores of the games played, kept in a file: a line for each game,
 * in the order they were played, with its points, the time it ended (in
 * seconds since 1970) and the name of the player, separated by spaces.
 * It is the file libgnome-games-support wrote for Sancar, so that its
 * scores are kept. More points are better. */

/* the number of scores that are shown, the best ones */
#define ATOMIX_SCORES_SHOWN 10

typedef struct
{
  glong score;
  gint64 time;
  gchar *user;
  gchar *line;                  /* its line in the file, NULL if it is not in it */
} AtomixScore;

#define ATOMIX_TYPE_SCORES (atomix_scores_get_type ())
G_DECLARE_FINAL_TYPE (AtomixScores, atomix_scores, ATOMIX, SCORES, GObject)

/* reads the scores from the file at the given path, if there is one */
AtomixScores *atomix_scores_new (const gchar * path);

/* the path of the file of the scores of the user */
gchar *atomix_scores_get_user_path (void);

gboolean atomix_scores_is_empty (AtomixScores * scores);

/* the best scores, at most n, the best first: of equal ones, the one
 * played first; the scores belong to the list */
GPtrArray *atomix_scores_get_best (AtomixScores * scores, guint n);

/* Adds the score of a game that ends now, played by the user, and writes
 * it to the file; it belongs to the list. It is kept even if it cannot
 * be written. */
AtomixScore *atomix_scores_add (AtomixScores * scores, glong points, GError ** error);

/* if the score is one of the n best */
gboolean atomix_scores_is_best (AtomixScores * scores, AtomixScore * score, guint n);

/* changes the name of the player of the score, and writes the file again */
gboolean atomix_scores_set_user (AtomixScores * scores, AtomixScore * score,
                                 const gchar * user, GError ** error);

G_END_DECLS

#endif /* _ATOMIX_SCORES_H_ */

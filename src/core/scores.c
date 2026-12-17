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

#include "scores.h"

#include <errno.h>
#include <string.h>

struct _AtomixScores
{
  GObject parent_instance;

  gchar *path;
  GPtrArray *scores;            /* of AtomixScore, in the order played */
};

G_DEFINE_FINAL_TYPE (AtomixScores, atomix_scores, G_TYPE_OBJECT)

static void score_free (AtomixScore *score)
{
  g_free (score->user);
  g_free (score);
}

static AtomixScore *score_new (glong points, gint64 time, const gchar *user)
{
  AtomixScore *score = g_new (AtomixScore, 1);

  score->score = points;
  score->time = time;
  score->user = g_strdup (user);
  return score;
}

static gchar *score_to_line (AtomixScore *score)
{
  return g_strdup_printf ("%ld %" G_GINT64_FORMAT " %s\n", score->score, score->time, score->user);
}

/* a whole number in the file: FALSE if the text is not one */
static gboolean parse_number (const gchar *text, gint64 min, gint64 max, gint64 *value)
{
  return g_ascii_string_to_signed (text, 10, min, max, value, NULL);
}

/* A line of the file: its points, its time and its player. A line
 * without a player is from an older version of the library, which took
 * the name of the user. */
static AtomixScore *parse_line (const gchar *line)
{
  g_auto (GStrv) tokens = g_strsplit (line, " ", 3);
  gint64 points, time;

  if (g_strv_length (tokens) < 2
      || !parse_number (tokens[0], G_MINLONG, G_MAXLONG, &points)
      || !parse_number (tokens[1], G_MININT64, G_MAXINT64, &time))
    return NULL;

  return score_new ((glong) points, time, tokens[2] != NULL ? tokens[2] : g_get_real_name ());
}

static void load (AtomixScores *self)
{
  g_autofree gchar *contents = NULL;
  g_autoptr (GError) error = NULL;
  g_auto (GStrv) lines = NULL;
  gint i;

  if (!g_file_get_contents (self->path, &contents, NULL, &error))
    {
      if (!g_error_matches (error, G_FILE_ERROR, G_FILE_ERROR_NOENT))
        g_warning ("Couldn’t read the scores: %s", error->message);
      return;
    }

  lines = g_strsplit (contents, "\n", -1);
  for (i = 0; lines[i] != NULL; i++)
    {
      AtomixScore *score;

      if (*lines[i] == '\0')
        continue;

      score = parse_line (lines[i]);
      if (score != NULL)
        g_ptr_array_add (self->scores, score);
      else
        g_warning ("Couldn’t read the score “%s” in %s", lines[i], self->path);
    }
}

AtomixScores *atomix_scores_new (const gchar *path)
{
  AtomixScores *self;

  g_return_val_if_fail (path != NULL, NULL);

  self = g_object_new (ATOMIX_TYPE_SCORES, NULL);
  self->path = g_strdup (path);
  load (self);

  return self;
}

/* where libgnome-games-support kept the scores of Sancar: the name of
 * the application, then the key of the category of the scores */
gchar *atomix_scores_get_user_path (void)
{
  return g_build_filename (g_get_user_data_dir (), "sancar", "scores", "atomix", NULL);
}

gboolean atomix_scores_is_empty (AtomixScores *self)
{
  g_return_val_if_fail (ATOMIX_IS_SCORES (self), TRUE);

  return self->scores->len == 0;
}

static gint compare_scores (gconstpointer a, gconstpointer b)
{
  const AtomixScore *score_a = *(AtomixScore * const *) a;
  const AtomixScore *score_b = *(AtomixScore * const *) b;

  return (score_a->score < score_b->score) - (score_a->score > score_b->score);
}

GPtrArray *atomix_scores_get_best (AtomixScores *self, guint n)
{
  GPtrArray *best;
  guint i;

  g_return_val_if_fail (ATOMIX_IS_SCORES (self), NULL);

  /* a list of its own, which does not free the scores, as a copy would */
  best = g_ptr_array_sized_new (self->scores->len);
  for (i = 0; i < self->scores->len; i++)
    g_ptr_array_add (best, g_ptr_array_index (self->scores, i));

  /* the sort is stable: of equal scores, the one played first stays first */
  g_ptr_array_sort (best, compare_scores);
  if (best->len > n)
    g_ptr_array_set_size (best, n);

  return best;
}

gboolean atomix_scores_is_best (AtomixScores *self, AtomixScore *score, guint n)
{
  g_autoptr (GPtrArray) best = NULL;

  g_return_val_if_fail (ATOMIX_IS_SCORES (self), FALSE);

  best = atomix_scores_get_best (self, n);
  return g_ptr_array_find (best, score, NULL);
}

static gboolean make_dir (AtomixScores *self, GError **error)
{
  g_autofree gchar *dir = g_path_get_dirname (self->path);

  if (g_mkdir_with_parents (dir, 0755) == 0)
    return TRUE;

  g_set_error (error, G_FILE_ERROR, g_file_error_from_errno (errno),
               "Couldn’t create %s: %s", dir, g_strerror (errno));
  return FALSE;
}

AtomixScore *atomix_scores_add (AtomixScores *self, glong points, GError **error)
{
  g_autoptr (GFile) file = NULL;
  g_autoptr (GFileOutputStream) stream = NULL;
  g_autofree gchar *line = NULL;
  AtomixScore *score;

  g_return_val_if_fail (ATOMIX_IS_SCORES (self), NULL);

  score = score_new (points, g_get_real_time () / G_USEC_PER_SEC, g_get_real_name ());
  g_ptr_array_add (self->scores, score);

  if (!make_dir (self, error))
    return score;

  file = g_file_new_for_path (self->path);
  line = score_to_line (score);
  stream = g_file_append_to (file, G_FILE_CREATE_NONE, NULL, error);
  if (stream != NULL)
    g_output_stream_write_all (G_OUTPUT_STREAM (stream), line, strlen (line), NULL, NULL, error);

  return score;
}

gboolean atomix_scores_set_user (AtomixScores *self, AtomixScore *score,
                                 const gchar *user, GError **error)
{
  g_autoptr (GString) contents = NULL;
  g_autofree gchar *name = NULL;
  guint i;

  g_return_val_if_fail (ATOMIX_IS_SCORES (self), FALSE);
  g_return_val_if_fail (g_ptr_array_find (self->scores, score, NULL), FALSE);
  g_return_val_if_fail (user != NULL, FALSE);

  /* a name is the rest of its line */
  name = g_strdelimit (g_strstrip (g_strdup (user)), "\r\n", ' ');
  if (*name == '\0' || g_strcmp0 (name, score->user) == 0)
    return TRUE;

  g_free (score->user);
  score->user = g_steal_pointer (&name);

  contents = g_string_new (NULL);
  for (i = 0; i < self->scores->len; i++)
    {
      g_autofree gchar *line = score_to_line (g_ptr_array_index (self->scores, i));

      g_string_append (contents, line);
    }

  return make_dir (self, error)
    && g_file_set_contents (self->path, contents->str, contents->len, error);
}

static void atomix_scores_finalize (GObject *object)
{
  AtomixScores *self = ATOMIX_SCORES (object);

  g_free (self->path);
  g_ptr_array_unref (self->scores);

  G_OBJECT_CLASS (atomix_scores_parent_class)->finalize (object);
}

static void atomix_scores_class_init (AtomixScoresClass *klass)
{
  G_OBJECT_CLASS (klass)->finalize = atomix_scores_finalize;
}

static void atomix_scores_init (AtomixScores *self)
{
  self->scores = g_ptr_array_new_with_free_func ((GDestroyNotify) score_free);
}

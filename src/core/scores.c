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

#include "file-util.h"
#include "scores.h"

#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

#include <glib/gstdio.h>

/* the largest file of scores that is read, in bytes: some 400000 games */
#define SCORES_MAX_FILE_SIZE (16 * 1024 * 1024)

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
  g_free (score->line);
  g_free (score);
}

static AtomixScore *score_new (glong points, gint64 time, const gchar *user)
{
  AtomixScore *score = g_new (AtomixScore, 1);

  score->score = points;
  score->time = time;
  /* a name that is not UTF-8 cannot be shown */
  score->user = g_utf8_make_valid (user, -1);
  score->line = NULL;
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

/* what is in the file, or NULL with an error */
static gchar *read_contents (AtomixScores *self, GError **error)
{
  g_autoptr (GFile) file = g_file_new_for_path (self->path);
  gchar *contents;
  gsize length, i;

  if (!load_file (file, SCORES_MAX_FILE_SIZE, &contents, &length, error))
    return NULL;

  /* zero bytes, which a crash of the system may leave in a file, would
   * hide the lines after them */
  for (i = 0; i < length; i++)
    if (contents[i] == '\0')
      contents[i] = '\n';

  return contents;
}

static void load (AtomixScores *self)
{
  g_autofree gchar *contents = NULL;
  g_autoptr (GError) error = NULL;
  g_auto (GStrv) lines = NULL;
  gint i;

  contents = read_contents (self, &error);
  if (contents == NULL)
    {
      if (!g_error_matches (error, G_IO_ERROR, G_IO_ERROR_NOT_FOUND))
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
        {
          score->line = g_strconcat (lines[i], "\n", NULL);
          g_ptr_array_add (self->scores, score);
        }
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

static gboolean set_error_from_errno (GError **error, const gchar *what, const gchar *path)
{
  gint errsv = errno;

  g_set_error (error, G_FILE_ERROR, g_file_error_from_errno (errsv),
               "Couldn’t %s %s: %s", what, path, g_strerror (errsv));
  return FALSE;
}

/* The directories that are made are the user's alone, as the base
 * directories of XDG are to be, and so is the file, with the name of the
 * user in it. */
static gboolean make_dir (AtomixScores *self, GError **error)
{
  g_autofree gchar *dir = g_path_get_dirname (self->path);

  if (g_mkdir_with_parents (dir, 0700) == 0)
    return TRUE;

  return set_error_from_errno (error, "create", dir);
}

/* Keeps the other application from writing the file meanwhile, until the
 * descriptor that is returned is closed. It is the directory that is
 * locked, as the file is replaced when a name is written. The lock is only
 * waited for shortly: a score is better written without it than not. */
static gint lock_dir (AtomixScores *self)
{
  g_autofree gchar *dir = g_path_get_dirname (self->path);
  gint fd = g_open (dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC, 0);
  gint tries;

  for (tries = 0; fd >= 0 && tries < 20; tries++)
    {
      if (flock (fd, LOCK_EX | LOCK_NB) == 0 || errno != EWOULDBLOCK)
        break;
      g_usleep (5000);
    }

  return fd;
}

/* adds a line to the end of the file, which is made if there is none */
static gboolean append_line (AtomixScores *self, const gchar *line, GError **error)
{
  g_autofree gchar *on_new_line = NULL;
  g_autofd gint fd = -1;
  struct stat info;
  gsize left;
  gchar last;

  fd = g_open (self->path, O_RDWR | O_APPEND | O_CREAT | O_NONBLOCK | O_NOCTTY | O_CLOEXEC, 0600);
  if (fd < 0 || fstat (fd, &info) != 0)
    return set_error_from_errno (error, "open", self->path);
  if (!S_ISREG (info.st_mode))
    {
      errno = EINVAL;
      return set_error_from_errno (error, "write to", self->path);
    }
  /* the files of the earlier versions could be read by others */
  if ((info.st_mode & 077) != 0)
    fchmod (fd, 0600);

  /* the last line may have been written only in part */
  if (info.st_size > 0 && pread (fd, &last, 1, info.st_size - 1) == 1 && last != '\n')
    line = on_new_line = g_strconcat ("\n", line, NULL);

  left = strlen (line);
  while (left > 0)
    {
      gssize n = write (fd, line, left);

      if (n < 0 && errno != EINTR)
        return set_error_from_errno (error, "write to", self->path);
      if (n > 0)
        {
          line += n;
          left -= n;
        }
    }

  return TRUE;
}

AtomixScore *atomix_scores_add (AtomixScores *self, glong points, GError **error)
{
  g_autofree gchar *line = NULL;
  g_autofd gint lock = -1;
  AtomixScore *score;

  g_return_val_if_fail (ATOMIX_IS_SCORES (self), NULL);

  score = score_new (points, g_get_real_time () / G_USEC_PER_SEC, g_get_real_name ());
  g_ptr_array_add (self->scores, score);

  if (!make_dir (self, error))
    return score;

  lock = lock_dir (self);
  line = score_to_line (score);
  if (append_line (self, line, error))
    score->line = g_steal_pointer (&line);

  return score;
}

/* where the last of the lines that are equal to the given one starts */
static gchar *find_line (gchar *contents, const gchar *line)
{
  gchar *found = NULL, *at;

  for (at = strstr (contents, line); at != NULL; at = strstr (at + 1, line))
    if (at == contents || at[-1] == '\n')
      found = at;

  return found;
}

gboolean atomix_scores_set_user (AtomixScores *self, AtomixScore *score,
                                 const gchar *user, GError **error)
{
  g_autoptr (GString) contents = NULL;
  g_autoptr (GError) read_error = NULL;
  g_autofree gchar *name = NULL;
  g_autofree gchar *old_contents = NULL;
  g_autofree gchar *line = NULL;
  g_autofd gint lock = -1;
  gchar *found = NULL;
  gsize at;

  g_return_val_if_fail (ATOMIX_IS_SCORES (self), FALSE);
  g_return_val_if_fail (g_ptr_array_find (self->scores, score, NULL), FALSE);
  g_return_val_if_fail (user != NULL, FALSE);

  /* a name is the rest of its line */
  name = g_strdelimit (g_strstrip (g_strdup (user)), "\r\n", ' ');
  if (*name == '\0' || g_strcmp0 (name, score->user) == 0)
    return TRUE;

  g_free (score->user);
  score->user = g_steal_pointer (&name);

  if (!make_dir (self, error))
    return FALSE;

  /* Only the line of this score is changed in the file as it is now: the
   * other application may have added scores to it since it was read. A
   * file that cannot be read is left as it is. */
  lock = lock_dir (self);
  old_contents = read_contents (self, &read_error);
  if (old_contents == NULL && !g_error_matches (read_error, G_IO_ERROR, G_IO_ERROR_NOT_FOUND))
    {
      g_propagate_error (error, g_steal_pointer (&read_error));
      return FALSE;
    }

  contents = g_string_new (old_contents);
  if (contents->len > 0 && contents->str[contents->len - 1] != '\n')
    g_string_append_c (contents, '\n');
  if (score->line != NULL)
    found = find_line (contents->str, score->line);
  if (found != NULL)
    {
      at = found - contents->str;
      g_string_erase (contents, at, strlen (score->line));
    }
  else
    at = contents->len;

  line = score_to_line (score);
  g_string_insert (contents, at, line);
  /* a file that is there gives its permissions to the new one */
  if (old_contents != NULL)
    g_chmod (self->path, 0600);
  if (!g_file_set_contents_full (self->path, contents->str, contents->len,
                                 G_FILE_SET_CONTENTS_CONSISTENT, 0600, error))
    return FALSE;

  g_free (score->line);
  score->line = g_steal_pointer (&line);
  return TRUE;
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

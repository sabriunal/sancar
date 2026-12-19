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

/* The scores, and their file, which libgnome-games-support wrote for the
 * earlier versions of Sancar. */

#include <sys/stat.h>

#include <gio/gio.h>
#include <glib/gstdio.h>

#include "scores.h"

typedef struct
{
  gchar *path;
} Fixture;

static void fixture_set_up (Fixture *fixture, gconstpointer data)
{
  fixture->path = g_build_filename (g_get_tmp_dir (), "scores", "atomix", NULL);
  g_remove (fixture->path);
}

static void fixture_tear_down (Fixture *fixture, gconstpointer data)
{
  g_remove (fixture->path);
  g_free (fixture->path);
}

static void write_scores (Fixture *fixture, const gchar *contents)
{
  g_autofree gchar *dir = g_path_get_dirname (fixture->path);

  g_assert_cmpint (g_mkdir_with_parents (dir, 0755), ==, 0);
  g_assert_true (g_file_set_contents (fixture->path, contents, -1, NULL));
}

static gchar *read_scores (Fixture *fixture)
{
  gchar *contents = NULL;

  g_assert_true (g_file_get_contents (fixture->path, &contents, NULL, NULL));
  return contents;
}

static void assert_best (AtomixScores *scores, guint n, const glong *points, const gchar **users)
{
  g_autoptr (GPtrArray) best = atomix_scores_get_best (scores, ATOMIX_SCORES_SHOWN);
  guint i;

  g_assert_cmpuint (best->len, ==, n);
  for (i = 0; i < n; i++)
    {
      AtomixScore *score = g_ptr_array_index (best, i);

      g_assert_cmpint (score->score, ==, points[i]);
      if (users != NULL)
        g_assert_cmpstr (score->user, ==, users[i]);
    }
}

/* there are no scores before the first game */
static void test_no_file (Fixture *fixture, gconstpointer data)
{
  g_autoptr (AtomixScores) scores = atomix_scores_new (fixture->path);
  g_autoptr (GPtrArray) best = atomix_scores_get_best (scores, ATOMIX_SCORES_SHOWN);

  g_assert_true (atomix_scores_is_empty (scores));
  g_assert_cmpuint (best->len, ==, 0);
}

/* the scores are read in the order played, and shown best first; of
 * equal scores, the one played first; a name may have spaces, and an old
 * score without a name is the user's */
static void test_read (Fixture *fixture, gconstpointer data)
{
  static const glong points[] = { 900, 450, 450, 120 };
  const gchar *users[] = { "Ada Lovelace", "B", g_get_real_name (), "C" };
  g_autoptr (AtomixScores) scores = NULL;

  write_scores (fixture,
                "120 1700000000 C\n"
                "450 1700000100 B\n"
                "900 1700000200 Ada Lovelace\n"
                "450 1700000300\n");
  scores = atomix_scores_new (fixture->path);

  g_assert_false (atomix_scores_is_empty (scores));
  assert_best (scores, G_N_ELEMENTS (points), points, users);
}

/* a line that is not a score is left out, with a warning */
static void test_malformed (Fixture *fixture, gconstpointer data)
{
  static const glong points[] = { 300, 200 };
  g_autoptr (AtomixScores) scores = NULL;

  write_scores (fixture, "200 1700000000 A\nnot a score\n12x 1700000000 B\n300 1700000100 C\n");

  g_test_expect_message (NULL, G_LOG_LEVEL_WARNING, "*“not a score”*");
  g_test_expect_message (NULL, G_LOG_LEVEL_WARNING, "*“12x 1700000000 B”*");
  scores = atomix_scores_new (fixture->path);
  g_test_assert_expected_messages ();

  assert_best (scores, G_N_ELEMENTS (points), points, NULL);
}

/* a new score is added to the end of the file, which is made with its
 * directory when there is none */
static void test_add (Fixture *fixture, gconstpointer data)
{
  g_autoptr (AtomixScores) scores = atomix_scores_new (fixture->path);
  g_autoptr (AtomixScores) again = NULL;
  g_autofree gchar *contents = NULL;
  g_autofree gchar *expected = NULL;
  g_autoptr (GError) error = NULL;
  AtomixScore *first, *second;
  gint64 before = g_get_real_time () / G_USEC_PER_SEC;

  first = atomix_scores_add (scores, 250, &error);
  g_assert_no_error (error);
  second = atomix_scores_add (scores, 700, &error);
  g_assert_no_error (error);

  g_assert_cmpint (first->time, >=, before);
  g_assert_cmpstr (first->user, ==, g_get_real_name ());

  contents = read_scores (fixture);
  expected = g_strdup_printf ("250 %" G_GINT64_FORMAT " %s\n700 %" G_GINT64_FORMAT " %s\n",
                              first->time, first->user, second->time, second->user);
  g_assert_cmpstr (contents, ==, expected);

  /* and read again */
  again = atomix_scores_new (fixture->path);
  {
    static const glong points[] = { 700, 250 };

    assert_best (again, G_N_ELEMENTS (points), points, NULL);
  }
}

/* a new score is one of the best if it is among the ten best, after the
 * equal ones played before it */
static void test_is_best (Fixture *fixture, gconstpointer data)
{
  g_autoptr (AtomixScores) scores = NULL;
  g_autoptr (GString) contents = g_string_new (NULL);
  AtomixScore *score;
  gint i;

  for (i = 0; i < ATOMIX_SCORES_SHOWN; i++)
    g_string_append_printf (contents, "%d 1700000000 P%d\n", 100 + i * 10, i);
  write_scores (fixture, contents->str);
  scores = atomix_scores_new (fixture->path);

  /* equal to the tenth: not among the ten best */
  score = atomix_scores_add (scores, 100, NULL);
  g_assert_false (atomix_scores_is_best (scores, score, ATOMIX_SCORES_SHOWN));

  score = atomix_scores_add (scores, 101, NULL);
  g_assert_true (atomix_scores_is_best (scores, score, ATOMIX_SCORES_SHOWN));

  score = atomix_scores_add (scores, 5000, NULL);
  g_assert_true (atomix_scores_is_best (scores, score, ATOMIX_SCORES_SHOWN));
  g_assert_true (atomix_scores_is_best (scores, score, 1));
}

/* the name of a player is written in its line, which stays in place; an
 * empty name keeps the one there was, and a name is one line */
static void test_set_user (Fixture *fixture, gconstpointer data)
{
  g_autoptr (AtomixScores) scores = NULL;
  g_autofree gchar *contents = NULL;
  g_autoptr (GError) error = NULL;
  AtomixScore *score;
  gchar *expected;

  write_scores (fixture, "120 1700000000 C\n");
  scores = atomix_scores_new (fixture->path);
  score = atomix_scores_add (scores, 400, NULL);

  g_assert_true (atomix_scores_set_user (scores, score, "  Marie\nCurie ", &error));
  g_assert_no_error (error);
  g_assert_cmpstr (score->user, ==, "Marie Curie");

  g_assert_true (atomix_scores_set_user (scores, score, "   ", &error));
  g_assert_cmpstr (score->user, ==, "Marie Curie");

  contents = read_scores (fixture);
  expected = g_strdup_printf ("120 1700000000 C\n400 %" G_GINT64_FORMAT " Marie Curie\n", score->time);
  g_assert_cmpstr (contents, ==, expected);
  g_free (expected);
}

/* a name is written in the file as it is then: the scores the other
 * application added meanwhile are kept, and so is a line that cannot be
 * read */
static void test_set_user_shared (Fixture *fixture, gconstpointer data)
{
  g_autoptr (AtomixScores) scores = NULL;
  g_autoptr (AtomixScores) other = NULL;
  g_autofree gchar *contents = NULL;
  g_autofree gchar *expected = NULL;
  g_autoptr (GError) error = NULL;
  AtomixScore *score, *added;

  write_scores (fixture, "120 1700000000\nodd\n");
  g_test_expect_message (NULL, G_LOG_LEVEL_WARNING, "*“odd”*");
  scores = atomix_scores_new (fixture->path);
  g_test_expect_message (NULL, G_LOG_LEVEL_WARNING, "*“odd”*");
  other = atomix_scores_new (fixture->path);
  g_test_assert_expected_messages ();

  score = atomix_scores_add (scores, 400, NULL);
  added = atomix_scores_add (other, 1400, NULL);

  /* typed one letter after the other */
  g_assert_true (atomix_scores_set_user (scores, score, "A", &error));
  g_assert_true (atomix_scores_set_user (scores, score, "Ada", &error));
  g_assert_true (atomix_scores_set_user (other, added, "Marie", &error));
  g_assert_no_error (error);

  contents = read_scores (fixture);
  expected = g_strdup_printf ("120 1700000000\nodd\n400 %" G_GINT64_FORMAT " Ada\n1400 %"
                              G_GINT64_FORMAT " Marie\n", score->time, added->time);
  g_assert_cmpstr (contents, ==, expected);
}

/* a file whose last line has no end, as one that was written in part, does
 * not spoil the score that is added to it, nor a name written in it */
static void test_unfinished_line (Fixture *fixture, gconstpointer data)
{
  g_autoptr (AtomixScores) scores = NULL;
  g_autoptr (GPtrArray) best = NULL;
  g_autofree gchar *added = NULL;
  g_autofree gchar *expected = NULL;
  g_autofree gchar *named = NULL;
  AtomixScore *score;

  write_scores (fixture, "120 1700000000 Ada");
  scores = atomix_scores_new (fixture->path);
  score = atomix_scores_add (scores, 400, NULL);
  added = read_scores (fixture);
  expected = g_strdup_printf ("120 1700000000 Ada\n400 %" G_GINT64_FORMAT " %s\n",
                              score->time, score->user);
  g_assert_cmpstr (added, ==, expected);

  write_scores (fixture, "120 1700000000 Ada");
  g_clear_object (&scores);
  scores = atomix_scores_new (fixture->path);
  best = atomix_scores_get_best (scores, 1);
  g_assert_true (atomix_scores_set_user (scores, g_ptr_array_index (best, 0), "Marie", NULL));
  named = read_scores (fixture);
  g_assert_cmpstr (named, ==, "120 1700000000 Marie\n");
}

/* the file has the name of the user in it: others cannot read it, nor one
 * an earlier version made */
static void test_private (Fixture *fixture, gconstpointer data)
{
  g_autofree gchar *dir = g_path_get_dirname (fixture->path);
  g_autoptr (AtomixScores) scores = NULL;
  AtomixScore *score;
  GStatBuf info;

  g_rmdir (dir);
  scores = atomix_scores_new (fixture->path);
  score = atomix_scores_add (scores, 10, NULL);
  g_assert_cmpint (g_stat (dir, &info), ==, 0);
  g_assert_cmpint (info.st_mode & 0777, ==, 0700);
  g_assert_cmpint (g_stat (fixture->path, &info), ==, 0);
  g_assert_cmpint (info.st_mode & 0777, ==, 0600);

  g_assert_cmpint (g_chmod (fixture->path, 0644), ==, 0);
  g_assert_true (atomix_scores_set_user (scores, score, "Ada", NULL));
  g_assert_cmpint (g_stat (fixture->path, &info), ==, 0);
  g_assert_cmpint (info.st_mode & 0777, ==, 0600);

  g_assert_cmpint (g_chmod (fixture->path, 0644), ==, 0);
  atomix_scores_add (scores, 20, NULL);
  g_assert_cmpint (g_stat (fixture->path, &info), ==, 0);
  g_assert_cmpint (info.st_mode & 0777, ==, 0600);
}

/* a file that cannot be read whole is not replaced by the scores that are
 * known, and a name that is not UTF-8 is made one that can be shown */
static void test_odd_files (Fixture *fixture, gconstpointer data)
{
  g_autoptr (AtomixScores) scores = NULL;
  g_autoptr (GPtrArray) best = NULL;
  g_autoptr (GError) error = NULL;
  AtomixScore *score;

  write_scores (fixture, "120 1700000000 A\xff\n");
  scores = atomix_scores_new (fixture->path);
  best = atomix_scores_get_best (scores, 1);
  score = g_ptr_array_index (best, 0);
  g_assert_true (g_utf8_validate (score->user, -1, NULL));

  g_remove (fixture->path);
  g_assert_cmpint (mkfifo (fixture->path, 0600), ==, 0);
  g_assert_false (atomix_scores_set_user (scores, score, "Ada", &error));
  g_assert_error (error, G_IO_ERROR, G_IO_ERROR_NOT_REGULAR_FILE);
  g_clear_error (&error);
  atomix_scores_add (scores, 20, &error);
  g_assert_nonnull (error);
}

int main (int argc, char *argv[])
{
  g_test_init (&argc, &argv, G_TEST_OPTION_ISOLATE_DIRS, NULL);

#define ADD(path, func) \
  g_test_add (path, Fixture, NULL, fixture_set_up, func, fixture_tear_down)

  ADD ("/scores/no-file", test_no_file);
  ADD ("/scores/read", test_read);
  ADD ("/scores/malformed", test_malformed);
  ADD ("/scores/add", test_add);
  ADD ("/scores/is-best", test_is_best);
  ADD ("/scores/set-user", test_set_user);
  ADD ("/scores/set-user-shared", test_set_user_shared);
  ADD ("/scores/unfinished-line", test_unfinished_line);
  ADD ("/scores/private", test_private);
  ADD ("/scores/odd-files", test_odd_files);

  return g_test_run ();
}

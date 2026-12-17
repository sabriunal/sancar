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

/* The dialog of the best scores, in a window on a display of its own:
 * the scores it shows, and the name given to a new one. */

#include "config.h"

#include <string.h>
#include <glib/gstdio.h>

#include "scores-dialog.h"

typedef struct
{
  gchar *path;
  AtomixScores *scores;
  GtkWidget *window;
  AdwDialog *dialog;
  gboolean closed;
} Fixture;

static void fixture_set_up (Fixture *f, gconstpointer data)
{
  g_autofree gchar *dir = NULL;
  g_autoptr (GString) contents = g_string_new (NULL);
  guint n_scores = GPOINTER_TO_UINT (data);
  guint i;

  f->path = g_build_filename (g_get_tmp_dir (), "scores", "atomix", NULL);
  dir = g_path_get_dirname (f->path);
  g_assert_cmpint (g_mkdir_with_parents (dir, 0755), ==, 0);

  for (i = 0; i < n_scores; i++)
    g_string_append_printf (contents, "%u 1700000000 Player %u\n", 100 * (i + 1), i + 1);
  g_assert_true (g_file_set_contents (f->path, contents->str, contents->len, NULL));

  f->scores = atomix_scores_new (f->path);
  f->window = gtk_window_new ();
  gtk_window_set_default_size (GTK_WINDOW (f->window), 600, 700);
  gtk_window_present (GTK_WINDOW (f->window));
}

static void fixture_tear_down (Fixture *f, gconstpointer data)
{
  if (f->window != NULL)
    gtk_window_destroy (GTK_WINDOW (f->window));
  g_object_unref (f->scores);
  g_remove (f->path);
  g_free (f->path);
}

static void on_closed (AdwDialog *dialog, Fixture *f)
{
  f->closed = TRUE;
}

static void present (Fixture *f, AtomixScore *new_score)
{
  f->dialog = atomix_scores_dialog_new (f->scores, new_score);
  g_signal_connect (f->dialog, "closed", G_CALLBACK (on_closed), f);
  adw_dialog_present (f->dialog, f->window);

  while (g_main_context_iteration (NULL, FALSE))
    ;
}

/* the widgets of the given type in the dialog, in the order shown */
static void find_widgets (GtkWidget *widget, GType type, GPtrArray *found)
{
  GtkWidget *child;

  if (G_TYPE_CHECK_INSTANCE_TYPE (widget, type))
    g_ptr_array_add (found, widget);

  for (child = gtk_widget_get_first_child (widget); child != NULL; child = gtk_widget_get_next_sibling (child))
    find_widgets (child, type, found);
}

static GPtrArray *find (Fixture *f, GType type)
{
  GPtrArray *found = g_ptr_array_new ();

  find_widgets (GTK_WIDGET (f->dialog), type, found);
  return found;
}

static gchar *read_scores (Fixture *f)
{
  gchar *contents = NULL;

  g_assert_true (g_file_get_contents (f->path, &contents, NULL, NULL));
  return contents;
}

/* without scores, the dialog tells how to get some */
static void test_empty (Fixture *f, gconstpointer data)
{
  g_autoptr (GPtrArray) pages = NULL;
  g_autoptr (GPtrArray) rows = NULL;

  present (f, NULL);
  pages = find (f, ADW_TYPE_STATUS_PAGE);
  rows = find (f, GTK_TYPE_LIST_BOX_ROW);
  g_assert_cmpuint (pages->len, ==, 1);
  g_assert_cmpuint (rows->len, ==, 0);
}

/* the ten best scores are shown, without a name to give */
static void test_best (Fixture *f, gconstpointer data)
{
  g_autoptr (GPtrArray) rows = NULL;
  g_autoptr (GPtrArray) entries = NULL;

  present (f, NULL);
  rows = find (f, GTK_TYPE_LIST_BOX_ROW);
  entries = find (f, GTK_TYPE_ENTRY);
  g_assert_cmpuint (rows->len, ==, ATOMIX_SCORES_SHOWN);
  g_assert_cmpuint (entries->len, ==, 0);
}

/* the name given to a new best score is written, and entering it closes
 * the dialog */
static void test_name (Fixture *f, gconstpointer data)
{
  g_autoptr (GPtrArray) entries = NULL;
  g_autofree gchar *contents = NULL;
  g_autofree gchar *line = NULL;
  AtomixScore *score;

  score = atomix_scores_add (f->scores, 250, NULL);
  present (f, score);

  entries = find (f, GTK_TYPE_ENTRY);
  g_assert_cmpuint (entries->len, ==, 1);
  g_assert_cmpstr (gtk_editable_get_text (entries->pdata[0]), ==, g_get_real_name ());

  gtk_editable_set_text (entries->pdata[0], "Marie Curie");
  g_signal_emit_by_name (entries->pdata[0], "activate");
  while (!f->closed)
    g_main_context_iteration (NULL, TRUE);

  g_assert_cmpstr (score->user, ==, "Marie Curie");
  contents = read_scores (f);
  line = g_strdup_printf ("\n250 %" G_GINT64_FORMAT " Marie Curie\n", score->time);
  g_assert_nonnull (strstr (contents, line));
}

/* the name is written even if the window closes with the dialog open */
static void test_name_on_window_close (Fixture *f, gconstpointer data)
{
  g_autoptr (GPtrArray) entries = NULL;
  g_autofree gchar *contents = NULL;
  AtomixScore *score;

  score = atomix_scores_add (f->scores, 5000, NULL);
  present (f, score);

  entries = find (f, GTK_TYPE_ENTRY);
  g_assert_cmpuint (entries->len, ==, 1);
  gtk_editable_set_text (entries->pdata[0], "Ada");

  gtk_window_destroy (GTK_WINDOW (f->window));
  f->window = NULL;

  contents = read_scores (f);
  g_assert_true (g_str_has_suffix (contents, " Ada\n"));
}

int main (int argc, char *argv[])
{
  gtk_test_init (&argc, &argv, G_TEST_OPTION_ISOLATE_DIRS, NULL);
  adw_init ();

  /* the dialog closes at once */
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", FALSE, NULL);

#define ADD(path, n_scores, func) \
  g_test_add (path, Fixture, GUINT_TO_POINTER (n_scores), fixture_set_up, func, fixture_tear_down)

  ADD ("/scores-dialog/empty", 0, test_empty);
  ADD ("/scores-dialog/best", 12, test_best);
  ADD ("/scores-dialog/name", 3, test_name);
  ADD ("/scores-dialog/name-on-window-close", 12, test_name_on_window_close);

  return g_test_run ();
}

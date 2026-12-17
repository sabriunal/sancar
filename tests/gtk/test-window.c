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

#include "config.h"

#include "atomix-application.h"
#include "atomix-window.h"

/* The window of the GTK application and its shortcuts, on a display of
 * its own (see broadway-run.sh): the keys the shortcuts dialog tells of
 * are those of the application, and the actions they start do what
 * they tell, as tests/qt/test-window.cpp tests those of the Qt one. The
 * window opens narrow, as on a phone, where the statistics are in a
 * panel. */

static AtomixApplication *app;
static GtkWindow *window;

static gboolean on_timeout (gpointer data)
{
  *(gboolean *) data = TRUE;
  return G_SOURCE_REMOVE;
}

/* lets the main loop run until the condition holds */
#define WAIT_FOR(condition)                                             \
  G_STMT_START                                                          \
  {                                                                     \
    gboolean timed_out = FALSE;                                         \
    guint id = g_timeout_add_seconds (10, on_timeout, &timed_out);      \
                                                                        \
    while (!timed_out && !(condition))                                  \
      g_main_context_iteration (NULL, TRUE);                            \
    g_assert_true (condition);                                          \
    if (!timed_out)                                                     \
      g_source_remove (id);                                             \
  }                                                                     \
  G_STMT_END

static gboolean enabled (const gchar *action)
{
  return g_action_group_get_action_enabled (G_ACTION_GROUP (window), action);
}

static void activate (const gchar *action)
{
  g_assert_true (gtk_widget_activate_action (GTK_WIDGET (window), action, NULL));
}

/* the widget of a type in the window */
static GtkWidget *find_widget (GtkWidget *widget, GType type)
{
  if (G_TYPE_CHECK_INSTANCE_TYPE (widget, type))
    return widget;

  for (GtkWidget *child = gtk_widget_get_first_child (widget); child;
       child = gtk_widget_get_next_sibling (child))
    {
      GtkWidget *found = find_widget (child, type);

      if (found)
        return found;
    }

  return NULL;
}

/* a game is played, unpaused, as each test starts */
static void start_game (void)
{
  if (!enabled ("LevelSelect"))
    activate ("win.GamePause");
  if (!enabled ("GamePause"))
    activate ("win.GameNew");
  WAIT_FOR (enabled ("GamePause") && enabled ("LevelSelect"));
}

/* each key the shortcuts dialog tells of, but those of the board and F10,
 * which the main menu button takes, starts an action of the
 * application */
static void test_shortcuts (void)
{
  g_autoptr (GtkBuilder) builder =
    gtk_builder_new_from_resource (RESOURCE_PATH "/shortcuts-dialog.ui");
  g_autoptr (GSList) objects = gtk_builder_get_objects (builder);
  guint n_checked = 0;

  for (GSList *l = objects; l; l = l->next)
    {
      g_autofree gchar *accelerator = NULL;
      g_auto (GStrv) accels = NULL;

      if (!ADW_IS_SHORTCUTS_ITEM (l->data))
        continue;

      accelerator = g_strdup (adw_shortcuts_item_get_accelerator (l->data));
      accels = g_strsplit (accelerator, " ", -1);
      for (guint i = 0; accels[i]; i++)
        {
          guint key;
          GdkModifierType mods;
          g_autofree gchar *name = NULL;
          g_auto (GStrv) actions = NULL;

          g_assert_true (gtk_accelerator_parse (accels[i], &key, &mods));
          switch (key)
            {
            /* the keys of the board, and F10, which the main menu button
             * takes */
            case GDK_KEY_Left: case GDK_KEY_Right: case GDK_KEY_Up: case GDK_KEY_Down:
            case GDK_KEY_Tab: case GDK_KEY_ISO_Left_Tab: case GDK_KEY_Return:
            case GDK_KEY_space: case GDK_KEY_Escape: case GDK_KEY_F10:
              continue;
            default:
              break;
            }

          name = gtk_accelerator_name (key, mods);
          actions = gtk_application_get_actions_for_accel (GTK_APPLICATION (app), name);
          if (g_strv_length (actions) == 0)
            g_error ("the shortcut %s of the dialog starts no action", name);
          n_checked++;
        }
    }

  /* Ctrl+N, Ctrl+P, Pause, Ctrl+L, Ctrl+Z, Ctrl+Shift+Z, Ctrl+Y, F9, F11,
   * Ctrl+?, Shift+F1, Ctrl+W and Ctrl+Q */
  g_assert_cmpuint (n_checked, ==, 13);
}

/* Pause pauses the game and continues it, as Ctrl+P does */
static void test_pause (void)
{
  g_auto (GStrv) actions =
    gtk_application_get_actions_for_accel (GTK_APPLICATION (app), "Pause");

  g_assert_cmpstrv (actions, ((const gchar *[]) { "win.GamePause", NULL }));

  start_game ();
  activate ("win.GamePause");
  /* while the game is paused, no level is chosen */
  WAIT_FOR (!enabled ("LevelSelect"));
  activate ("win.GamePause");
  WAIT_FOR (enabled ("LevelSelect"));
}

/* F9 shows and hides the panel of the statistics on a narrow window */
static void test_statistics (void)
{
  g_auto (GStrv) actions =
    gtk_application_get_actions_for_accel (GTK_APPLICATION (app), "F9");
  AdwOverlaySplitView *split;

  g_assert_cmpstrv (actions, ((const gchar *[]) { "win.Statistics", NULL }));

  start_game ();
  split = ADW_OVERLAY_SPLIT_VIEW (find_widget (GTK_WIDGET (window), ADW_TYPE_OVERLAY_SPLIT_VIEW));
  g_assert_nonnull (split);
  WAIT_FOR (adw_overlay_split_view_get_collapsed (split));
  g_assert_false (adw_overlay_split_view_get_show_sidebar (split));

  activate ("win.Statistics");
  WAIT_FOR (adw_overlay_split_view_get_show_sidebar (split));
  activate ("win.Statistics");
  WAIT_FOR (!adw_overlay_split_view_get_show_sidebar (split));
}

/* Ctrl+W closes the window, and the game is saved, as when it is closed
 * otherwise; the last test, since the window does not come back */
static void test_close (void)
{
  g_auto (GStrv) actions =
    gtk_application_get_actions_for_accel (GTK_APPLICATION (app), "<Control>w");

  g_assert_cmpstrv (actions, ((const gchar *[]) { "window.close", NULL }));

  activate ("window.close");
  WAIT_FOR (gtk_application_get_windows (GTK_APPLICATION (app)) == NULL);
}

int main (int argc, char *argv[])
{
  g_autoptr (GSettings) settings = NULL;
  g_autoptr (GError) error = NULL;
  int result;

  g_test_init (&argc, &argv, NULL);

  /* the window opens as on a phone */
  settings = g_settings_new (APP_ID);
  g_settings_set_int (settings, "window-width", 360);
  g_settings_set_int (settings, "window-height", 640);

  app = atomix_application_new ();
  /* without a bus of D-Bus, the application is not unique */
  g_application_set_flags (G_APPLICATION (app), G_APPLICATION_NON_UNIQUE);
  g_assert_true (g_application_register (G_APPLICATION (app), NULL, &error));
  g_assert_no_error (error);
  g_application_activate (G_APPLICATION (app));
  window = gtk_application_get_active_window (GTK_APPLICATION (app));
  g_assert_true (ATOMIX_IS_WINDOW (window));
  WAIT_FOR (gtk_widget_get_mapped (GTK_WIDGET (window)));

  g_test_add_func ("/window/shortcuts", test_shortcuts);
  g_test_add_func ("/window/pause", test_pause);
  g_test_add_func ("/window/statistics", test_statistics);
  g_test_add_func ("/window/close", test_close);

  result = g_test_run ();

  g_application_quit (G_APPLICATION (app));
  g_clear_object (&app);

  return result;
}

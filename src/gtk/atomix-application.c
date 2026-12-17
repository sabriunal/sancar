/* Atomix -- a little puzzle game about atoms and molecules.
 * Copyright (C) 1999-2001 Jens Finke
 * Copyright (C) 2005 Guilherme de S. Pastore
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

#include <glib/gi18n.h>

#include "about.h"
#include "atomix-application.h"
#include "atomix-window.h"
#include "scores-dialog.h"
#include "theme-manager.h"

struct _AtomixApplication
{
  AdwApplication parent_instance;

  GtkWidget *mainwin;

  LevelManager *lm;
  ThemeManager *tm;
  Theme *theme;
  GSettings *settings;

  AtomixScores *scores;
};

G_DEFINE_FINAL_TYPE (AtomixApplication, atomix_application, ADW_TYPE_APPLICATION)

LevelManager *atomix_application_get_level_manager (AtomixApplication *app)
{
  g_return_val_if_fail (ATOMIX_IS_APPLICATION (app), NULL);

  return app->lm;
}

Theme *atomix_application_get_theme (AtomixApplication *app)
{
  g_return_val_if_fail (ATOMIX_IS_APPLICATION (app), NULL);

  return app->theme;
}

GSettings *atomix_application_get_settings (AtomixApplication *app)
{
  g_return_val_if_fail (ATOMIX_IS_APPLICATION (app), NULL);

  return app->settings;
}

/* ===============================================================

             Scores

-------------------------------------------------------------- */

/* Adds the score of a game that ended, and, if show_best, shows it with
 * the best ones if it is one of them, so that the player can give it a
 * name. */
void atomix_application_add_score (AtomixApplication *app, guint score, gboolean show_best)
{
  g_autoptr (GError) error = NULL;
  AtomixScore *added;

  g_return_if_fail (ATOMIX_IS_APPLICATION (app));

  added = atomix_scores_add (app->scores, score, &error);
  if (error != NULL)
    g_warning ("Couldn’t write the score: %s", error->message);

  if (show_best && app->mainwin != NULL &&
      atomix_scores_is_best (app->scores, added, ATOMIX_SCORES_SHOWN))
    adw_dialog_present (atomix_scores_dialog_new (app->scores, added), app->mainwin);
}

void atomix_application_show_scores (AtomixApplication *app)
{
  g_return_if_fail (ATOMIX_IS_APPLICATION (app));

  if (app->mainwin != NULL)
    adw_dialog_present (atomix_scores_dialog_new (app->scores, NULL), app->mainwin);
}

/* ===============================================================

             Themes

-------------------------------------------------------------- */

/* the theme that suits the style of the application: light or dark, and
 * with high contrast or not; high contrast is chosen in the menu, or asked
 * for by the system */
static const gchar *get_theme_name (AtomixApplication *app)
{
  AdwStyleManager *style_manager = adw_style_manager_get_default ();
  gboolean dark = adw_style_manager_get_dark (style_manager);
  gboolean high_contrast = adw_style_manager_get_high_contrast (style_manager) ||
                           g_settings_get_boolean (app->settings, "high-contrast");

  if (high_contrast)
    return dark ? "default-hc-dark" : "default-hc";

  return dark ? "default-dark" : "default";
}

/* the style chosen in the menu: the system's, light or dark */
static void apply_style (AtomixApplication *app)
{
  AdwStyleManager *style_manager = adw_style_manager_get_default ();
  g_autofree gchar *style = g_settings_get_string (app->settings, "style");
  AdwColorScheme scheme = ADW_COLOR_SCHEME_DEFAULT;

  if (g_strcmp0 (style, "light") == 0)
    scheme = ADW_COLOR_SCHEME_FORCE_LIGHT;
  else if (g_strcmp0 (style, "dark") == 0)
    scheme = ADW_COLOR_SCHEME_FORCE_DARK;

  /* the board follows through the dark property of the style manager */
  adw_style_manager_set_color_scheme (style_manager, scheme);
}

static void on_style_changed (AtomixApplication *app)
{
  Theme *theme = theme_manager_get_theme (app->tm, get_theme_name (app));

  if (theme == NULL)
    return;

  g_clear_object (&app->theme);
  app->theme = theme;

  if (app->mainwin != NULL)
    atomix_window_set_theme (ATOMIX_WINDOW (app->mainwin), app->theme);
}

/* ===============================================================

             Application actions

-------------------------------------------------------------- */

static void quit_cb (GSimpleAction *action, GVariant *variant, gpointer data)
{
  AtomixApplication *app = data;
  AdwDialog *dialog;

  if (app->mainwin == NULL)
    return;

  /* closing the window would only close the dialog on top of it, like
   * the scores shown at the end of a game: quitting closes both */
  while ((dialog = adw_application_window_get_visible_dialog (ADW_APPLICATION_WINDOW (app->mainwin))) != NULL)
    {
      adw_dialog_force_close (dialog);

      /* a dialog that does not close would make this loop endless */
      if (adw_application_window_get_visible_dialog (ADW_APPLICATION_WINDOW (app->mainwin)) == dialog)
        break;
    }

  gtk_window_close (GTK_WINDOW (app->mainwin));
}

static void about_cb (GSimpleAction *action, GVariant *variant, gpointer data)
{
  AtomixApplication *app = data;

  atomix_about_present (app->mainwin);
}

static const GActionEntry app_entries[] =
  {
    { "GameAbout", about_cb, NULL, NULL, NULL },
    { "GameQuit", quit_cb, NULL, NULL, NULL }
  };

/* ===============================================================

             Application

-------------------------------------------------------------- */

static gboolean on_close_request (GtkWindow *window, AtomixApplication *app)
{
  /* make sure the saved game is written before the application exits */
  g_settings_sync ();
  app->mainwin = NULL;

  return FALSE;
}

static void atomix_application_startup (GApplication *application)
{
  AtomixApplication *app = ATOMIX_APPLICATION (application);
  GtkApplication *gtk_app = GTK_APPLICATION (application);
  AdwStyleManager *style_manager;
  g_autoptr (GAction) style_action = NULL;
  g_autoptr (GAction) contrast_action = NULL;
  g_autofree gchar *scores_path = NULL;
  const char *new_game_accels[] = { "<Control>n", NULL };
  const char *pause_game_accels[] = { "<Control>p", "Pause", NULL };
  const char *select_level_accels[] = { "<Control>l", NULL };
  const char *undo_move_accels[] = { "<Control>z", NULL };
  const char *redo_move_accels[] = { "<Control><Shift>z", "<Control>y", NULL };
  const char *quit_accels[] = { "<Control>q", NULL };
  const char *about_accels[] = { "<Shift>F1", NULL };
  const char *fullscreen_accels[] = { "F11", NULL };
  const char *statistics_accels[] = { "F9", NULL };
  const char *close_accels[] = { "<Control>w", NULL };

  G_APPLICATION_CLASS (atomix_application_parent_class)->startup (application);

  gtk_window_set_default_icon_name (APP_ID);

  app->settings = g_settings_new (APP_ID);
  apply_style (app);

  scores_path = atomix_scores_get_user_path ();
  app->scores = atomix_scores_new (scores_path);

  app->tm = theme_manager_new ();
  theme_manager_init_themes (app->tm);
  app->theme = theme_manager_get_theme (app->tm, get_theme_name (app));
  if (app->theme == NULL)
    app->theme = theme_manager_get_theme (app->tm, "default");
  g_assert (app->theme != NULL);

  app->lm = level_manager_new ();
  level_manager_init_levels (app->lm);

  /* follow the light or dark style, and the high contrast setting */
  style_manager = adw_application_get_style_manager (ADW_APPLICATION (app));
  g_signal_connect_object (style_manager, "notify::dark",
                           G_CALLBACK (on_style_changed), app, G_CONNECT_SWAPPED);
  g_signal_connect_object (style_manager, "notify::high-contrast",
                           G_CALLBACK (on_style_changed), app, G_CONNECT_SWAPPED);

  /* the style and the contrast can be chosen in the menu as well */
  g_signal_connect_object (app->settings, "changed::style",
                           G_CALLBACK (apply_style), app, G_CONNECT_SWAPPED);
  g_signal_connect_object (app->settings, "changed::high-contrast",
                           G_CALLBACK (on_style_changed), app, G_CONNECT_SWAPPED);
  style_action = g_settings_create_action (app->settings, "style");
  g_action_map_add_action (G_ACTION_MAP (app), style_action);
  contrast_action = g_settings_create_action (app->settings, "high-contrast");
  g_action_map_add_action (G_ACTION_MAP (app), contrast_action);

  g_action_map_add_action_entries (G_ACTION_MAP (app), app_entries,
                                   G_N_ELEMENTS (app_entries), app);

  gtk_application_set_accels_for_action (gtk_app, "win.GameNew", new_game_accels);
  gtk_application_set_accels_for_action (gtk_app, "win.GamePause", pause_game_accels);
  gtk_application_set_accels_for_action (gtk_app, "win.LevelSelect", select_level_accels);
  gtk_application_set_accels_for_action (gtk_app, "win.GameUndo", undo_move_accels);
  gtk_application_set_accels_for_action (gtk_app, "win.GameRedo", redo_move_accels);
  gtk_application_set_accels_for_action (gtk_app, "app.GameQuit", quit_accels);
  gtk_application_set_accels_for_action (gtk_app, "app.GameAbout", about_accels);
  gtk_application_set_accels_for_action (gtk_app, "win.Fullscreen", fullscreen_accels);
  gtk_application_set_accels_for_action (gtk_app, "win.Statistics", statistics_accels);
  /* the window closes as the application quits: there is one */
  gtk_application_set_accels_for_action (gtk_app, "window.close", close_accels);
}

static void atomix_application_activate (GApplication *application)
{
  AtomixApplication *app = ATOMIX_APPLICATION (application);

  if (app->mainwin == NULL)
    {
      app->mainwin = GTK_WIDGET (atomix_window_new (app));
      g_signal_connect_after (app->mainwin, "close-request",
                              G_CALLBACK (on_close_request), app);
    }

  gtk_window_present (GTK_WINDOW (app->mainwin));
}

static void atomix_application_shutdown (GApplication *application)
{
  AtomixApplication *app = ATOMIX_APPLICATION (application);

  g_clear_object (&app->scores);
  g_clear_object (&app->lm);
  g_clear_object (&app->theme);
  g_clear_object (&app->tm);
  g_clear_object (&app->settings);

  G_APPLICATION_CLASS (atomix_application_parent_class)->shutdown (application);
}

static void atomix_application_class_init (AtomixApplicationClass *klass)
{
  GApplicationClass *application_class = G_APPLICATION_CLASS (klass);

  application_class->startup = atomix_application_startup;
  application_class->activate = atomix_application_activate;
  application_class->shutdown = atomix_application_shutdown;
}

static void atomix_application_init (AtomixApplication *app)
{
}

AtomixApplication *atomix_application_new (void)
{
  return g_object_new (ATOMIX_TYPE_APPLICATION,
                       "application-id", APP_ID,
                       "flags", G_APPLICATION_DEFAULT_FLAGS,
                       "resource-base-path", RESOURCE_PATH,
                       NULL);
}

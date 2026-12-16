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
#include <libgnome-games-support.h>

#include "atomix-application.h"
#include "atomix-window.h"
#include "theme-manager.h"

/* how long the application waits for the scores to be written when it
 * closes, so that it does not hang if writing never ends */
#define SCORE_WRITE_TIMEOUT 5	/* seconds */

struct _AtomixApplication
{
  AdwApplication parent_instance;

  GtkWidget *mainwin;

  LevelManager *lm;
  ThemeManager *tm;
  Theme *theme;
  GSettings *settings;

  GamesScoresContext *high_scores;
  GamesScoresCategory *current_category;
  guint pending_scores;		/* scores being written */
  guint score_timeout_id;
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

/* the scores library takes the category it is given: it gets a
 * reference of its own */
static GamesScoresCategory *get_scores_category (const gchar *category_key, void *user_data)
{
  AtomixApplication *app = user_data;

  return g_object_ref (app->current_category);
}

/* The application keeps running, even without a window, while a score is
 * written: otherwise closing it right after a game would lose the score. */
static void hold_for_score (AtomixApplication *app)
{
  app->pending_scores++;
  g_application_hold (G_APPLICATION (app));
}

static void release_for_scores (AtomixApplication *app, guint n_scores)
{
  n_scores = MIN (n_scores, app->pending_scores);
  app->pending_scores -= n_scores;

  for (; n_scores > 0; n_scores--)
    g_application_release (G_APPLICATION (app));

  if (app->pending_scores == 0 && app->score_timeout_id != 0)
    {
      g_source_remove (app->score_timeout_id);
      app->score_timeout_id = 0;
    }
}

static gboolean on_score_write_timeout (gpointer data)
{
  AtomixApplication *app = data;

  app->score_timeout_id = 0;

  g_warning ("Writing the scores did not finish in %d seconds; quitting without them",
             SCORE_WRITE_TIMEOUT);
  release_for_scores (app, app->pending_scores);

  return G_SOURCE_REMOVE;
}

/* called when the window closes: from now on, the scores have a limited
 * time to be written */
static void wait_for_scores (AtomixApplication *app)
{
  if (app->pending_scores > 0 && app->score_timeout_id == 0)
    app->score_timeout_id = g_timeout_add_seconds (SCORE_WRITE_TIMEOUT,
                                                   on_score_write_timeout, app);
}

static void add_score_cb (GObject *source_object, GAsyncResult *res, gpointer user_data)
{
  AtomixApplication *app = user_data;
  GamesScoresContext *context = GAMES_SCORES_CONTEXT (source_object);
  GError *error = NULL;

  games_scores_context_add_score_finish (context, res, &error);
  if (error != NULL)
    {
      g_warning ("Failed to add score: %s", error->message);
      g_error_free (error);
    }

  release_for_scores (app, 1);
  g_object_unref (app);
}

void atomix_application_add_score (AtomixApplication *app, guint score)
{
  g_return_if_fail (ATOMIX_IS_APPLICATION (app));

  if (app->high_scores == NULL)
    return;

  hold_for_score (app);
  games_scores_context_add_score (app->high_scores, score, app->current_category,
                                  NULL, add_score_cb, g_object_ref (app));
}

void atomix_application_show_scores (AtomixApplication *app)
{
  g_return_if_fail (ATOMIX_IS_APPLICATION (app));

  if (app->high_scores != NULL)
    games_scores_context_present_dialog (app->high_scores);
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
  const char *authors[] =
    {
      "Guilherme de S. Pastore <gpastore@gnome.org>",
      "Jens Finke <jens@triq.net>",
      "Robert Roth <robert.roth.off@gmail.com>",
      "Sabri Ünal",
      NULL
    };

  const char *artists[] =
    {
      "Jakub Steiner <jimmac@ximian.com>",
      NULL
    };

  const char *atomix_authors[] =
    {
      "Jens Finke",
      "Guilherme de S. Pastore",
      "Robert Roth",
      NULL
    };

  const char *porters[] =
    {
      "Sabri Ünal",
      "Claude Code (Claude Opus 5.5) https://claude.com/claude-code",
      NULL
    };

  /* Translators: the improvements made with Claude Code, listed in the
   * About dialog */
  const char *improvements[] =
    {
      N_("Made with the Claude Opus 5.5 model"),
      N_("Port to GTK 4 and libadwaita"),
      N_("A layout for phones, with atoms pushed by a swipe"),
      N_("Light, dark and high contrast styles"),
      N_("Sharp SVG tiles, and a board that grows with the window"),
      N_("Practice of any level, with hints"),
      N_("Saved games that can be continued"),
      N_("Statistics in a side panel"),
      N_("A new icon and logo"),
      NULL
    };

  AdwDialog *about = adw_about_dialog_new ();
  g_autofree gchar *comments = g_strdup_printf ("%s\n\n%s\n\n%s",
                                                _("A puzzle game about atoms and molecules"),
                                                _("Sancar is a fork of GNOME Atomix, ported to GTK 4 and libadwaita. It is not an official GNOME application."),
                                                _("Named in honor of Aziz Sancar, who shared the 2015 Nobel Prize in Chemistry for his studies of DNA repair."));
  const char *translated[G_N_ELEMENTS (improvements)];
  guint i;

  for (i = 0; i < G_N_ELEMENTS (improvements); i++)
    translated[i] = improvements[i] != NULL ? _(improvements[i]) : NULL;

  adw_about_dialog_set_application_name (ADW_ABOUT_DIALOG (about), _("Sancar"));
  adw_about_dialog_set_application_icon (ADW_ABOUT_DIALOG (about), APP_ID);
  adw_about_dialog_set_developer_name (ADW_ABOUT_DIALOG (about), "Sabri Ünal");
  adw_about_dialog_set_version (ADW_ABOUT_DIALOG (about), VERSION);
  adw_about_dialog_set_comments (ADW_ABOUT_DIALOG (about), comments);
  adw_about_dialog_set_website (ADW_ABOUT_DIALOG (about), PACKAGE_URL);
  adw_about_dialog_set_issue_url (ADW_ABOUT_DIALOG (about), PACKAGE_URL "/issues");
  adw_about_dialog_set_license_type (ADW_ABOUT_DIALOG (about), GTK_LICENSE_GPL_2_0);
  adw_about_dialog_set_copyright (ADW_ABOUT_DIALOG (about),
                                  "© 1999–2005 Jens Finke, Guilherme de S. Pastore\n"
                                  "© 2026 Sabri Ünal");
  adw_about_dialog_set_developers (ADW_ABOUT_DIALOG (about), authors);
  adw_about_dialog_set_artists (ADW_ABOUT_DIALOG (about), artists);
  adw_about_dialog_set_translator_credits (ADW_ABOUT_DIALOG (about), _("translator-credits"));

  /* where the game comes from */
  adw_about_dialog_add_link (ADW_ABOUT_DIALOG (about), _("GNOME Atomix"),
                             "https://gitlab.gnome.org/GNOME/atomix");
  adw_about_dialog_add_credit_section (ADW_ABOUT_DIALOG (about), _("GNOME Atomix by"),
                                       atomix_authors);
  adw_about_dialog_add_credit_section (ADW_ABOUT_DIALOG (about), _("Ported to GTK 4 by"),
                                       porters);
  adw_about_dialog_add_acknowledgement_section (ADW_ABOUT_DIALOG (about),
                                                _("Improvements with Claude Code"),
                                                translated);

  adw_about_dialog_add_legal_section (ADW_ABOUT_DIALOG (about), _("GNOME Atomix"),
                                      "© 1999–2005 Jens Finke, Guilherme de S. Pastore",
                                      GTK_LICENSE_GPL_2_0, NULL);
  adw_about_dialog_add_legal_section (ADW_ABOUT_DIALOG (about), "libgnome-games-support",
                                      "© The libgnome-games-support authors",
                                      GTK_LICENSE_LGPL_3_0, NULL);
  adw_dialog_present (about, app->mainwin);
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
  wait_for_scores (app);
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
  const char *new_game_accels[] = { "<Control>n", NULL };
  const char *pause_game_accels[] = { "<Control>p", NULL };
  const char *select_level_accels[] = { "<Control>l", NULL };
  const char *undo_move_accels[] = { "<Control>z", NULL };
  const char *redo_move_accels[] = { "<Control><Shift>z", "<Control>y", NULL };
  const char *quit_accels[] = { "<Control>q", NULL };
  const char *hint_accels[] = { "<Control>h", NULL };
  const char *about_accels[] = { "<Shift>F1", NULL };
  const char *fullscreen_accels[] = { "F11", NULL };

  G_APPLICATION_CLASS (atomix_application_parent_class)->startup (application);

  gtk_window_set_default_icon_name (APP_ID);

  app->settings = g_settings_new (APP_ID);
  apply_style (app);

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
  gtk_application_set_accels_for_action (gtk_app, "win.GameHint", hint_accels);
  gtk_application_set_accels_for_action (gtk_app, "app.GameQuit", quit_accels);
  gtk_application_set_accels_for_action (gtk_app, "app.GameAbout", about_accels);
  gtk_application_set_accels_for_action (gtk_app, "win.Fullscreen", fullscreen_accels);
}

static void atomix_application_activate (GApplication *application)
{
  AtomixApplication *app = ATOMIX_APPLICATION (application);

  if (app->mainwin == NULL)
    {
      app->mainwin = GTK_WIDGET (atomix_window_new (app));
      g_signal_connect_after (app->mainwin, "close-request",
                              G_CALLBACK (on_close_request), app);

      g_clear_object (&app->high_scores);
      g_clear_object (&app->current_category);
      app->current_category = games_scores_category_new ("atomix", "");
      app->high_scores = games_scores_context_new ("sancar", "Best scores",
                                                   GTK_WINDOW (app->mainwin),
                                                   get_scores_category, app,
                                                   GAMES_SCORES_STYLE_POINTS_GREATER_IS_BETTER,
                                                   APP_ID);
    }

  gtk_window_present (GTK_WINDOW (app->mainwin));
}

static void atomix_application_shutdown (GApplication *application)
{
  AtomixApplication *app = ATOMIX_APPLICATION (application);

  g_clear_handle_id (&app->score_timeout_id, g_source_remove);
  g_clear_object (&app->high_scores);
  g_clear_object (&app->current_category);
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

/* Atomix -- a little puzzle game about atoms and molecules.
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

#include "atomix-application.h"
#include "atomix-window.h"
#include "clock.h"
#include "level.h"
#include "level-dialog.h"
#include "play-area.h"
#include "scale-bin.h"

/* the height at the top of the screen that shows the header bar in
 * fullscreen */
#define HEADER_REVEAL_HEIGHT 6

struct _AtomixWindow
{
  AdwApplicationWindow parent_instance;

  AtomixGame *game;
  AtomixPlayArea *play_area;    /* the board, the goal and the clock */
  GSettings *settings;
  gboolean practice_chosen;     /* while a level is chosen to practice */

  /* from the template */
  AdwToolbarView *toolbar_view;
  GtkWidget *headerbar;
  GtkWidget *bottom_bar;
  GtkWidget *bottom_pause_button;
  GtkWidget *menu_button;
  AdwToastOverlay *toast_overlay;
  GtkWidget *game_fixed;
  GtkWidget *game_overlay;
  GtkWidget *game_scale_bin;
  GtkWidget *paused_label;
  GtkWidget *idle_card;
  GtkWidget *idle_label;
  GtkWidget *tips_label;
  GtkWidget *resume_box;
  GtkWidget *resume_level;
  GtkWidget *resume_molecule;
  GtkWidget *resume_score;
  GtkWidget *resume_time;
  GtkWidget *continue_button;
  GtkWidget *new_game_button;
  GtkWidget *level_value;
  GtkWidget *molecule_value;
  GtkWidget *formula_value;
  GtkWidget *score_value;
  GtkWidget *clock;
  GtkWidget *preview_fixed;
  GtkWidget *preview_scale_bin;
  AdwOverlaySplitView *split_view;
  GtkWidget *content_box;
  GtkWidget *sidebar;

#ifdef SANCAR_DEBUG
  /* tells the size of the window, in a debug build */
  GtkWidget *size_title;
  guint size_source;
#endif
};

G_DEFINE_FINAL_TYPE (AtomixWindow, atomix_window, ADW_TYPE_APPLICATION_WINDOW)

static AtomixApplication *get_application (AtomixWindow *self)
{
  return ATOMIX_APPLICATION (gtk_window_get_application (GTK_WINDOW (self)));
}

static void update_actions (AtomixWindow *self);
static void update_statistics (AtomixWindow *self);
static void update_sidebar (AtomixWindow *self);

static void enable_action (AtomixWindow *self, const gchar *name, gboolean enabled)
{
  GAction *action = g_action_map_lookup_action (G_ACTION_MAP (self), name);

  g_simple_action_set_enabled (G_SIMPLE_ACTION (action), enabled);
}

/* the keys go to the board after the game changes */
static void focus_board (AtomixWindow *self)
{
  gtk_widget_grab_focus (self->game_fixed);
}

/* ===============================================================

             Actions

-------------------------------------------------------------- */

static void game_new_cb (GSimpleAction *action, GVariant *parameter, gpointer data)
{
  AtomixWindow *self = data;

  atomix_game_start (self->game);
  focus_board (self);
}

static void game_resume_cb (GSimpleAction *action, GVariant *parameter, gpointer data)
{
  AtomixWindow *self = data;

  atomix_game_resume (self->game);
  focus_board (self);
}

static void game_end_cb (GSimpleAction *action, GVariant *parameter, gpointer data)
{
  AtomixWindow *self = data;

  atomix_game_end (self->game);
  focus_board (self);
}

static void level_reset_cb (GSimpleAction *action, GVariant *parameter, gpointer data)
{
  AtomixWindow *self = data;

  atomix_game_restart_level (self->game);
  focus_board (self);
}

static void game_pause_cb (GSimpleAction *action, GVariant *parameter, gpointer data)
{
  AtomixWindow *self = data;

  atomix_game_toggle_pause (self->game);
  focus_board (self);
}

static void game_undo_cb (GSimpleAction *action, GVariant *parameter, gpointer data)
{
  AtomixWindow *self = data;

  atomix_game_undo (self->game);
  focus_board (self);
}

static void game_redo_cb (GSimpleAction *action, GVariant *parameter, gpointer data)
{
  AtomixWindow *self = data;

  atomix_game_redo (self->game);
  focus_board (self);
}

static void game_scores_cb (GSimpleAction *action, GVariant *parameter, gpointer data)
{
  AtomixWindow *self = data;

  atomix_application_show_scores (get_application (self));
}

static void fullscreen_cb (GSimpleAction *action, GVariant *state, gpointer data)
{
  AtomixWindow *self = data;

  if (g_variant_get_boolean (state))
    gtk_window_fullscreen (GTK_WINDOW (self));
  else
    gtk_window_unfullscreen (GTK_WINDOW (self));
}

/* ---------------------------------------------------------------- level list */

static void on_level_chosen (AtomixLevelDialog *dialog, guint index, AtomixWindow *self)
{
  /* a scored game being played ends first */
  self->practice_chosen = TRUE;
  atomix_game_practice (self->game, index);
  self->practice_chosen = FALSE;
  focus_board (self);
}

static void level_select_cb (GSimpleAction *action, GVariant *parameter, gpointer data)
{
  AtomixWindow *self = data;
  LevelManager *lm = atomix_application_get_level_manager (get_application (self));
  AdwDialog *dialog = atomix_level_dialog_new (self->game, lm);

  g_signal_connect (dialog, "level-chosen", G_CALLBACK (on_level_chosen), self);
  adw_dialog_present (dialog, GTK_WIDGET (self));
}

static const GActionEntry win_entries[] =
  {
    { "GameNew", game_new_cb, NULL, NULL, NULL },
    { "GameResume", game_resume_cb, NULL, NULL, NULL },
    { "GameEnd", game_end_cb, NULL, NULL, NULL },
    { "LevelSelect", level_select_cb, NULL, NULL, NULL },
    { "LevelReset", level_reset_cb, NULL, NULL, NULL },
    { "GameUndo", game_undo_cb, NULL, NULL, NULL },
    { "GameRedo", game_redo_cb, NULL, NULL, NULL },
    { "GamePause", game_pause_cb, NULL, NULL, NULL },
    { "GameScores", game_scores_cb, NULL, NULL, NULL },
    { "Fullscreen", NULL, NULL, "false", fullscreen_cb },
  };

/* ===============================================================

             Showing the game

-------------------------------------------------------------- */

static void update_actions (AtomixWindow *self)
{
  GameState state = atomix_game_get_state (self->game);
  gboolean running = state != GAME_STATE_NOT_RUNNING;
  gboolean playing = state == GAME_STATE_RUNNING || state == GAME_STATE_RUNNING_UNMOVED;
  gboolean celebrating = atomix_game_is_celebrating (self->game);
  gint saved_level = atomix_game_get_saved_level (self->game);
  gboolean can_resume = !running && saved_level >= 0;
  const gchar *pause_icon;

  enable_action (self, "GameNew", !running);
  enable_action (self, "GameEnd", running);
  enable_action (self, "LevelSelect", state != GAME_STATE_PAUSED);
  enable_action (self, "LevelReset", state == GAME_STATE_RUNNING && !celebrating);
  enable_action (self, "GameUndo", atomix_game_can_undo (self->game));
  enable_action (self, "GameRedo", atomix_game_can_redo (self->game));
  enable_action (self, "GamePause", (playing && !celebrating) || state == GAME_STATE_PAUSED);
  enable_action (self, "GameResume", can_resume);

  /* on a narrow window the moves are controlled from the bottom bar
   * while a game is played; otherwise from the main menu and with the
   * shortcuts */
  gtk_action_bar_set_revealed (GTK_ACTION_BAR (self->bottom_bar), running);

  /* While no game is played the board is hidden, and the card with the
   * saved game and the buttons to continue it or to start a new game
   * takes its place. The board would only show the logo then, which is
   * kept for a later use: with the board shown, it may be smaller, to
   * leave room for the card beside it on a small screen. */
  gtk_widget_set_visible (self->game_scale_bin, running);
  atomix_scale_bin_set_min_scale (ATOMIX_SCALE_BIN (self->game_scale_bin),
                                  running ? 0.375 : 0.2);
  update_sidebar (self);

  pause_icon = state == GAME_STATE_PAUSED ? "sancar-play-symbolic"
                                          : "sancar-pause-symbolic";
  gtk_button_set_icon_name (GTK_BUTTON (self->bottom_pause_button), pause_icon);
  gtk_widget_set_visible (self->paused_label, state == GAME_STATE_PAUSED);
}

/* The sidebar has the statistics of the game played: next to the board
 * while a game is played, and hidden otherwise. Collapsed into a panel,
 * it is shown with the button of the bottom bar. */
static void update_sidebar (AtomixWindow *self)
{
  gboolean running = atomix_game_get_state (self->game) != GAME_STATE_NOT_RUNNING;

  if (!adw_overlay_split_view_get_collapsed (self->split_view))
    adw_overlay_split_view_set_show_sidebar (self->split_view, running);
  else if (!running)
    adw_overlay_split_view_set_show_sidebar (self->split_view, FALSE);
}

/* While no game is played the card in place of the board tells what can
 * be done; with a saved game, it shows where the game continues, so that
 * it is known before the game is continued. The button to continue it
 * comes first, above the one to start a new game; without a saved game,
 * starting a new game is what is suggested. */
static void update_idle_card (AtomixWindow *self)
{
  GString *idle = g_string_new (NULL);
  gint saved_level = atomix_game_get_saved_level (self->game);
  guint last_score;

  if (atomix_game_get_last_score (self->game, &last_score))
    /* Translators: shown while no game is played */
    g_string_append_printf (idle, ngettext ("The last game ended with %u point.",
                                            "The last game ended with %u points.",
                                            last_score),
                            last_score);
  else if (saved_level < 0)
    /* Translators: shown while no game is played */
    g_string_append (idle, _("Start a new game, or choose a level to practice."));

  gtk_label_set_text (GTK_LABEL (self->idle_label), idle->str);
  gtk_widget_set_visible (self->idle_label, idle->len > 0);
  g_string_free (idle, TRUE);

  gtk_widget_set_visible (self->tips_label, saved_level < 0);
  gtk_widget_set_visible (self->resume_box, saved_level >= 0);
  gtk_widget_set_visible (self->continue_button, saved_level >= 0);
  if (saved_level >= 0)
    gtk_widget_remove_css_class (self->new_game_button, "suggested-action");
  else
    gtk_widget_add_css_class (self->new_game_button, "suggested-action");
  if (saved_level >= 0)
    {
      LevelManager *lm = atomix_application_get_level_manager (get_application (self));
      g_autoptr (Level) level = level_manager_get_level (lm, saved_level);
      gint seconds = MAX (g_settings_get_int (self->settings, "saved-time"), 0);
      gchar *text;

      text = g_strdup_printf ("%d", saved_level + 1);
      gtk_label_set_text (GTK_LABEL (self->resume_level), text);
      g_free (text);

      gtk_label_set_text (GTK_LABEL (self->resume_molecule),
                          level != NULL ? _(level_get_name (level)) : "");

      text = g_strdup_printf ("%u", atomix_game_get_saved_score (self->game));
      gtk_label_set_text (GTK_LABEL (self->resume_score), text);
      g_free (text);

      text = g_strdup_printf ("%02d:%02d", seconds / 60, seconds % 60);
      gtk_label_set_text (GTK_LABEL (self->resume_time), text);
      g_free (text);
    }
}

static void update_statistics (AtomixWindow *self)
{
  Level *level = atomix_game_get_level (self->game);
  gchar *text;

  if (atomix_game_get_state (self->game) == GAME_STATE_NOT_RUNNING || level == NULL)
    {
      update_idle_card (self);
      gtk_widget_set_visible (self->idle_card, TRUE);
      return;
    }

  gtk_widget_set_visible (self->idle_card, FALSE);

  text = g_strdup_printf ("%d", atomix_game_get_level_number (self->game));
  gtk_label_set_text (GTK_LABEL (self->level_value), text);
  g_free (text);

  gtk_label_set_text (GTK_LABEL (self->molecule_value), _(level_get_name (level)));
  gtk_label_set_markup (GTK_LABEL (self->formula_value), level_get_formula (level));

  if (atomix_game_is_practice (self->game))
    /* Translators: shown as the score of a practice game, which earns
     * no points */
    gtk_label_set_text (GTK_LABEL (self->score_value), _("Practice"));
  else
    {
      text = g_strdup_printf ("%u", atomix_game_get_score (self->game));
      gtk_label_set_text (GTK_LABEL (self->score_value), text);
      g_free (text);
    }
}

/* In fullscreen the header bar hides while a level is played, and shows
 * when the pointer reaches the top of the screen. While no game is
 * played it stays. */
static gboolean header_may_hide (AtomixWindow *self)
{
  return gtk_window_is_fullscreen (GTK_WINDOW (self)) && self->game != NULL &&
         atomix_game_get_state (self->game) != GAME_STATE_NOT_RUNNING;
}

static void on_game_changed (AtomixGame *game, AtomixWindow *self)
{
  update_actions (self);
  update_statistics (self);

  if (!header_may_hide (self))
    adw_toolbar_view_set_reveal_top_bars (self->toolbar_view, TRUE);
}

/* tells the player how the level went, while the next one starts */
static void on_level_finished (AtomixGame *game, const gchar *name, gint seconds,
                               guint points, gboolean practice, gboolean new_best,
                               AtomixWindow *self)
{
  g_autofree gchar *time = g_strdup_printf ("%d:%02d", seconds / 60, seconds % 60);
  g_autofree gchar *title = NULL;
  AdwToast *toast;

  if (practice)
    /* Translators: shown when a practice level is finished: the molecule's
     * name and the time it took (minutes:seconds) */
    title = g_strdup_printf (_("%s built in %s"), _(name), time);
  else
    /* Translators: shown when a level is finished: the molecule's name, the
     * time it took (minutes:seconds) and the points earned */
    title = g_strdup_printf (ngettext ("%s built in %s: %u point",
                                       "%s built in %s: %u points", points),
                             _(name), time, points);

  if (new_best)
    {
      /* Translators: added to the message shown when a level is finished
       * faster than ever before; %s is that message */
      gchar *text = g_strdup_printf (_("%s, a new best time"), title);

      g_free (title);
      title = text;
    }

  toast = adw_toast_new (title);
  adw_toast_set_timeout (toast, 3);
  adw_toast_overlay_add_toast (self->toast_overlay, toast);
}

static void on_all_levels_finished (AtomixGame *game, guint score, AtomixWindow *self)
{
  AdwDialog *dialog;
  g_autofree gchar *body = NULL;

  dialog = adw_alert_dialog_new (_("Congratulations! You have finished all Sancar levels."), NULL);
  body = g_strdup_printf (_("Your score is %u."), score);
  adw_alert_dialog_set_body (ADW_ALERT_DIALOG (dialog), body);
  adw_alert_dialog_add_response (ADW_ALERT_DIALOG (dialog), "close", _("_Close"));
  adw_dialog_present (dialog, GTK_WIDGET (self));
}

static void on_game_ended (AtomixGame *game, guint score, AtomixWindow *self)
{
  AtomixApplication *app = get_application (self);

  /* the window may have left the application when it closes */
  if (score == 0 || app == NULL)
    return;

  /* The game ended because a level was chosen to practice, which the
   * level list told: the score is told, and the best scores are shown
   * only if asked for, not over the level chosen. */
  if (self->practice_chosen)
    {
      g_autofree gchar *title = g_strdup_printf (ngettext ("The last game ended with %u point.",
                                                           "The last game ended with %u points.",
                                                           score),
                                                 score);
      AdwToast *toast = adw_toast_new (title);

      atomix_application_add_score (app, score, FALSE);
      adw_toast_set_button_label (toast, _("_Scores"));
      adw_toast_set_action_name (toast, "win.GameScores");
      adw_toast_set_timeout (toast, 5);
      adw_toast_overlay_add_toast (self->toast_overlay, toast);
      return;
    }

  atomix_application_add_score (app, score, TRUE);
}

static void on_time_up (AtomixGame *game, AtomixWindow *self)
{
  adw_toast_overlay_add_toast (self->toast_overlay,
                               adw_toast_new (_("Time is up: this level earns no points")));
}

/* ===============================================================

             Fullscreen

-------------------------------------------------------------- */

/* keeps the action in step when the window leaves or enters fullscreen
 * some other way, for example through the window manager */
/* The molecule to build stays in sight: below the statistics in the
 * sidebar, or beside the board when the sidebar is collapsed into a panel
 * that is shown only on demand. */
static void on_split_view_collapsed (AtomixWindow *self)
{
  gboolean collapsed = adw_overlay_split_view_get_collapsed (self->split_view);
  GtkWidget *parent = gtk_widget_get_parent (self->preview_scale_bin);
  GtkWidget *new_parent = collapsed ? self->content_box : self->sidebar;

  if (parent == new_parent)
    return;

  g_object_ref (self->preview_scale_bin);
  gtk_box_remove (GTK_BOX (parent), self->preview_scale_bin);
  gtk_box_append (GTK_BOX (new_parent), self->preview_scale_bin);
  g_object_unref (self->preview_scale_bin);

  /* in the sidebar it is at the top, under the statistics; beside the
   * board it is centred on it */
  gtk_widget_set_valign (self->preview_scale_bin, collapsed ? GTK_ALIGN_CENTER : GTK_ALIGN_START);
  gtk_widget_set_halign (self->preview_scale_bin, collapsed ? GTK_ALIGN_CENTER : GTK_ALIGN_FILL);
  gtk_widget_set_vexpand (self->preview_scale_bin, !collapsed);
  gtk_widget_set_margin_top (self->preview_scale_bin, collapsed ? 0 : 12);

  if (self->game != NULL)
    update_sidebar (self);
}

static void on_fullscreened_changed (AtomixWindow *self)
{
  GAction *action = g_action_map_lookup_action (G_ACTION_MAP (self), "Fullscreen");
  gboolean fullscreened = gtk_window_is_fullscreen (GTK_WINDOW (self));

  g_simple_action_set_state (G_SIMPLE_ACTION (action), g_variant_new_boolean (fullscreened));

  /* in fullscreen the header bar hides, and shows when the pointer
   * reaches the top of the screen; the content keeps its size meanwhile */
  adw_toolbar_view_set_extend_content_to_top_edge (self->toolbar_view, fullscreened);
  /* over the content, the header bar needs a background of its own */
  adw_toolbar_view_set_top_bar_style (self->toolbar_view,
                                      fullscreened ? ADW_TOOLBAR_RAISED : ADW_TOOLBAR_FLAT);
  adw_toolbar_view_set_reveal_top_bars (self->toolbar_view, !header_may_hide (self));
}

static void on_pointer_motion (GtkEventControllerMotion *controller,
                               gdouble x, gdouble y, AtomixWindow *self)
{
  gboolean revealed;

  if (!header_may_hide (self))
    return;

  revealed = adw_toolbar_view_get_reveal_top_bars (self->toolbar_view);

  if (!revealed && y <= HEADER_REVEAL_HEIGHT)
    adw_toolbar_view_set_reveal_top_bars (self->toolbar_view, TRUE);
  else if (revealed && y > gtk_widget_get_height (self->headerbar) &&
           !gtk_menu_button_get_active (GTK_MENU_BUTTON (self->menu_button)))
    adw_toolbar_view_set_reveal_top_bars (self->toolbar_view, FALSE);
}

/* the main menu needs the header bar, for example when it is opened with F10 */
static void on_menu_active_changed (AtomixWindow *self)
{
  if (gtk_menu_button_get_active (GTK_MENU_BUTTON (self->menu_button)))
    adw_toolbar_view_set_reveal_top_bars (self->toolbar_view, TRUE);
}

/* ===============================================================

             The size of the window, in a debug build

-------------------------------------------------------------- */

#ifdef SANCAR_DEBUG

/* In a debug build the header bar tells the size of the window, its
 * ratio of width to height and the layout chosen for it, so that a size
 * with a problem in the layout can be told: "desktop", or "mobile" with
 * the molecule below the board (↓) or beside it (→). The size is also
 * written on the standard error when it changes. */

static gboolean show_size (gpointer data)
{
  AtomixWindow *self = data;
  gint width = gtk_widget_get_width (GTK_WIDGET (self));
  gint height = gtk_widget_get_height (GTK_WIDGET (self));
  const gchar *layout;
  gchar *text;

  self->size_source = 0;
  if (width <= 0 || height <= 0)
    return G_SOURCE_REMOVE;

  if (!adw_overlay_split_view_get_collapsed (self->split_view))
    layout = "desktop";
  else if (gtk_orientable_get_orientation (GTK_ORIENTABLE (self->content_box)) == GTK_ORIENTATION_VERTICAL)
    layout = "mobile ↓";
  else
    layout = "mobile →";

  text = g_strdup_printf ("%d × %d · %.2f · %s", width, height, (gdouble) width / height, layout);
  if (g_strcmp0 (adw_window_title_get_subtitle (ADW_WINDOW_TITLE (self->size_title)), text) != 0)
    {
      adw_window_title_set_subtitle (ADW_WINDOW_TITLE (self->size_title), text);
      g_printerr ("Sancar window: %s\n", text);
    }
  g_free (text);

  return G_SOURCE_REMOVE;
}

/* the subtitle changes after the window has its size, as changing it
 * while the size is given would ask for another one */
static void atomix_window_size_allocate (GtkWidget *widget, int width, int height, int baseline)
{
  AtomixWindow *self = ATOMIX_WINDOW (widget);

  GTK_WIDGET_CLASS (atomix_window_parent_class)->size_allocate (widget, width, height, baseline);

  if (self->size_title != NULL && self->size_source == 0)
    self->size_source = g_idle_add (show_size, self);
}

#endif /* SANCAR_DEBUG */

/* ===============================================================

             Window

-------------------------------------------------------------- */

/* the window opens next time with the size it has now */
static void save_window_state (AtomixWindow *self)
{
  gint width, height;

  /* the default size is the size the window has when it is neither
   * maximized nor fullscreen */
  gtk_window_get_default_size (GTK_WINDOW (self), &width, &height);
  if (width > 0 && height > 0)
    {
      g_settings_set_int (self->settings, "window-width", width);
      g_settings_set_int (self->settings, "window-height", height);
    }
  g_settings_set_boolean (self->settings, "window-maximized",
                          gtk_window_is_maximized (GTK_WINDOW (self)));
}

static void restore_window_state (AtomixWindow *self)
{
  gtk_window_set_default_size (GTK_WINDOW (self),
                               g_settings_get_int (self->settings, "window-width"),
                               g_settings_get_int (self->settings, "window-height"));
  if (g_settings_get_boolean (self->settings, "window-maximized"))
    gtk_window_maximize (GTK_WINDOW (self));
}

static gboolean atomix_window_close_request (GtkWindow *window)
{
  AtomixWindow *self = ATOMIX_WINDOW (window);

  save_window_state (self);

  /* a scored game is not ended: it can be continued next time */
  atomix_game_save (self->game);

  /* the game ends with the window */
  g_clear_object (&self->game);

  return GTK_WINDOW_CLASS (atomix_window_parent_class)->close_request (window);
}

void atomix_window_set_theme (AtomixWindow *self, Theme *theme)
{
  g_return_if_fail (ATOMIX_IS_WINDOW (self));

  if (self->play_area != NULL)
    atomix_play_area_set_theme (self->play_area, theme);
}

static void atomix_window_dispose (GObject *object)
{
  AtomixWindow *self = ATOMIX_WINDOW (object);

#ifdef SANCAR_DEBUG
  g_clear_handle_id (&self->size_source, g_source_remove);
#endif
  g_clear_object (&self->game);
  g_clear_object (&self->play_area);
  g_clear_object (&self->settings);

  gtk_widget_dispose_template (GTK_WIDGET (self), ATOMIX_TYPE_WINDOW);

  G_OBJECT_CLASS (atomix_window_parent_class)->dispose (object);
}

/* Escape leaves fullscreen, when the board does not use it */
static gboolean leave_fullscreen (GtkWidget *widget, GVariant *args, gpointer data)
{
  if (!gtk_window_is_fullscreen (GTK_WINDOW (widget)))
    return FALSE;

  gtk_window_unfullscreen (GTK_WINDOW (widget));
  return TRUE;
}

static void atomix_window_class_init (AtomixWindowClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);
  GtkWindowClass *window_class = GTK_WINDOW_CLASS (klass);

  object_class->dispose = atomix_window_dispose;
  window_class->close_request = atomix_window_close_request;
#ifdef SANCAR_DEBUG
  widget_class->size_allocate = atomix_window_size_allocate;
#endif

  gtk_widget_class_add_binding (widget_class, GDK_KEY_Escape, 0, leave_fullscreen, NULL);

  g_type_ensure (ATOMIX_TYPE_SCALE_BIN);
  g_type_ensure (TYPE_CLOCK);

  gtk_widget_class_set_template_from_resource (widget_class, RESOURCE_PATH "/ui/window.ui");
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, toolbar_view);
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, headerbar);
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, bottom_bar);
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, bottom_pause_button);
  gtk_widget_class_bind_template_child_full (widget_class, "primary-menu-button", FALSE,
                                             G_STRUCT_OFFSET (AtomixWindow, menu_button));
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, toast_overlay);
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, game_fixed);
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, game_overlay);
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, game_scale_bin);
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, paused_label);
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, idle_card);
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, idle_label);
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, tips_label);
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, resume_box);
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, resume_level);
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, resume_molecule);
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, resume_score);
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, resume_time);
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, continue_button);
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, new_game_button);
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, level_value);
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, molecule_value);
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, formula_value);
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, score_value);
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, clock);
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, preview_fixed);
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, preview_scale_bin);
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, split_view);
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, content_box);
  gtk_widget_class_bind_template_child (widget_class, AtomixWindow, sidebar);
}

static void atomix_window_init (AtomixWindow *self)
{
  GtkEventController *motion;

  gtk_widget_init_template (GTK_WIDGET (self));

#ifdef SANCAR_DEBUG
  /* the size of the window, under the title */
  self->size_title = adw_window_title_new (_("Sancar"), NULL);
  adw_header_bar_set_title_widget (ADW_HEADER_BAR (self->headerbar), self->size_title);
#endif

  g_action_map_add_action_entries (G_ACTION_MAP (self), win_entries,
                                   G_N_ELEMENTS (win_entries), self);

  g_signal_connect (self, "notify::fullscreened", G_CALLBACK (on_fullscreened_changed), NULL);
  g_signal_connect_swapped (self->split_view, "notify::collapsed",
                            G_CALLBACK (on_split_view_collapsed), self);
  g_signal_connect_swapped (self->menu_button, "notify::active",
                            G_CALLBACK (on_menu_active_changed), self);

  motion = gtk_event_controller_motion_new ();
  gtk_event_controller_set_propagation_phase (motion, GTK_PHASE_CAPTURE);
  g_signal_connect (motion, "motion", G_CALLBACK (on_pointer_motion), self);
  gtk_widget_add_controller (GTK_WIDGET (self), motion);
}

/* the game is set up once the window belongs to the application, whose
 * levels, theme and settings it uses */
static void setup_game (AtomixWindow *self, AtomixApplication *app)
{
  self->settings = g_object_ref (atomix_application_get_settings (app));
  restore_window_state (self);

  self->play_area = atomix_play_area_new (atomix_application_get_theme (app),
                                          GTK_FIXED (self->game_fixed),
                                          GTK_OVERLAY (self->game_overlay),
                                          GTK_FIXED (self->preview_fixed),
                                          CLOCK (self->clock));
  self->game = atomix_game_new (atomix_application_get_level_manager (app), self->settings,
                                ATOMIX_GAME_VIEW (self->play_area));
  g_signal_connect (self->game, "changed", G_CALLBACK (on_game_changed), self);
  g_signal_connect (self->game, "level-finished", G_CALLBACK (on_level_finished), self);
  g_signal_connect (self->game, "all-levels-finished", G_CALLBACK (on_all_levels_finished), self);
  g_signal_connect (self->game, "game-ended", G_CALLBACK (on_game_ended), self);
  g_signal_connect (self->game, "time-up", G_CALLBACK (on_time_up), self);

  update_actions (self);
  update_statistics (self);
  focus_board (self);
}

AtomixWindow *atomix_window_new (AtomixApplication *application)
{
  AtomixWindow *self;

  g_return_val_if_fail (ATOMIX_IS_APPLICATION (application), NULL);

  self = g_object_new (ATOMIX_TYPE_WINDOW, "application", application, NULL);
  setup_game (self, application);

  return self;
}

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

#include <glib/gi18n.h>

#include "level-dialog.h"

struct _AtomixLevelDialog
{
  AdwDialog parent_instance;

  /* from the template */
  AdwPreferencesGroup *group;
};

G_DEFINE_FINAL_TYPE (AtomixLevelDialog, atomix_level_dialog, ADW_TYPE_DIALOG)

enum
{
  LEVEL_CHOSEN,
  N_SIGNALS
};

static guint signals[N_SIGNALS];

static void on_row_activated (AdwActionRow *row, AtomixLevelDialog *self)
{
  guint index = GPOINTER_TO_UINT (g_object_get_data (G_OBJECT (row), "level-index"));

  /* without the animation, for example when the system reduces them,
   * the dialog is finalized as soon as it is closed: it is kept until
   * the chosen level is told */
  g_object_ref (self);
  adw_dialog_close (ADW_DIALOG (self));
  g_signal_emit (self, signals[LEVEL_CHOSEN], 0, index);
  g_object_unref (self);
}

static void add_row_icon (GtkWidget *row, const gchar *icon_name, const gchar *label,
                          const gchar *css_class)
{
  GtkWidget *icon = gtk_image_new_from_icon_name (icon_name);

  if (css_class != NULL)
    gtk_widget_add_css_class (icon, css_class);
  gtk_widget_set_tooltip_text (icon, label);
  gtk_accessible_update_property (GTK_ACCESSIBLE (icon),
                                  GTK_ACCESSIBLE_PROPERTY_LABEL, label, -1);
  adw_action_row_add_suffix (ADW_ACTION_ROW (row), icon);
}

/* a number in the row, dimmed */
static GtkWidget *create_dim_label (const gchar *text)
{
  GtkWidget *label = gtk_label_new (text);

  gtk_widget_add_css_class (label, "dim-label");
  gtk_widget_add_css_class (label, "numeric");

  return label;
}

/* the row of a level: its number, name and formula, its best time, and
 * whether it was finished or is being played */
static GtkWidget *create_row (AtomixLevelDialog *self, AtomixGame *game, Level *level,
                              guint index, gboolean current)
{
  GtkWidget *row = adw_action_row_new ();
  GtkWidget *number;
  g_autofree gchar *title = g_markup_escape_text (_(level_get_name (level)), -1);
  g_autofree gchar *number_text = g_strdup_printf ("%u", index + 1);
  gint best = atomix_game_get_best_time (game, level);

  adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row), title);
  adw_action_row_set_subtitle (ADW_ACTION_ROW (row), level_get_formula (level));
  gtk_list_box_row_set_activatable (GTK_LIST_BOX_ROW (row), TRUE);

  number = create_dim_label (number_text);
  gtk_label_set_width_chars (GTK_LABEL (number), 2);
  gtk_label_set_xalign (GTK_LABEL (number), 1.0);
  adw_action_row_add_prefix (ADW_ACTION_ROW (row), number);

  if (best >= 0)
    {
      g_autofree gchar *time = g_strdup_printf ("%d:%02d", best / 60, best % 60);
      GtkWidget *label = create_dim_label (time);

      gtk_widget_set_tooltip_text (label, _("Best time"));
      adw_action_row_add_suffix (ADW_ACTION_ROW (row), label);
    }

  if (atomix_game_is_level_finished (game, level))
    add_row_icon (row, "object-select-symbolic", _("Finished"), "success");

  if (current)
    add_row_icon (row, "sancar-play-symbolic", _("Being played"), NULL);

  g_object_set_data (G_OBJECT (row), "level-index", GUINT_TO_POINTER (index));
  g_signal_connect (row, "activated", G_CALLBACK (on_row_activated), self);

  return row;
}

static void atomix_level_dialog_class_init (AtomixLevelDialogClass *klass)
{
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  gtk_widget_class_set_template_from_resource (widget_class, RESOURCE_PATH "/ui/level-dialog.ui");
  gtk_widget_class_bind_template_child (widget_class, AtomixLevelDialog, group);

  /**
   * AtomixLevelDialog::level-chosen:
   * @index: the position of the level in the level sequence
   *
   * Emitted when a level is chosen; the dialog closes.
   */
  signals[LEVEL_CHOSEN] =
    g_signal_new ("level-chosen", G_TYPE_FROM_CLASS (klass), G_SIGNAL_RUN_LAST,
                  0, NULL, NULL, NULL, G_TYPE_NONE, 1, G_TYPE_UINT);
}

static void atomix_level_dialog_init (AtomixLevelDialog *self)
{
  gtk_widget_init_template (GTK_WIDGET (self));
}

AdwDialog *atomix_level_dialog_new (AtomixGame *game, LevelManager *lm)
{
  AtomixLevelDialog *self;
  Level *current_level;
  GtkWidget *focus_row = NULL;
  guint n_levels, n_finished = 0, i;
  gint current = -1;
  g_autofree gchar *count = NULL;
  g_autofree gchar *description = NULL;

  g_return_val_if_fail (ATOMIX_IS_GAME (game), NULL);
  g_return_val_if_fail (IS_LEVEL_MANAGER (lm), NULL);

  self = g_object_new (ATOMIX_TYPE_LEVEL_DIALOG, NULL);

  current_level = atomix_game_get_level (game);
  if (current_level != NULL)
    current = level_manager_get_level_index (lm, current_level);

  n_levels = level_manager_get_n_levels (lm);
  for (i = 0; i < n_levels; i++)
    {
      g_autoptr (Level) level = level_manager_get_level (lm, i);
      GtkWidget *row;

      if (level == NULL)
        continue;

      row = create_row (self, game, level, i, (gint) i == current);
      adw_preferences_group_add (self->group, row);

      if (atomix_game_is_level_finished (game, level))
        n_finished++;
      if ((gint) i == current)
        focus_row = row;
    }

  /* Translators: in the Select Level dialog; %u are numbers of levels */
  count = g_strdup_printf (ngettext ("%u of %u level finished.", "%u of %u levels finished.", n_levels),
                           n_finished, n_levels);
  if (atomix_game_get_state (game) != GAME_STATE_NOT_RUNNING &&
      !atomix_game_is_practice (game))
    description = g_strconcat (count, " ",
                               _("A level chosen here is played for practice and earns no points. "
                                 "The current game is saved, and can be continued later."), NULL);
  else
    description = g_strconcat (count, " ",
                               _("A level chosen here is played for practice and earns no points."), NULL);
  adw_preferences_group_set_description (self->group, description);

  if (focus_row != NULL)
    adw_dialog_set_focus (ADW_DIALOG (self), focus_row);

  return ADW_DIALOG (self);
}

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

#include "scores-dialog.h"

struct _AtomixScoresDialog
{
  AdwDialog parent_instance;

  AtomixScores *scores;
  AtomixScore *new_score;       /* NULL without a new score */
  GtkWidget *name_entry;        /* the name of the player of the new score */
  gboolean name_unwritten;      /* if writing the name failed, told once */
};

G_DEFINE_FINAL_TYPE (AtomixScoresDialog, atomix_scores_dialog, ADW_TYPE_DIALOG)

/* The name given to the new score is written as it is typed: the
 * dialog may not be closed before the application quits. */
static void on_name_changed (GtkEditable *entry, AtomixScoresDialog *self)
{
  g_autoptr (GError) error = NULL;

  if (!atomix_scores_set_user (self->scores, self->new_score,
                               gtk_editable_get_text (entry), &error)
      && !self->name_unwritten)
    {
      g_warning ("Couldn’t write the name of the player: %s", error->message);
      self->name_unwritten = TRUE;
    }
}

static GtkWidget *create_label (const gchar *text, const gchar *css_class)
{
  GtkWidget *label = gtk_label_new (text);

  gtk_label_set_xalign (GTK_LABEL (label), 0);
  if (css_class != NULL)
    gtk_widget_add_css_class (label, css_class);

  return label;
}

static void on_name_activate (GtkEntry *entry, AtomixScoresDialog *self)
{
  adw_dialog_close (ADW_DIALOG (self));
}

/* a row of the list: the rank of the score, its player and its points */
static GtkWidget *create_row (AtomixScoresDialog *self, AtomixScore *score, guint rank)
{
  g_autofree gchar *rank_text = g_strdup_printf ("%u", rank);
  g_autofree gchar *points_text = g_strdup_printf ("%ld", score->score);
  GtkWidget *row, *box, *rank_label, *player, *points;
  gboolean is_new = score == self->new_score;

  box = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 12);
  gtk_widget_set_margin_start (box, 12);
  gtk_widget_set_margin_end (box, 12);
  gtk_widget_set_margin_top (box, 6);
  gtk_widget_set_margin_bottom (box, 6);
  gtk_widget_set_size_request (box, -1, 38);

  rank_label = create_label (rank_text, "numeric");
  gtk_label_set_width_chars (GTK_LABEL (rank_label), 2);
  gtk_widget_add_css_class (rank_label, is_new ? "heading" : "dim-label");
  gtk_box_append (GTK_BOX (box), rank_label);

  if (is_new)
    {
      player = gtk_entry_new ();
      gtk_editable_set_text (GTK_EDITABLE (player), score->user);
      gtk_entry_set_max_length (GTK_ENTRY (player), 100);
      gtk_widget_add_css_class (player, "heading");
      gtk_accessible_update_property (GTK_ACCESSIBLE (player),
                                      GTK_ACCESSIBLE_PROPERTY_LABEL, _("Player"), -1);
      g_signal_connect (player, "activate", G_CALLBACK (on_name_activate), self);
      g_signal_connect (player, "changed", G_CALLBACK (on_name_changed), self);
      self->name_entry = player;
    }
  else
    {
      player = create_label (score->user, NULL);
      gtk_label_set_ellipsize (GTK_LABEL (player), PANGO_ELLIPSIZE_END);
    }
  gtk_widget_set_hexpand (player, TRUE);
  gtk_widget_set_valign (player, GTK_ALIGN_CENTER);
  gtk_box_append (GTK_BOX (box), player);

  points = create_label (points_text, "numeric");
  gtk_label_set_xalign (GTK_LABEL (points), 1);
  if (is_new)
    gtk_widget_add_css_class (points, "heading");
  gtk_box_append (GTK_BOX (box), points);

  row = gtk_list_box_row_new ();
  gtk_list_box_row_set_child (GTK_LIST_BOX_ROW (row), box);
  gtk_list_box_row_set_activatable (GTK_LIST_BOX_ROW (row), FALSE);
  gtk_widget_set_focusable (row, FALSE);

  return row;
}

static GtkWidget *create_list (AtomixScoresDialog *self)
{
  g_autoptr (GPtrArray) best = atomix_scores_get_best (self->scores, ATOMIX_SCORES_SHOWN);
  GtkWidget *scrolled, *clamp, *box, *header, *list;
  guint i;

  box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 6);
  gtk_widget_set_margin_start (box, 12);
  gtk_widget_set_margin_end (box, 12);
  gtk_widget_set_margin_top (box, 12);
  gtk_widget_set_margin_bottom (box, 24);

  /* the names of the columns, over the list */
  header = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 12);
  gtk_widget_set_margin_start (header, 12);
  gtk_widget_set_margin_end (header, 12);
  gtk_box_append (GTK_BOX (header), create_label (_("Player"), "caption-heading"));
  gtk_widget_set_hexpand (gtk_widget_get_last_child (header), TRUE);
  gtk_widget_set_margin_start (gtk_widget_get_last_child (header), 30);
  gtk_box_append (GTK_BOX (header), create_label (_("Score"), "caption-heading"));
  gtk_widget_add_css_class (header, "dim-label");
  gtk_box_append (GTK_BOX (box), header);

  list = gtk_list_box_new ();
  gtk_list_box_set_selection_mode (GTK_LIST_BOX (list), GTK_SELECTION_NONE);
  gtk_widget_add_css_class (list, "boxed-list");
  gtk_widget_set_valign (list, GTK_ALIGN_START);
  for (i = 0; i < best->len; i++)
    gtk_list_box_append (GTK_LIST_BOX (list), create_row (self, g_ptr_array_index (best, i), i + 1));
  gtk_box_append (GTK_BOX (box), list);

  clamp = adw_clamp_new ();
  adw_clamp_set_maximum_size (ADW_CLAMP (clamp), 400);
  adw_clamp_set_child (ADW_CLAMP (clamp), box);

  scrolled = gtk_scrolled_window_new ();
  gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (scrolled), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
  gtk_scrolled_window_set_propagate_natural_height (GTK_SCROLLED_WINDOW (scrolled), TRUE);
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scrolled), clamp);

  return scrolled;
}

static GtkWidget *create_empty_page (void)
{
  GtkWidget *page = adw_status_page_new ();

  adw_status_page_set_icon_name (ADW_STATUS_PAGE (page), APP_ID "-symbolic");
  adw_status_page_set_title (ADW_STATUS_PAGE (page), _("No Scores Yet"));
  adw_status_page_set_description (ADW_STATUS_PAGE (page),
                                   _("Play some games and your scores will show up here."));
  gtk_widget_add_css_class (page, "compact");

  return page;
}

AdwDialog *atomix_scores_dialog_new (AtomixScores *scores, AtomixScore *new_score)
{
  AtomixScoresDialog *self;
  GtkWidget *toolbar, *header;

  g_return_val_if_fail (ATOMIX_IS_SCORES (scores), NULL);

  self = g_object_new (ATOMIX_TYPE_SCORES_DIALOG,
                       "content-width", 400,
                       "title", _("Best Scores"),
                       NULL);
  self->scores = g_object_ref (scores);
  self->new_score = new_score;

  toolbar = adw_toolbar_view_new ();
  header = adw_header_bar_new ();
  adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (toolbar), header);

  if (new_score != NULL)
    {
      GtkWidget *done = gtk_button_new_with_mnemonic (_("_Done"));

      /* the dialog closes with this button, or when the name is given */
      adw_header_bar_set_show_end_title_buttons (ADW_HEADER_BAR (header), FALSE);
      adw_header_bar_set_title_widget (ADW_HEADER_BAR (header),
                                       adw_window_title_new (_("Congratulations!"),
                                                             _("A new best score")));
      gtk_widget_add_css_class (done, "suggested-action");
      g_signal_connect_swapped (done, "clicked", G_CALLBACK (adw_dialog_close), self);
      adw_header_bar_pack_end (ADW_HEADER_BAR (header), done);
    }

  if (atomix_scores_is_empty (scores))
    {
      adw_dialog_set_content_height (ADW_DIALOG (self), 400);
      adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (toolbar), create_empty_page ());
    }
  else
    adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (toolbar), create_list (self));

  adw_dialog_set_child (ADW_DIALOG (self), toolbar);
  if (self->name_entry != NULL)
    adw_dialog_set_focus (ADW_DIALOG (self), self->name_entry);

  return ADW_DIALOG (self);
}

static void atomix_scores_dialog_dispose (GObject *object)
{
  AtomixScoresDialog *self = ATOMIX_SCORES_DIALOG (object);

  self->name_entry = NULL;
  g_clear_object (&self->scores);

  G_OBJECT_CLASS (atomix_scores_dialog_parent_class)->dispose (object);
}

static void atomix_scores_dialog_class_init (AtomixScoresDialogClass *klass)
{
  G_OBJECT_CLASS (klass)->dispose = atomix_scores_dialog_dispose;
}

static void atomix_scores_dialog_init (AtomixScoresDialog *self)
{
}

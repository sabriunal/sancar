/* Sancar -- a puzzle game about atoms and molecules.
 * Copyright (C) 2026 Sabri Ünal
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * Loaded with LD_PRELOAD into the GTK application by
 * tools/screenshots.sh, to take a screenshot of its window on a display
 * of Broadway. It is driven by the environment:
 *
 *   SHOT_LAYOUT   the buttons of the header bar, as gtk-decoration-layout,
 *                 since Broadway has no setting of the desktop for them
 *   SHOT_ACTION   an action of the window to activate, as
 *                 win.LevelSelect
 *   SHOT_LEVEL    the level to choose in the level list, counted from 0
 *   SHOT_FILE     the PNG file the window is saved to, after which the
 *                 application quits
 */

#include <adwaita.h>
#include <stdlib.h>

static GtkWidget *first_window (void)
{
  GListModel *windows = gtk_window_get_toplevels ();

  if (g_list_model_get_n_items (windows) == 0)
    return NULL;

  return g_list_model_get_item (windows, 0);
}

/* the window, with its shadow left out, as a PNG file */
static gboolean take (gpointer data)
{
  GtkWidget *window = first_window ();
  GdkPaintable *paintable;
  GtkSnapshot *snapshot;
  GskRenderNode *node;
  GskRenderer *renderer;
  GdkTexture *texture;
  graphene_rect_t bounds;

  if (window == NULL)
    return G_SOURCE_CONTINUE;

  paintable = gtk_widget_paintable_new (window);
  snapshot = gtk_snapshot_new ();
  gdk_paintable_snapshot (paintable, snapshot,
                          gtk_widget_get_width (window), gtk_widget_get_height (window));
  node = gtk_snapshot_free_to_node (snapshot);
  renderer = gsk_cairo_renderer_new ();
  gsk_renderer_realize (renderer, NULL, NULL);
  gsk_render_node_get_bounds (node, &bounds);
  texture = gsk_renderer_render_texture (renderer, node, &bounds);
  gdk_texture_save_to_png (texture, g_getenv ("SHOT_FILE"));
  g_printerr ("gtk-steps: %s, %.0f × %.0f\n", g_getenv ("SHOT_FILE"),
              bounds.size.width, bounds.size.height);
  exit (0);
}

static gboolean activate (gpointer data)
{
  GtkWidget *window = first_window ();

  if (window == NULL)
    return G_SOURCE_CONTINUE;

  gtk_widget_activate_action (window, g_getenv ("SHOT_ACTION"), NULL);
  return G_SOURCE_REMOVE;
}

static gboolean set_layout (gpointer data)
{
  if (gtk_settings_get_default () == NULL)
    return G_SOURCE_CONTINUE;

  g_object_set (gtk_settings_get_default (), "gtk-decoration-layout",
                g_getenv ("SHOT_LAYOUT"), NULL);
  return G_SOURCE_REMOVE;
}

/* the row of the level list for a level, which the level dialog marks */
static GtkWidget *find_row (GtkWidget *widget, guint index)
{
  if (ADW_IS_ACTION_ROW (widget)
      && g_object_get_data (G_OBJECT (widget), "level-index") == GUINT_TO_POINTER (index))
    return widget;

  for (GtkWidget *child = gtk_widget_get_first_child (widget); child;
       child = gtk_widget_get_next_sibling (child))
    {
      GtkWidget *row = find_row (child, index);

      if (row)
        return row;
    }

  return NULL;
}

static gboolean choose_level (gpointer data)
{
  GtkWidget *window = first_window ();
  AdwDialog *dialog;
  GtkWidget *row;

  if (window == NULL)
    return G_SOURCE_CONTINUE;

  dialog = adw_application_window_get_visible_dialog (ADW_APPLICATION_WINDOW (window));
  if (dialog == NULL)
    return G_SOURCE_CONTINUE;

  row = find_row (GTK_WIDGET (dialog), atoi (g_getenv ("SHOT_LEVEL")));
  if (row == NULL)
    {
      g_printerr ("gtk-steps: no row for level %s\n", g_getenv ("SHOT_LEVEL"));
      return G_SOURCE_CONTINUE;
    }

  adw_action_row_activate (ADW_ACTION_ROW (row));
  return G_SOURCE_REMOVE;
}

__attribute__((constructor)) static void init (void)
{
  if (g_getenv ("SHOT_LAYOUT"))
    g_timeout_add (200, set_layout, NULL);
  if (g_getenv ("SHOT_ACTION"))
    g_timeout_add (1500, activate, NULL);
  if (g_getenv ("SHOT_LEVEL"))
    g_timeout_add (2000, choose_level, NULL);
  if (g_getenv ("SHOT_FILE"))
    g_timeout_add (5000, take, NULL);
}

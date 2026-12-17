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

#include "about.h"

/* shows the About dialog over the parent */
void atomix_about_present (GtkWidget *parent)
{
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
      N_("A second interface made with Qt and Kirigami"),
      N_("A layout for phones, with atoms pushed by a swipe"),
      N_("Light, dark and high contrast styles"),
      N_("Sharp SVG tiles, and a board that grows with the window"),
      N_("Practice of any level"),
      N_("Saved games that can be continued"),
      N_("Statistics in a side panel"),
      N_("A new icon and logo"),
      NULL
    };

  AdwDialog *about = adw_about_dialog_new ();
  g_autofree gchar *comments = g_strdup_printf ("%s\n\n%s\n\n%s",
                                                _("Slide atoms into place to build molecules"),
                                                _("Sancar is a fork of GNOME Atomix, ported to GTK 4 and libadwaita. It can be played with an interface made with Qt and Kirigami as well. It is not an official GNOME application."),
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
  adw_about_dialog_add_credit_section (ADW_ABOUT_DIALOG (about), _("Ported to Qt and Kirigami by"),
                                       porters);
  adw_about_dialog_add_acknowledgement_section (ADW_ABOUT_DIALOG (about),
                                                _("Improvements with Claude Code"),
                                                translated);

  adw_about_dialog_add_legal_section (ADW_ABOUT_DIALOG (about), _("GNOME Atomix"),
                                      "© 1999–2005 Jens Finke, Guilherme de S. Pastore",
                                      GTK_LICENSE_GPL_2_0, NULL);
  adw_dialog_present (about, parent);
}

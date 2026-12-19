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

#ifndef _ATOMIX_RULES_H_
#define _ATOMIX_RULES_H_

#include <glib.h>

G_BEGIN_DECLS

/* the time a level may take to earn points, in seconds */
#define LEVEL_TIME_LIMIT 300

/* the longest time on a level that is saved, in seconds, as the settings
 * schema has it: 99 hours, 59 minutes and 59 seconds */
#define SAVED_TIME_MAX 359999

/* the points a level earns when it is finished in the seconds given: one
 * for each second left of the time limit */
static inline guint rules_level_points (gint seconds)
{
  return seconds < LEVEL_TIME_LIMIT ? (guint) (LEVEL_TIME_LIMIT - MAX (seconds, 0)) : 0;
}

G_END_DECLS

#endif /* _ATOMIX_RULES_H_ */

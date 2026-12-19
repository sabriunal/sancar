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

#ifndef _ATOMIX_FILE_UTIL_H_
#define _ATOMIX_FILE_UTIL_H_

#include <gio/gio.h>

G_BEGIN_DECLS

/* Reads a whole file of the user, such as a level, a theme or the scores,
 * which may come from anywhere: only a regular file, so that a FIFO or a
 * device does not hold the application, and only up to max_size bytes, so
 * that it does not fill the memory. A file from the resources of Sancar is
 * read as it is. The contents are followed by a zero byte; the errors are
 * those of G_IO_ERROR. */
gboolean load_file (GFile * file, gsize max_size, gchar ** contents,
                    gsize * length, GError ** error);

G_END_DECLS

#endif /* _ATOMIX_FILE_UTIL_H_ */

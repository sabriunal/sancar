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

#include "file-util.h"

#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <glib/gstdio.h>

static void set_error_from_errno (GError **error, gint errsv)
{
  g_set_error_literal (error, G_IO_ERROR, g_io_error_from_errno (errsv), g_strerror (errsv));
}

gboolean load_file (GFile *file, gsize max_size, gchar **contents,
                    gsize *length, GError **error)
{
  g_autoptr (GByteArray) data = NULL;
  g_autofd gint fd = -1;
  struct stat info;

  g_return_val_if_fail (G_IS_FILE (file), FALSE);
  g_return_val_if_fail (contents != NULL && length != NULL, FALSE);

  if (g_file_has_uri_scheme (file, "resource"))
    return g_file_load_contents (file, NULL, contents, length, NULL, error);

  if (g_file_peek_path (file) == NULL)
    {
      g_set_error_literal (error, G_IO_ERROR, G_IO_ERROR_NOT_SUPPORTED, "it is not a local file");
      return FALSE;
    }

  /* what it is is asked of the open file, which cannot be replaced by
   * another meanwhile; opening a FIFO does not wait for a writer */
  fd = g_open (g_file_peek_path (file), O_RDONLY | O_NONBLOCK | O_NOCTTY | O_CLOEXEC, 0);
  if (fd < 0 || fstat (fd, &info) != 0)
    {
      set_error_from_errno (error, errno);
      return FALSE;
    }
  if (!S_ISREG (info.st_mode))
    {
      g_set_error_literal (error, G_IO_ERROR, G_IO_ERROR_NOT_REGULAR_FILE, "it is not a regular file");
      return FALSE;
    }

  data = g_byte_array_new ();
  while (TRUE)
    {
      guint8 buffer[16 * 1024];
      gssize n = read (fd, buffer, sizeof buffer);

      if (n < 0 && errno == EINTR)
        continue;
      if (n < 0)
        {
          set_error_from_errno (error, errno);
          return FALSE;
        }
      if (n == 0)
        break;

      /* the file may grow while it is read */
      if ((gsize) n > max_size - data->len)
        {
          g_set_error (error, G_IO_ERROR, G_IO_ERROR_FAILED,
                       "it is larger than %" G_GSIZE_FORMAT " KiB", max_size / 1024);
          return FALSE;
        }
      g_byte_array_append (data, buffer, n);
    }

  *length = data->len;
  g_byte_array_append (data, (const guint8 *) "", 1);
  *contents = (gchar *) g_byte_array_free (g_steal_pointer (&data), FALSE);

  return TRUE;
}
